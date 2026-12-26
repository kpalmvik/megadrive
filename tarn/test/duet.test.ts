import { expect, test } from "vitest";
import { Ear } from "./ear.ts";
import { atSea, chapter, DEPARTURE, DUET, PHRASES, right, rowerIn, rowUntil } from "./sea.ts";

const HIGHEST_NOTE_ON_THE_LAKE = 65;

test("beside the other boat, your strokes fill the gaps in the tune until it is whole", async () => {
  const rower = await rowerIn(atSea);
  const ear = new Ear(rower.console);
  rowUntil(rower, DUET, 5);
  expect(chapter(rower)).toBe(DUET);
  while (rower.console.u16("probePhrase") === 0) rower.stroke(right, 10);
  rower.console.play(6, right);
  const answer = ear.loudestNote(ear.listen(0.5), 48, 80).note;
  expect(answer).toBeGreaterThan(HIGHEST_NOTE_ON_THE_LAKE);
  rower.wait(9);
  let filled = 0;
  for (let i = 0; i < PHRASES + 2 && chapter(rower) === DUET; i++) {
    rower.stroke(right, 1);
    filled = Math.max(filled, rower.console.u16("probePhrase"));
    rower.wait(9);
  }
  expect(filled).toBe(PHRASES);
  expect(chapter(rower)).toBe(DEPARTURE);
});

test("someone who keeps rowing calmly meets the other boat instead of passing it", async () => {
  const rower = await rowerIn(atSea);
  for (let i = 0; i < 9; i++) rower.stroke(right, 3);
  expect(chapter(rower)).toBe(DUET);
  expect(Math.abs(rower.console.u16("probeOtherX") - rower.x)).toBeLessThan(90);
});
