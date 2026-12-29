import { expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { MOORING } from "./lake.ts";
import { right, Rower } from "./rower.ts";
import { findAll } from "./sprites.ts";

const HULL = { left: 104 - 21, right: 104 + 21 }; // the boat stays there on the screen
const START = /#define START_X \d+/;

/** Where the planks begin and end on the screen. Each half is 32 pixels wide. */
function planks({ console }: Rower) {
  const halves = findAll(console, "JETTY").filter(({ x }) => x > -32 && x < 320);
  return { left: Math.min(...halves.map(({ x }) => x)), right: Math.max(...halves.map(({ x }) => x)) + 32 };
}

function expectToLieAlongside(rower: Rower) {
  const { left, right } = planks(rower);
  expect(left).toBeLessThanOrEqual(HULL.left);
  expect(right).toBeGreaterThanOrEqual(HULL.right);
}

test("the boat lies alongside the jetty when you set out", async () => {
  expectToLieAlongside(new Rower(await Console.switchOn(await buildRom())));
});

test("and alongside the other one when you have come home", async () => {
  const rower = new Rower(await Console.switchOn(await buildRom((source) => source.replace(START, `#define START_X ${MOORING - 130}`))));
  for (let i = 0; i < 30 && !rower.isHome; i++) rower.stroke(right, 3);
  expect(rower.isHome).toBe(true);
  expectToLieAlongside(rower);
});
