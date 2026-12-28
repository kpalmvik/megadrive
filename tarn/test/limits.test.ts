import { expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { right, Rower } from "./rower.ts";
import { fullestLine } from "./sprites.ts";

const rowerIn = async (change: (source: string) => string) => new Rower(await Console.switchOn(await buildRom(change)));

function expectRoomForSplashing(rower: Rower) {
  const fullest = { count: 0, sprites: 0, pixels: 0 };
  for (let i = 0; i < 40; i++) {
    rower.stroke([right, { right: true, up: true }, { right: true, down: true }][i % 3], 0.3);
    const line = fullestLine(rower.console);
    for (const key of ["count", "sprites", "pixels"] as const) fullest[key] = Math.max(fullest[key], line[key]);
  }
  expect(fullest.count).toBeGreaterThan(20);
  expect(fullest.count).toBeLessThan(80);
  expect(fullest.sprites).toBeLessThanOrEqual(20);
  expect(fullest.pixels).toBeLessThanOrEqual(320);
  expect(rower.console.u16("probeLateFrames")).toBe(0);
}

test("splashing about on the lake never fills a line with sprites or makes a picture late", async () => {
  expectRoomForSplashing(await rowerIn((source) => source));
});

test.each([
  ["lilies", 230],
  ["fireflies", 1400],
  ["swans", 2370],
])("nor does it among the %s while they wake up", async (_, x) => {
  const rower = await rowerIn((source) => source.replace("#define START_X 84", `#define START_X ${x}`));
  rower.stroke(right, 3);
  expect(rower.console.u16("probeAwake")).toBe(1);
  expectRoomForSplashing(rower);
});

test.each([3700, 3770])("nor does it by the cabin and its reflection, from %i", async (x) => {
  expectRoomForSplashing(await rowerIn((source) => source.replace("#define START_X 84", `#define START_X ${x}`)));
});
