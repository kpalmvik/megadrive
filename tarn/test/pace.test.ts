import { expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { Rower } from "./rower.ts";

const game = buildRom((source) => source.replace(/#define REEDS_SLOW \w+/, "#define REEDS_SLOW FALSE"));

/** Pixels per second when these rests between strokes are repeated, once the first strong stroke has run out. */
async function speed(...rests: number[]) {
  const rower = new Rower(await Console.switchOn(await game));
  const cycle = rests.reduce((sum, rest) => sum + rest, 0);
  const rowFor = (seconds: number) => {
    const cycles = Math.round(seconds / cycle);
    for (let i = 0; i < cycles; i++) for (const rest of rests) rower.stroke({ right: true }, rest);
    return cycles * cycle;
  };
  rowFor(10);
  const before = rower.x;
  const seconds = rowFor(12);
  return (rower.x - before) / seconds;
}

test("a calm stroke every three seconds is the fastest, and hurrying is slower but never stops you", async () => {
  const hammering = await speed(0.3);
  const hurrying = await speed(1);
  const rowing = await speed(3);
  expect(hammering).toBeGreaterThan(9);
  expect(hurrying).toBeGreaterThan(hammering);
  expect(rowing).toBeGreaterThan(hurrying * 1.2);
});

test("resting after every third stroke costs very little speed", async () => {
  const rowing = await speed(3);
  const rowingAndResting = await speed(3, 3, 4);
  expect(rowingAndResting).toBeGreaterThan(rowing * 0.75);
  expect(rowingAndResting).toBeLessThan(rowing);
});
