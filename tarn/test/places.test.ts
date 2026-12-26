import { expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { right, Rower } from "./rower.ts";
import { fullestLine } from "./sprites.ts";

const LAP = 4096;
const FIREFLIES = 7;
const FEATHER = "6,6,7";
const rowerAt = async (x: number) =>
  new Rower(await Console.switchOn(await buildRom((source) => source.replace("#define START_X 84", `#define START_X ${x}`))));
const awake = ({ console }: Rower) => console.u16("probeAwake");
const spritesInSight = ({ console }: Rower) => fullestLine(console).count;

function feathers({ console, x }: Rower) {
  const { rgba, width } = console.picture();
  const columns: number[] = [];
  for (let i = 0; i < rgba.length; i += 4)
    if ([rgba[i], rgba[i + 1], rgba[i + 2]].map((part) => part >> 5).join() === FEATHER) columns.push(((i / 4) % width) - 104 + x);
  return { count: columns.length, middle: columns.reduce((sum, column) => sum + column, 0) / columns.length };
}

test("fireflies rise one by one where the deer stands", async () => {
  const rower = await rowerAt(1400);
  const before = spritesInSight(rower);
  rower.reachForTheFirstStroke();
  rower.wait(1);
  expect(awake(rower)).toBe(1);
  const some = spritesInSight(rower);
  rower.wait(4);
  expect(some).toBeGreaterThan(before);
  expect(some).toBeLessThan(before + FIREFLIES);
  expect(spritesInSight(rower)).toBe(before + FIREFLIES);
});

test("two swans sleep until you rest beside them, and then they swim along for a while", async () => {
  const rower = await rowerAt(2300);
  rower.wait(4);
  const asleep = feathers(rower);
  expect(asleep.count).toBeGreaterThan(60);
  rower.wait(4);
  expect(Math.abs(feathers(rower).middle - asleep.middle)).toBeLessThan(4);
  while (!awake(rower)) rower.stroke(right, 3);
  rower.wait(9);
  const swimming = feathers(rower);
  expect(swimming.middle).toBeGreaterThan(asleep.middle + 20);
  rower.wait(30);
  const resting = feathers(rower).middle;
  rower.wait(5);
  expect(Math.abs(feathers(rower).middle - resting)).toBeLessThan(4);
});

test("when you have come round, the light settles by the jetty for as long as you rest there", async () => {
  const rower = await rowerAt(LAP - 60);
  while (rower.x > LAP / 2) rower.stroke(right, 3);
  rower.wait(12);
  expect(rower.x).toBeLessThan(140);
  const settled = rower.x + rower.lead;
  expect(settled).toBeGreaterThan(0);
  expect(settled).toBeLessThan(64);
  for (let i = 0; i < 4; i++) rower.stroke(right, 3);
  expect(rower.x + rower.lead).toBeGreaterThan(200);
});
