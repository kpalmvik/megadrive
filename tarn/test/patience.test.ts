import { expect, test } from "vitest";
import { atSea, chapter, DUET, right, rowerIn, rowUntil } from "./sea.ts";

test("the other rower repeats a note for as long as you don't answer it", async () => {
  const rower = await rowerIn(atSea);
  rowUntil(rower, DUET, 5);
  rower.wait(20);
  const phrase = rower.console.u16("probePhrase");
  const strokes = rower.console.u16("probeOtherStrokes");
  rower.wait(30);
  expect(rower.console.u16("probePhrase")).toBe(phrase);
  expect(rower.console.u16("probeOtherStrokes")).toBeGreaterThan(strokes + 1);
  expect(chapter(rower)).toBe(DUET);
  rower.stroke(right, 2);
  expect(rower.console.u16("probePhrase")).toBe(phrase + 1);
});
