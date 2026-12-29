import { beforeAll, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { Rower } from "./rower.ts";

const WOOD = "5,4,3";
const RING = "4,7,7";
const WATERLINE_OF_THE_BOAT = 158;
const REACHING = 0.1;
const FINISHING = 1.25;
let game: Awaited<ReturnType<typeof buildRom>>;

beforeAll(async () => {
  game = await buildRom();
});

/** Where the wood of the oars and the ring in the water are, in pixels from the middle of the boat. */
function oars({ console }: Rower) {
  const { width, rgba } = console.picture();
  const middle = 104; // the boat stays there while the lake passes
  const find = (colour: string, top: number, bottom: number) => {
    const found: number[] = [];
    for (let line = WATERLINE_OF_THE_BOAT + top; line < WATERLINE_OF_THE_BOAT + bottom; line++)
      for (let dx = -24; dx < 24; dx++) {
        const at = (line * width + middle + dx) * 4;
        if ([...rgba.slice(at, at + 3)].map((part) => part >> 5).join() === colour) found.push(dx);
      }
    return { count: found.length, left: Math.min(...found), right: Math.max(...found) };
  };
  const shaft = Array.from({ length: 16 }, (_, i) => find(WOOD, i - 12, i - 11))
    .filter(({ count }) => count > 0)
    .map(({ left, right }) => (left + right) / 2);
  return { shaft, farSide: find(WOOD, -28, -9), nearSide: find(WOOD, 2, 10), ring: find(RING, 2, 14) };
}

/** Some time into a stroke that begins with the oars all the way forward. */
async function during(seconds: number) {
  const rower = new Rower(await Console.switchOn(game));
  rower.reachForTheFirstStroke();
  rower.console.play(Math.round(Math.min(seconds, FINISHING) * 60), { right: true });
  rower.console.play(Math.round(Math.max(0, seconds - FINISHING) * 60), { left: true });
  return oars(rower);
}

test("both oars reach forward, and are pulled back together", async () => {
  const reaching = await during(REACHING);
  const finishing = await during(FINISHING);
  expect(reaching.farSide.right).toBeGreaterThan(6);
  expect(reaching.nearSide.right).toBeGreaterThan(6);
  expect(finishing.farSide.left).toBeLessThan(-8);
  expect(finishing.nearSide.left).toBeLessThan(-6);
  expect(finishing.nearSide.right).toBeLessThan(0);
});

test("when you lean forward, the oars are held out of the water", async () => {
  const gliding = await during(4);
  expect(gliding.farSide.count).toBeGreaterThan(5);
  expect(gliding.nearSide.count).toBe(0);
});

test("the ring in the water starts where the blade dips in", async () => {
  const { nearSide, ring } = await during(REACHING);
  expect(ring.count).toBeGreaterThan(0);
  expect(Math.abs(ring.left + ring.right - nearSide.left - nearSide.right) / 2).toBeLessThan(5);
});

test("the oars are stiff", async () => {
  for (const seconds of [REACHING, 0.4, 0.7, FINISHING, 2, 4]) {
    const { shaft } = await during(seconds);
    expect(shaft.length).toBeGreaterThan(6);
    const perLine = (shaft[shaft.length - 1] - shaft[0]) / (shaft.length - 1);
    const bend = Math.max(...shaft.map((dx, line) => Math.abs(dx - shaft[0] - line * perLine)));
    expect(bend, `after ${seconds} seconds`).toBeLessThan(1.5);
  }
});
