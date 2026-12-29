import { beforeAll, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { Ear } from "./ear.ts";
import { left, right, Rower } from "./rower.ts";

const [FIRST_STEP, D2] = [8, 38]; // the steps up to the song are numbered after its eight bars
const CLIMB = [50, 52, 53, 55, 57, 58, 60, 61, 62, 64, 65, 67];
const STROKES_TO_FIND_THE_PACE = 12;
let game: Awaited<ReturnType<typeof buildRom>>;

beforeAll(async () => {
  game = await buildRom();
});

async function newRower() {
  const rower = new Rower(await Console.switchOn(game));
  rower.reachForTheFirstStroke();
  return rower;
}

test("each stroke is a little slower than the last, until it's as slow as a slow breath, and then the song begins", async () => {
  const rower = await newRower();
  const strokes = Array.from({ length: STROKES_TO_FIND_THE_PACE + 4 }, () => {
    const before = rower.console.u16("probeFrame");
    rower.console.play(2, right);
    const bar = rower.console.u16("probeBar");
    rower.follow();
    return { bar, seconds: (rower.console.u16("probeFrame") - before) / 60 };
  });
  const seconds = strokes.map(({ seconds }) => seconds);
  expect(seconds[0]).toBeLessThan(2.8);
  for (let i = 1; i < STROKES_TO_FIND_THE_PACE; i++) expect(seconds[i] / seconds[i - 1], `stroke ${i + 1}`).toBeLessThan(1.2);
  for (const slowest of seconds.slice(STROKES_TO_FIND_THE_PACE)) expect(Math.abs(slowest - 10)).toBeLessThan(0.5);
  expect(strokes.map(({ bar }) => bar)).toEqual([...CLIMB.map((_, step) => FIRST_STEP + step), 0, 1, 2, 3]);
});

test("until then, each whole stroke climbs one step towards it, from the note that is home", async () => {
  const rower = await newRower();
  const ear = new Ear(rower.console);
  const heard = CLIMB.map((_, step) => {
    const sound = ear.listen(0.6, right);
    if (step === 0) expect(Math.round(ear.loudestNote(sound, 33, 45).note)).toBe(D2);
    rower.follow();
    return Math.round(ear.loudestNote(sound, 49, 69).note);
  });
  expect(heard).toEqual(CLIMB);
});

test("if you turn too early, you hear the same step again", async () => {
  const rower = await newRower();
  const ear = new Ear(rower.console);
  for (let i = 0; i < 4; i++) rower.follow();
  const heard = Array.from({ length: 3 }, () => {
    const sound = ear.listen(0.6, right);
    ear.listen(0.6, left);
    return Math.round(ear.loudestNote(sound, 49, 69).note);
  });
  expect(heard).toEqual([CLIMB[4], CLIMB[4], CLIMB[4]]);
});

test("someone who never follows the oars never hears the song", async () => {
  const rower = await newRower();
  for (let i = 0; i < 30; i++) {
    rower.console.play(30, right);
    expect(rower.console.u16("probeBar")).toBe(FIRST_STEP);
    rower.console.play(30, left);
  }
});
