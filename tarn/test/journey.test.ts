import { expect, test } from "vitest";
import { chapter, right, rowerIn } from "./sea.ts";

const SEA = 1;

test("calm strokes wake both places and take you across the lake in half a minute or more", async () => {
  const rower = await rowerIn((source) => source);
  const place = () => rower.console.u16("probePlace");
  let seconds = 0;
  for (; seconds < 120 && place() !== SEA; seconds += 3) rower.stroke(right, 3);
  expect(place()).toBe(SEA);
  expect(rower.console.u16("probeAwake")).toBe(2);
  expect(seconds).toBeGreaterThanOrEqual(30);
  expect(seconds).toBeLessThan(80);
  expect(chapter(rower)).toBe(0);
  expect(rower.console.u16("probeLateFrames")).toBe(0);
});
