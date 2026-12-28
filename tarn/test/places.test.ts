import { expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { right, Rower } from "./rower.ts";
import { find, fullestLine } from "./sprites.ts";

const FIREFLIES = 7;
const rowerAt = async (x: number) =>
  new Rower(await Console.switchOn(await buildRom((source) => source.replace("#define START_X 84", `#define START_X ${x}`))));
const awake = ({ console }: Rower) => console.u16("probeAwake");
const spritesInSight = ({ console }: Rower) => fullestLine(console).count;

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

test("the swan and its young one sleep until you come, and then each does as it pleases", async () => {
  const rower = await rowerAt(2300);
  const { console } = rower;
  rower.wait(6);
  expect(find(console, "SWAN_ASLEEP")?.width).toBe(24);
  expect(find(console, "CYGNET_ASLEEP")?.width).toBe(16);
  while (!awake(rower)) rower.stroke(right, 3);
  rower.wait(1);
  expect(find(console, "SWAN_AWAKE")).toBeDefined();
  expect(find(console, "CYGNET_ASLEEP")).toBeDefined();
  const apart: number[] = [];
  while (!apart.length || find(console, "CYGNET_AWAKE")) {
    rower.wait(1);
    const [swan, cygnet] = [find(console, "SWAN_AWAKE"), find(console, "CYGNET_AWAKE")];
    if (swan && cygnet) apart.push(swan.x - cygnet.x);
    if (!swan) break;
  }
  expect(Math.max(...apart) - Math.min(...apart)).toBeGreaterThan(20);
  expect(find(console, "CYGNET_ASLEEP")).toBeDefined();
  expect(find(console, "SWAN_AWAKE")).toBeDefined();
  rower.wait(20);
  expect(find(console, "SWAN_ASLEEP")).toBeDefined();
});

async function wokenBy(stroke: number) {
  const rower = await rowerAt(640);
  while (rower.x < 880) rower.stroke(right, stroke);
  return awake(rower);
}

test("what you pass at an even pace wakes up without a rest, and sleeps on if you hurry", async () => {
  expect(await Promise.all([wokenBy(2), wokenBy(2.7), wokenBy(1)])).toEqual([1, 1, 0]);
});
