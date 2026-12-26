import { beforeAll, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { Rower } from "./rower.ts";
import { right } from "./sea.ts";

const FINISH = 256;
let game: Awaited<ReturnType<typeof buildRom>>;
const newRower = async () => new Rower(await Console.switchOn(game));
/** How far back the oars are: 0 when they are ready for the next stroke, and 256 at the end of a pull. */
const oars = ({ console }: Rower) => console.u16("probeOars");
const speed = ({ console }: Rower) => console.u16("probeSpeed");
const seconds = (frames: number) => frames / 60;

beforeAll(async () => {
  game = await buildRom();
});

function framesUntil(rower: Rower, buttons: object, isThere: () => boolean) {
  let frames = 0;
  while (!isThere() && frames++ < 600) rower.console.play(1, buttons);
  return frames;
}

/** Follows the oars: pulls until they are all the way back, and lets go until they are ready again. */
function rowWithTheOars(rower: Rower) {
  const pull = framesUntil(rower, right, () => oars(rower) === FINISH);
  const swing = framesUntil(rower, {}, () => oars(rower) === 0);
  return seconds(pull + swing);
}

test("the boat gathers speed for as long as you pull, and never jumps", async () => {
  const rower = await newRower();
  const speeds = Array.from({ length: 60 }, () => {
    rower.console.play(1, right);
    return speed(rower);
  });
  const steps = speeds.slice(1).map((now, i) => now - speeds[i]);
  expect(Math.max(...steps)).toBeLessThan(speeds[59] / 15);
  expect(speeds[59]).toBeGreaterThan(speeds[30] * 1.4);
});

test("a longer pull takes you further", async () => {
  const [short, long] = [await newRower(), await newRower()];
  for (const [rower, frames] of [[short, 24], [long, 60]] as const) {
    rower.console.play(frames, right);
    rower.wait(8);
  }
  expect(long.x - 84).toBeGreaterThan((short.x - 84) * 1.7);
});

test("the oars follow your hand: back while you hold, and forward again when you let go", async () => {
  const rower = await newRower();
  const pull = seconds(framesUntil(rower, right, () => oars(rower) === FINISH));
  expect(pull).toBeGreaterThan(0.8);
  expect(pull).toBeLessThan(1.4);
  const swing = seconds(framesUntil(rower, {}, () => oars(rower) === 0));
  expect(swing).toBeGreaterThan(pull * 1.2);
  expect(swing).toBeLessThan(pull * 2.2);
});

test("if you never let go, the oars wait for you", async () => {
  const rower = await newRower();
  rower.console.play(300, right);
  expect(oars(rower)).toBe(FINISH);
  rower.wait(4);
  expect(oars(rower)).toBe(0);
});

test("when you row evenly, the boat leads you to a slower pace, a little at a time", async () => {
  const rower = await newRower();
  const strokes = Array.from({ length: 9 }, () => rowWithTheOars(rower));
  expect(strokes[0]).toBeLessThan(3.2);
  expect(strokes[8]).toBeGreaterThan(strokes[0] * 1.25);
  expect(strokes[8]).toBeLessThan(5);
  const changes = strokes.slice(1).map((stroke, i) => stroke - strokes[i]);
  expect(Math.max(...changes)).toBeLessThan(0.25);
});

test("losing the rhythm brings back a quicker pace", async () => {
  const rower = await newRower();
  for (let i = 0; i < 10; i++) rowWithTheOars(rower);
  const settled = rowWithTheOars(rower);
  for (let i = 0; i < 30; i++) rower.console.play(12, i % 2 ? {} : right);
  rower.wait(4);
  expect(rowWithTheOars(rower)).toBeLessThan(settled - 0.2);
});

test("tapping quickly gets you somewhere too", async () => {
  const rower = await newRower();
  const { x } = rower;
  for (let i = 0; i < 80; i++) rower.console.play(6, i % 2 ? {} : right);
  expect(rower.x - x).toBeGreaterThan(8 * 9);
});

test("the light swells while you pull and ebbs when you let go", async () => {
  const rower = await newRower();
  rower.console.play(12, right);
  const early = rower.clarity;
  rower.console.play(48, right);
  const swollen = rower.clarity;
  rower.wait(2.5);
  expect(early).toBeLessThan(swollen - 2);
  expect(rower.clarity).toBeLessThan(swollen - 2);
});
