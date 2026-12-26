import { beforeAll, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { Rower } from "./rower.ts";
import { right } from "./sea.ts";

let game: Awaited<ReturnType<typeof buildRom>>;
const newRower = async () => new Rower(await Console.switchOn(game));
const glow = (rower: Rower) => rower.clarity;
const awake = ({ console }: Rower) => console.u16("probeAwake");
const lead = (rower: Rower) => rower.console.u16("probeOtherX") - rower.x;

beforeAll(async () => {
  game = await buildRom();
});

function rowUntilAwake(rower: Rower, wanted: number, mostStrokes: number) {
  let strokes = 0;
  while (awake(rower) < wanted && strokes++ < mostStrokes) rower.stroke(right, 3);
  return strokes;
}

test("the light waits a few strokes away, and something wakes up when you reach it", async () => {
  const rower = await newRower();
  rower.stroke(right, 9);
  const waiting = rower.console.u16("probeOtherX");
  rower.wait(5);
  expect(Math.abs(rower.console.u16("probeOtherX") - waiting)).toBeLessThanOrEqual(12);
  expect(awake(rower)).toBe(0);
  expect(rowUntilAwake(rower, 1, 6)).toBeLessThanOrEqual(5);
  rower.wait(3);
  expect(glow(rower)).toBe(8);
});

test("then it leads you on to the next place", async () => {
  const rower = await newRower();
  rowUntilAwake(rower, 1, 8);
  rower.wait(12);
  expect(lead(rower)).toBeGreaterThan(80);
  expect(rowUntilAwake(rower, 2, 12)).toBeLessThanOrEqual(9);
});

test("you can hurry past without waking anything, and the light comes after you", async () => {
  const rower = await newRower();
  for (let i = 0; i < 60 && rower.x < 420; i++) rower.stroke(right, 0.8);
  expect(awake(rower)).toBe(0);
  rower.wait(2);
  expect(lead(rower)).toBeGreaterThan(50);
});

test("the light is always in sight", async () => {
  const rower = await newRower();
  for (let i = 0; i < 40 && rower.console.u16("probePlace") === 0; i++) {
    rower.stroke(right, [3, 1, 6][i % 3]);
    const x = rower.console.u16("probeLightX");
    expect(x).toBeGreaterThan(0);
    expect(x).toBeLessThan(312);
  }
});
