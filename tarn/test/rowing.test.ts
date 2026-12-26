import { beforeAll, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { right, Rower } from "./rower.ts";

let game: Awaited<ReturnType<typeof buildRom>>;
const newRower = async () => new Rower(await Console.switchOn(game));

beforeAll(async () => {
  game = await buildRom();
});

test("a stroke moves the boat, and the glide runs out after seven seconds", async () => {
  const rower = await newRower();
  const start = rower.x;
  rower.stroke(right, 5.5);
  const almost = rower.x;
  rower.wait(1.8);
  const end = rower.x;
  rower.wait(3);
  expect(almost).toBeGreaterThan(start + 40);
  expect(end).toBeGreaterThanOrEqual(almost);
  expect(rower.x).toBe(end);
});

test("up and down let the boat drift towards a shore, without a stroke", async () => {
  const rower = await newRower();
  const { x, y } = rower;
  rower.console.play(120, { down: true });
  expect(rower.y).toBeGreaterThan(y + 15);
  expect(rower.x).toBe(x);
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
  held.reachForTheFirstStroke();
  held.console.play(8 * 60, right);
  expect(held.x).toBe(pressed.x);
});

test("a European console rows just as fast, though it draws fewer pictures", async () => {
  const american = await newRower();
  const european = new Rower(await Console.switchOn(game, { european: true }), 50);
  for (const rower of [american, european]) for (let i = 0; i < 3; i++) rower.stroke(right, 5);
  expect(european.console.u16("probeFrame")).toBeLessThan(american.console.u16("probeFrame") - 100);
  expect(Math.abs(european.x - american.x)).toBeLessThanOrEqual(4);
});
