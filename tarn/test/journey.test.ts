import { expect, test } from "vitest";
import { chapter, rowerIn } from "./sea.ts";

const SEA = 1;

// Up to each x, the way past the reeds is at this y.
const COURSE = [[590, 184], [810, 158], [1000, 188], [1250, 146], [1545, 184], [1700, 194], [1850, 176], [9999, 150]];

test("three strokes and a rest, over and over, take you across the lake in about two minutes", async () => {
  const rower = await rowerIn((source) => source);
  const place = () => rower.console.u16("probePlace");
  let seconds = 0;
  for (; seconds < 200 && place() !== SEA; seconds++) {
    const [, way] = COURSE.find(([end]) => rower.x < end)!;
    const drift = { up: rower.y > way + 3, down: rower.y < way - 3 };
    const isStroke = [0, 3, 6].includes(seconds % 10);
    rower.console.play(6, { ...drift, right: isStroke });
    rower.console.play(54, drift);
  }
  expect(place()).toBe(SEA);
  expect(seconds).toBeGreaterThan(80);
  expect(seconds).toBeLessThan(130);
  expect(chapter(rower)).toBe(0);
  expect(rower.console.u16("probeLateFrames")).toBe(0);
});
