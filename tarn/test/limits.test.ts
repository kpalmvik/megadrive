import { expect, test } from "vitest";
import { atSea, chapter, DUET, right, rowerIn, rowUntil } from "./sea.ts";
import { fullestLine } from "./sprites.ts";

test("splashing about beside the other boat never fills a line with sprites or makes a picture late", async () => {
  const rower = await rowerIn(atSea);
  rowUntil(rower, DUET, 5);
  expect(chapter(rower)).toBe(DUET);
  const fullest = { count: 0, sprites: 0, pixels: 0 };
  for (let i = 0; i < 40; i++) {
    rower.stroke([right, { left: true }, { up: true }, { down: true }][i % 4], 0.3);
    const line = fullestLine(rower.console);
    for (const key of ["count", "sprites", "pixels"] as const) fullest[key] = Math.max(fullest[key], line[key]);
  }
  expect(fullest.count).toBeGreaterThan(20);
  expect(fullest.count).toBeLessThan(80);
  expect(fullest.sprites).toBeLessThanOrEqual(20);
  expect(fullest.pixels).toBeLessThanOrEqual(320);
  expect(rower.console.u16("probeLateFrames")).toBe(0);
});
