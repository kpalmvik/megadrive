import { expect, test } from "vitest";
import { decibels, Ear, loudness } from "./ear.ts";
import { afterTheDuet, brightness, chapter, DARK, LETTING_GO, right, rowerIn } from "./sea.ts";

test("when you stop rowing, the sun rises, the view tilts up and then the screen goes dark", async () => {
  const rower = await rowerIn(afterTheDuet);
  for (let i = 0; i < 60 && chapter(rower) < LETTING_GO; i++) rower.wait(1);
  expect(chapter(rower)).toBe(LETTING_GO);
  const beforeDawn = brightness(rower);
  const dawn = () => rower.console.u16("probeDawn") / 300;
  while (dawn() < 3) rower.wait(1);
  rower.stroke(right, 9);
  const interrupted = dawn();
  rower.wait(1);
  expect(dawn()).toBe(interrupted);

  while (dawn() < 34) rower.wait(1);
  expect(rower.console.u16("probeTilt")).toBe(112);
  expect(brightness(rower)).toBeGreaterThan(beforeDawn + 10);
  expect(rower.console.u16("probeLateFrames")).toBe(0);

  rower.wait(14);
  expect(chapter(rower)).toBe(DARK);
  expect(brightness(rower)).toBe(0);
  expect(decibels(loudness(new Ear(rower.console).listen(1)))).toBeLessThan(-60);

  rower.stroke(right, 2);
  expect(chapter(rower)).not.toBe(DARK);
  expect(brightness(rower)).toBeGreaterThan(50);
});
