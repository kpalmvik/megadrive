import { beforeAll, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { Rower } from "./rower.ts";
import { right } from "./sea.ts";

const left = { left: true };
const READY = 0;
const MIDDLE = 128;
const FINISH = 256;
let game: Awaited<ReturnType<typeof buildRom>>;
const newRower = async () => new Rower(await Console.switchOn(game));
/** How far back the oars are: 0 when they are ready for the next stroke, and 256 at the end of a pull. */
const oars = ({ console }: Rower) => console.u16("probeOars");
const speed = ({ console }: Rower) => console.u16("probeSpeed");
const harmony = ({ console }: Rower) => console.u16("probeHarmony");

beforeAll(async () => {
  game = await buildRom();
});

function secondsUntil(rower: Rower, buttons: object, isThere: () => boolean) {
  let frames = 0;
  while (!isThere() && frames++ < 600) rower.console.play(1, buttons);
  return frames / 60;
}

const pull = (rower: Rower) => secondsUntil(rower, right, () => oars(rower) === FINISH);
const reach = (rower: Rower) => secondsUntil(rower, left, () => oars(rower) === READY);
const rowWithTheOars = (rower: Rower) => pull(rower) + reach(rower);

test("the oars begin in the middle, so that both directions do something at once", async () => {
  const rower = await newRower();
  expect(oars(rower)).toBe(MIDDLE);
  rower.console.play(12, left);
  expect(oars(rower)).toBeLessThan(MIDDLE - 10);
});

test("leaning takes the time it takes, as long as you hold, and just as long each way", async () => {
  const rower = await newRower();
  reach(rower);
  const [back, forward] = [pull(rower), reach(rower)];
  expect(back).toBeGreaterThan(1);
  expect(back).toBeLessThan(1.5);
  expect(Math.abs(back - forward)).toBeLessThan(0.1);
});

test("the oars stay where you leave them", async () => {
  const rower = await newRower();
  rower.console.play(30, right);
  rower.wait(0.1);
  const there = oars(rower);
  rower.wait(3);
  expect(oars(rower)).toBe(there);
});

test("only pulling moves the boat, and you have to lean forward before you can pull again", async () => {
  const rower = await newRower();
  const start = rower.x;
  rower.console.play(120, left);
  expect(rower.x).toBe(start);
  pull(rower);
  expect(rower.x).toBeGreaterThan(start + 5);
  rower.console.play(600, right);
  const stopped = rower.x;
  rower.console.play(120, right);
  expect(rower.x).toBe(stopped);
});

test("the boat gathers speed for as long as you pull, and never jumps", async () => {
  const rower = await newRower();
  reach(rower);
  const speeds = Array.from({ length: 60 }, () => {
    rower.console.play(1, right);
    return speed(rower);
  });
  const steps = speeds.slice(1).map((now, i) => now - speeds[i]);
  expect(Math.max(...steps)).toBeLessThan(speeds[59] / 15);
  expect(speeds[59]).toBeGreaterThan(speeds[30] * 1.4);
});

test("when you keep an even pace, harmony grows, and the boat leads you to a slower one", async () => {
  const rower = await newRower();
  const strokes = Array.from({ length: 14 }, () => rowWithTheOars(rower));
  expect(harmony(rower)).toBeGreaterThanOrEqual(11);
  expect(strokes[13]).toBeGreaterThan(strokes[1] * 1.35);
  expect(strokes[13]).toBeLessThan(4.5);
  const changes = strokes.slice(2).map((stroke, i) => stroke - strokes[i + 1]);
  expect(Math.max(...changes)).toBeLessThan(0.25);
});

test("an uneven pace gives no harmony, but takes none away", async () => {
  const rower = await newRower();
  for (let i = 0; i < 5; i++) rowWithTheOars(rower);
  const before = harmony(rower);
  for (const rest of [2.5, 0, 3, 0.3, 2.8]) {
    rowWithTheOars(rower);
    rower.wait(rest);
  }
  expect(Math.abs(harmony(rower) - before)).toBeLessThanOrEqual(1);
});

test("harmony outlasts a look around, and fades slowly after that", async () => {
  const rower = await newRower();
  for (let i = 0; i < 9; i++) rowWithTheOars(rower);
  const before = harmony(rower);
  rower.wait(5);
  expect(harmony(rower)).toBe(before);
  rower.wait(12);
  expect(harmony(rower)).toBeLessThan(before);
  expect(harmony(rower)).toBeGreaterThan(before / 3);
});

test("short, hurried strokes get you somewhere too, but without harmony", async () => {
  const rower = await newRower();
  const { x } = rower;
  for (let i = 0; i < 40; i++) rower.console.play(12, i % 2 ? left : right);
  expect(rower.x - x).toBeGreaterThan(8 * 6);
  expect(harmony(rower)).toBe(0);
});

test("the light swells while you pull and ebbs when you lean forward", async () => {
  const rower = await newRower();
  reach(rower);
  rower.console.play(12, right);
  const early = rower.clarity;
  pull(rower);
  const swollen = rower.clarity;
  rower.console.play(150, left);
  expect(early).toBeLessThan(swollen - 2);
  expect(rower.clarity).toBeLessThan(swollen - 2);
});
