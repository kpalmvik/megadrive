import { beforeAll, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { Rower } from "./rower.ts";
import { right } from "./sea.ts";

let game: Awaited<ReturnType<typeof buildRom>>;
const newRower = async () => new Rower(await Console.switchOn(game));
const lead = (rower: Rower) => rower.console.u16("probeOtherX") - rower.x;

beforeAll(async () => {
  game = await buildRom();
});

test("when you do nothing, the light comes close and turns back, again and again", async () => {
  const rower = await newRower();
  const leads = Array.from({ length: 70 }, () => {
    rower.wait(0.1);
    return lead(rower);
  });
  expect(Math.min(...leads)).toBeLessThan(50);
  expect(Math.max(...leads)).toBeGreaterThan(90);
});

test("if nobody presses anything, the oars show how it's done, once", async () => {
  const rower = await newRower();
  const start = rower.x;
  rower.wait(7);
  expect(rower.x).toBe(start);
  rower.wait(10);
  const shown = rower.x;
  expect(shown).toBeGreaterThan(start + 40);
  rower.wait(20);
  expect(rower.x).toBe(shown);
});

test("someone who rows is never rowed for", async () => {
  const rower = await newRower();
  rower.stroke(right, 8);
  const { x } = rower;
  rower.wait(20);
  expect(rower.x).toBe(x);
});
