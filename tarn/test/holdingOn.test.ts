import { expect, test } from "vitest";
import { afterTheDuet, chapter, LETTING_GO, right, rowerIn, rowUntil } from "./sea.ts";

test("you can't follow: the swell brings you back, and rowing on never brings the morning", async () => {
  const rower = await rowerIn(afterTheDuet);
  const start = rower.x;
  rowUntil(rower, LETTING_GO, 9);
  expect(chapter(rower)).toBe(LETTING_GO);
  const places: number[] = [];
  for (let i = 0; i < 5; i++) {
    rower.stroke(right, 2);
    places.push(rower.x);
    rower.wait(8);
  }
  expect(Math.max(...places)).toBeGreaterThan(start + 25);
  expect(Math.abs(rower.x - start)).toBeLessThan(12);
  expect(rower.console.u16("probeDawn")).toBe(0);
  expect(rower.console.u16("probeLateFrames")).toBe(0);
});
