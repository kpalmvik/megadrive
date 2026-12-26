import { beforeAll, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { Rower } from "./rower.ts";

const BOAT_LENGTH = 48;
const right = { right: true };
let game: Awaited<ReturnType<typeof buildRom>>;
const newRower = async () => new Rower(await Console.switchOn(game));

beforeAll(async () => {
  game = await buildRom();
});

/** Counts the warm pixels in the water below the other boat. Nothing else out there is yellow or orange. */
function lanternLight({ console }: Rower) {
  const { rgba, width } = console.picture();
  const middle = console.u16("probeOtherX") - console.u16("probeCamera") + 17;
  const top = console.u16("probeOtherY") + 12;
  let warm = 0;
  for (let y = top; y < Math.min(224, top + 34); y++)
    for (let x = middle - 12; x < middle + 12; x++) {
      const at = (y * width + x) * 4;
      if (rgba[at] > 200 && rgba[at + 1] > 100 && rgba[at + 2] < 160) warm++;
    }
  return warm;
}

const gap = ({ console, x }: Rower) => console.u16("probeOtherX") - x;

test("the lantern is in the water, vanishes when you row and comes back when you wait", async () => {
  const rower = await newRower();
  expect(lanternLight(rower)).toBeGreaterThan(20);
  rower.stroke(right, 1);
  expect(lanternLight(rower)).toBe(0);
  rower.wait(6);
  expect(lanternLight(rower)).toBeGreaterThan(20);
});

test("the other boat is already moving away when you first see it", async () => {
  const rower = await newRower();
  const before = gap(rower);
  rower.wait(4);
  expect(gap(rower)).toBeGreaterThan(before + 30);
});

test("the other boat waits for you, still in sight", async () => {
  const rower = await newRower();
  rower.wait(20);
  const waiting = gap(rower);
  rower.wait(25);
  expect(gap(rower)).toBe(waiting);
  const onScreen = rower.console.u16("probeOtherX") - rower.console.u16("probeCamera");
  expect(onScreen).toBeGreaterThan(200);
  expect(onScreen).toBeLessThan(300);
});

test("the other boat goes on when you follow, so you never catch up on the lake", async () => {
  const rower = await newRower();
  const start = rower.console.u16("probeOtherX");
  for (let i = 0; i < 4; i++) {
    rower.stroke(right, 10);
    expect(gap(rower)).toBeGreaterThan(BOAT_LENGTH);
  }
  expect(rower.console.u16("probeOtherX")).toBeGreaterThan(start + 400);
});

test("no picture is late", async () => {
  const rower = await newRower();
  for (let i = 0; i < 5; i++) rower.stroke(right, 2);
  rower.stroke({ left: true }, 5);
  expect(rower.console.u16("probeLateFrames")).toBe(0);
});
