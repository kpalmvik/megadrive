import { beforeAll, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { Rower } from "./rower.ts";

let game: Awaited<ReturnType<typeof buildRom>>;
const right = { right: true };
const newRower = async () => new Rower(await Console.switchOn(game));

beforeAll(async () => {
  game = await buildRom((source) => source.replace(/#define REEDS_SLOW \w+/, "#define REEDS_SLOW FALSE"));
});

test("a stroke moves the boat, and the glide runs out after ten seconds", async () => {
  const rower = await newRower();
  const start = rower.x;
  rower.stroke(right, 8);
  const almost = rower.x;
  rower.wait(2.2);
  const end = rower.x;
  rower.wait(3);
  expect(almost).toBeGreaterThan(start + 100);
  expect(end).toBeGreaterThanOrEqual(almost);
  expect(rower.x).toBe(end);
});

test("a stroke blinds the water, which starts to clear after three seconds", async () => {
  const rower = await newRower();
  expect(rower.clarity).toBe(8);
  rower.stroke(right, 1);
  expect(rower.clarity).toBe(0);
  rower.wait(1.9);
  expect(rower.clarity).toBe(0);
  rower.wait(1.2);
  expect(rower.clarity).toBeGreaterThan(0);
  expect(rower.clarity).toBeLessThan(8);
  rower.wait(2.4);
  expect(rower.clarity).toBe(8);
});

test("the water stays blind for longer when you hurry", async () => {
  const rower = await newRower();
  for (let i = 0; i < 6; i++) {
    rower.stroke(right, 0.5);
    expect(rower.clarity).toBe(0);
  }
  rower.wait(3.2);
  expect(rower.clarity).toBe(0);
  rower.wait(6);
  expect(rower.clarity).toBe(8);
});

test("pressing two directions almost at once is one stroke, not two", async () => {
  const straight = await newRower();
  straight.stroke(right, 10);
  const slanting = await newRower();
  const { x, y } = slanting;
  slanting.console.play(3, right);
  slanting.stroke({ right: true, up: true }, 10);
  expect(slanting.y).toBeLessThan(y - 15);
  expect(slanting.x - x).toBeGreaterThan(80);
  expect(slanting.x).toBeLessThan(straight.x);
});

test("holding a button down is still only one stroke", async () => {
  const pressed = await newRower();
  pressed.stroke(right, 12);
  const held = await newRower();
  held.console.play(12 * 60, right);
  expect(held.x).toBe(pressed.x);
});

test("any other button is a stroke the way the boat is pointing", async () => {
  const rower = await newRower();
  const start = rower.x;
  rower.stroke({ a: true }, 10);
  expect(rower.x).toBeGreaterThan(start + 100);
});

test("a European console rows just as fast, though it draws fewer pictures", async () => {
  const american = await newRower();
  const european = new Rower(await Console.switchOn(game, { european: true }), 50);
  for (const rower of [american, european]) for (let i = 0; i < 3; i++) rower.stroke(right, 9);
  expect(european.console.u16("probeFrame")).toBeLessThan(american.console.u16("probeFrame") - 200);
  expect(Math.abs(european.x - american.x)).toBeLessThanOrEqual(4);
});
