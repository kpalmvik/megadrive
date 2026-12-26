import { expect, test } from "vitest";
import { chapter, rowerIn } from "./sea.ts";

const SEA = 1;

test("following the other boat takes you around the reeds, across the lake and to the sea", async () => {
  const rower = await rowerIn((source) => source);
  const place = () => rower.console.u16("probePlace");
  let strokes = 0;
  let closest = Infinity;
  for (; strokes < 20 && place() !== SEA; strokes++) {
    const off = rower.console.u16("probeOtherY") - rower.y;
    rower.stroke({ right: true, up: off < -14, down: off > 14 }, 10);
    if (place() !== SEA) closest = Math.min(closest, rower.console.u16("probeOtherX") - rower.x);
  }
  expect(place()).toBe(SEA);
  expect(strokes).toBeLessThan(16);
  expect(closest).toBeGreaterThan(48);
  expect(chapter(rower)).toBe(0);
  expect(rower.console.u16("probeLateFrames")).toBe(0);
});
