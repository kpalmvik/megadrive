import { expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { right, Rower } from "./rower.ts";
import { find, findAll, fullestLine } from "./sprites.ts";

const FIREFLIES = 7;
const rowerAt = async (x: number) =>
  new Rower(await Console.switchOn(await buildRom((source) => source.replace("#define START_X 42", `#define START_X ${x}`))));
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

function familyOf({ console }: Rower) {
  const [asleep, awake] = ["ASLEEP", "AWAKE"].map((state) => findAll(console, `SWAN_${state}`));
  const parents = [...asleep, ...awake].sort((a, b) => a.x - b.x);
  const youngIsAsleep = Boolean(find(console, "CYGNET_ASLEEP"));
  const young = find(console, "CYGNET_ASLEEP") ?? find(console, "CYGNET_AWAKE");
  return { behind: parents[0]?.x, young: young?.x, ahead: parents[1]?.x, parentsAwake: awake.length, youngIsAsleep, count: parents.length + (young ? 1 : 0) };
}

test("two swans sleep with their young one between them, and wake up one at a time", async () => {
  const rower = await rowerAt(2300);
  rower.wait(6);
  expect(familyOf(rower)).toMatchObject({ count: 3, parentsAwake: 0, youngIsAsleep: true });
  while (!awake(rower)) rower.stroke(right, 3);
  const woke: string[] = [];
  for (let i = 0; i < 50; i++) {
    const { parentsAwake, youngIsAsleep } = familyOf(rower);
    const state = `${parentsAwake}${youngIsAsleep ? "" : " and young"}`;
    if (woke.at(-1) !== state) woke.push(state);
    rower.wait(0.1);
  }
  expect(woke).toEqual(["1", "2", "2 and young"]);
});

test("they swim at their own pace but never leave their young one, and fall asleep together", async () => {
  const rower = await rowerAt(2300);
  while (!awake(rower)) rower.stroke(right, 3);
  const onTheLake = () => familyOf(rower).young + rower.x;
  const from = onTheLake();
  while (familyOf(rower).youngIsAsleep) rower.wait(0.5);
  const spans = new Set<number>();
  let seconds = 0;
  for (; !familyOf(rower).youngIsAsleep && seconds < 60; seconds += 0.5) {
    const { behind, young, ahead, parentsAwake, count } = familyOf(rower);
    expect(count).toBe(3);
    expect(parentsAwake).toBe(2);
    expect(young).toBeGreaterThan(behind + 20);
    expect(young).toBeLessThan(ahead - 14);
    expect(ahead - behind).toBeLessThan(90);
    spans.add(ahead - behind);
    rower.wait(0.5);
  }
  expect(spans.size).toBeGreaterThan(3);
  expect(seconds).toBeGreaterThan(10);
  expect(seconds).toBeLessThan(40);
  expect(familyOf(rower).parentsAwake).toBe(0);
  expect(onTheLake()).toBeGreaterThan(from + 60);
});

async function wokenBy(row: (rower: Rower) => void) {
  const rower = await rowerAt(640);
  while (rower.x < 880) row(rower);
  return awake(rower);
}

test("what you pass wakes up without a rest if you follow the oars, and sleeps on if you hurry", async () => {
  expect(await wokenBy((rower) => rower.follow())).toBe(1);
  expect(await wokenBy((rower) => rower.stroke(right, 1))).toBe(0);
});

test.each([
  ["lilies", 250],
  ["house", 790],
  ["fireflies", 1420],
  ["swans", 2390],
])("the %s wake up without a sound, because all the music comes from your oars", async (_, x) => {
  const rower = await rowerAt(x);
  rower.wait(4);
  expect(awake(rower)).toBe(1);
  expect(rower.console.u16("probeNotes")).toBe(0);
});
