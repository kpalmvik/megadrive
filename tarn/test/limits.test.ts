import { expect, test } from "vitest";
import type { Rower } from "./rower.ts";
import { atSea, chapter, DUET, right, rowerIn, rowUntil } from "./sea.ts";
import { fullestLine } from "./sprites.ts";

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

test("nor does it among the lilies while they wake up", async () => {
  const rower = await rowerIn((source) => source.replace("#define START_X 84", "#define START_X 230"));
  rower.stroke(right, 3);
  expect(rower.console.u16("probeAwake")).toBe(1);
  expectRoomForSplashing(rower);
});

test("splashing about beside the other boat doesn't either", async () => {
  const rower = await rowerIn(atSea);
  rowUntil(rower, DUET, 5);
  expect(chapter(rower)).toBe(DUET);
  expectRoomForSplashing(rower);
});
