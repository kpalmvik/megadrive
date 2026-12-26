import { beforeAll, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { Rower } from "./rower.ts";

const right = { right: true };
let game: Awaited<ReturnType<typeof buildRom>>;
const newRower = async () => new Rower(await Console.switchOn(game));

beforeAll(async () => {
  game = await buildRom();
});

const lightX = ({ console }: Rower) => console.u16("probeLightX");
const distance = (rower: Rower) => lightX(rower) - (rower.x - rower.console.u16("probeCamera"));

/** Counts the warm pixels where the light is reflected. The windows are too far to the left to count. */
function lightInTheWater(rower: Rower) {
  const { rgba, width } = rower.console.picture();
  let warm = 0;
  for (let y = 56; y < 96; y++)
    for (let x = lightX(rower) - 8; x < lightX(rower) + 8; x++) {
      const at = (y * width + x) * 4;
      if (rgba[at] > 200 && rgba[at + 1] > 100 && rgba[at + 2] < 160) warm++;
    }
  return warm;
}

test("there is a light in the water, which vanishes when you row and comes back when you rest", async () => {
  const rower = await newRower();
  expect(lightInTheWater(rower)).toBeGreaterThan(15);
  rower.stroke(right, 1);
  expect(lightInTheWater(rower)).toBe(0);
  rower.wait(2.5);
  expect(lightInTheWater(rower)).toBeGreaterThan(15);
});

test("the light is already moving away when you first see it", async () => {
  const rower = await newRower();
  const before = distance(rower);
  rower.wait(3);
  expect(distance(rower)).toBeGreaterThan(before + 15);
});

test("the light keeps its distance and stays in sight, whether you hurry, row or rest", async () => {
  for (const rest of [0.4, 3, 8]) {
    const rower = await newRower();
    rower.wait(5);
    for (let time = 0; time < 16; time += rest) {
      rower.stroke(right, rest);
      expect(distance(rower)).toBeGreaterThan(140);
      expect(lightX(rower)).toBeLessThan(305);
    }
  }
});

test("no picture is late", async () => {
  const rower = await newRower();
  for (let i = 0; i < 5; i++) rower.stroke({ right: true, down: i % 2 === 0 }, 2);
  rower.stroke({ left: true }, 5);
  expect(rower.console.u16("probeLateFrames")).toBe(0);
});
