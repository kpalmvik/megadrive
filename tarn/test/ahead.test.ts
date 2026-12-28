import { expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { right, Rower } from "./rower.ts";
import { spritesOf } from "./sprites.ts";

const BOAT = { left: 60, right: 150 };

test("nothing but the boat stands still in the picture while you row, so nothing looks like a stuck pixel", async () => {
  const rower = new Rower(await Console.switchOn(await buildRom()));
  const places = () => new Set(spritesOf(rower.console).filter(({ x }) => x < BOAT.left || x > BOAT.right).map(({ x, y, tile }) => [x, y, tile].join()));
  rower.stroke(right, 3);
  const before = places();
  rower.stroke(right, 3);
  expect(before.size).toBeGreaterThan(0);
  expect([...places()].filter((place) => before.has(place))).toEqual([]);
});
