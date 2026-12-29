import { expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { Rower } from "./rower.ts";

const game = buildRom();
const inHarmony = buildRom((source) => source.replace("#define FIRST_HARMONY 0", "#define FIRST_HARMONY 12"));

/** Pixels per second when these rests between strokes are repeated, once the first strong stroke has run out. */
async function speed(rom: Awaited<typeof game>, ...rests: number[]) {
  const rower = new Rower(await Console.switchOn(rom));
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

test("whole strokes carry the boat, and short ones only nudge it, but it never stands still", async () => {
  const hammering = await speed(await game, 0.3);
  const hurrying = await speed(await game, 1);
  const rowing = await speed(await game, 3);
  expect(hurrying).toBeLessThan(rowing * 0.6);
  expect(hurrying).toBeGreaterThan(rowing * 0.3);
  expect(hammering).toBeLessThan(hurrying);
  expect(hammering).toBeGreaterThan(5);
});

test("someone who hurries after finding the pace still gets somewhere", async () => {
  expect(await speed(await inHarmony, 0.3)).toBeGreaterThan(4);
  expect(await speed(await inHarmony, 2)).toBeGreaterThan(6);
});

test("resting after every third stroke costs very little speed", async () => {
  const rowing = await speed(await game, 3);
  const rowingAndResting = await speed(await game, 3, 3, 4);
  expect(rowingAndResting).toBeGreaterThan(rowing * 0.75);
  expect(rowingAndResting).toBeLessThan(rowing);
});
