import { beforeAll, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { Rower } from "./rower.ts";
import { atSea } from "./sea.ts";

let game: Awaited<ReturnType<typeof buildRom>>;
const right = { right: true };
let sea: typeof game;
const newRower = async (where = game) => new Rower(await Console.switchOn(where));

beforeAll(async () => {
  game = await buildRom();
  sea = await buildRom(atSea);
});

test("a stroke moves the boat, and the glide runs out after seven seconds", async () => {
  const rower = await newRower();
  const start = rower.x;
  rower.stroke(right, 5.5);
  const almost = rower.x;
  rower.wait(1.8);
  const end = rower.x;
  rower.wait(3);
  expect(almost).toBeGreaterThan(start + 45);
  expect(end).toBeGreaterThanOrEqual(almost);
  expect(rower.x).toBe(end);
});

test("at sea, a stroke blinds the water, and it is still again three seconds later", async () => {
  const rower = await newRower(sea);
  expect(rower.clarity).toBe(8);
  rower.stroke(right, 1);
  expect(rower.clarity).toBe(0);
  rower.wait(1.2);
  expect(rower.clarity).toBeGreaterThan(0);
  expect(rower.clarity).toBeLessThan(8);
  rower.wait(1);
  expect(rower.clarity).toBe(8);
});

test("at sea, after a few strokes in a row, you have to rest to see, while the boat glides on", async () => {
  const rower = await newRower(sea);
  for (let i = 0; i < 4; i++) rower.stroke(right, 2.5);
  expect(rower.clarity).toBeLessThan(6);
  rower.wait(1.5);
  expect(rower.clarity).toBe(8);
  const seeing = rower.x;
  rower.wait(3);
  expect(rower.x).toBeGreaterThan(seeing + 5);
});

test("up and down let the boat drift towards a shore, without a stroke", async () => {
  const rower = await newRower();
  const { x, y } = rower;
  rower.console.play(120, { down: true });
  expect(rower.y).toBeGreaterThan(y + 15);
  expect(rower.x).toBe(x);
  expect(rower.clarity).toBe(0);
  rower.console.play(120, { up: true });
  expect(Math.abs(rower.y - y)).toBeLessThanOrEqual(5);
});

test("you can row and drift at the same time", async () => {
  const straight = await newRower();
  straight.console.play(90, right);
  const slanting = await newRower();
  slanting.console.play(90, { right: true, down: true });
  expect(slanting.x).toBe(straight.x);
  expect(slanting.y).toBeGreaterThan(straight.y + 10);
});

test("holding a button down is still only one stroke", async () => {
  const pressed = await newRower();
  pressed.stroke(right, 8);
  const held = await newRower();
  held.console.play(8 * 60, right);
  expect(held.x).toBe(pressed.x);
});

test("any other button is a stroke the way the boat is pointing", async () => {
  const rower = await newRower();
  const start = rower.x;
  rower.stroke({ a: true }, 7);
  expect(rower.x).toBeGreaterThan(start + 45);
});

test("a European console rows just as fast, though it draws fewer pictures", async () => {
  const american = await newRower();
  const european = new Rower(await Console.switchOn(game, { european: true }), 50);
  for (const rower of [american, european]) for (let i = 0; i < 3; i++) rower.stroke(right, 5);
  expect(european.console.u16("probeFrame")).toBeLessThan(american.console.u16("probeFrame") - 100);
  expect(Math.abs(european.x - american.x)).toBeLessThanOrEqual(4);
});
