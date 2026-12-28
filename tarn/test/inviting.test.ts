import { beforeAll, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { right, Rower } from "./rower.ts";

let game: Awaited<ReturnType<typeof buildRom>>;
const newRower = async () => new Rower(await Console.switchOn(game));

beforeAll(async () => {
  game = await buildRom();
});

test("if nobody presses anything, the oars soon show how it's done, once", async () => {
  const rower = await newRower();
  const start = rower.x;
  rower.wait(4);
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
