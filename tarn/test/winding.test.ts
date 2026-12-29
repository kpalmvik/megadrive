import { expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { LAST_LILIES, MOORING } from "./lake.ts";
import { left, right, Rower } from "./rower.ts";
import { find, spritesOf } from "./sprites.ts";
import { stars } from "./stars.ts";

const MIDDLE = 1700;
const NEAR_HOME = MOORING - 270;
const inHarmonyAt = async (x: number) =>
  new Rower(await Console.switchOn(await buildRom((source) => source.replace("#define START_X 42", `#define START_X ${x}`).replace("#define FIRST_HARMONY 0", "#define FIRST_HARMONY 12"))));

/** How long it takes to pull and to reach forward again, and how many notes are heard. */
function stroke({ console }: Rower) {
  const oars = () => console.u16("probeOars");
  while (oars() > 0) console.play(1, left);
  const before = console.u16("probeNotes");
  let [pulling, reaching] = [0, 0];
  for (; oars() < 256 && pulling < 600; pulling++) console.play(1, right);
  for (; oars() > 0 && reaching < 600; reaching++) console.play(1, left);
  return { pull: pulling / 60, reach: reaching / 60, notes: console.u16("probeNotes") - before };
}

test("the closer to home, the slower the strokes and the fewer the voices", async () => {
  const [early, late] = (await Promise.all([inHarmonyAt(MIDDLE), inHarmonyAt(NEAR_HOME)])).map(stroke);
  expect(early.pull).toBeLessThan(2.1);
  expect(late.pull).toBeGreaterThan(early.pull + 2);
  expect(early.notes).toBeGreaterThanOrEqual(8);
  expect(late.notes).toBeLessThanOrEqual(3);
});

test("and the darker the lake, however well you row, but it doesn't go out", async () => {
  const [middle, nearHome] = await Promise.all([inHarmonyAt(MIDDLE), inHarmonyAt(NEAR_HOME)]);
  for (const rower of [middle, nearHome]) rower.wait(17);
  expect(nearHome.glow).toBeLessThan(middle.glow - 4);
  expect(nearHome.glow).toBeGreaterThan(10);
  expect(stars(nearHome).length).toBeLessThan(stars(middle).length * 0.8);
  expect(stars(nearHome).length).toBeGreaterThan(20);
});

test("the last lilies close as you pass", async () => {
  const rower = await inHarmonyAt(LAST_LILIES - 76);
  const { console } = rower;
  expect(find(console, "LILY_2")).toBeDefined();
  expect(find(console, "LILY_0")).toBeUndefined();
  for (let i = 0; i < 40 && rower.x < LAST_LILIES + 264; i++) rower.stroke(right, 3);
  const buds = spritesOf(console).filter(({ tile }) => tile === find(console, "LILY_0")?.tile);
  expect(buds.length).toBeGreaterThan(0);
  expect(buds.every(({ x }) => x < 180)).toBe(true);
});

test("someone who keeps their own quicker pace doesn't lose their harmony when the oars get slower", async () => {
  const rower = await inHarmonyAt(MOORING - 570);
  for (let i = 0; i < 12; i++) rower.stroke(right, 2);
  expect(rower.console.u16("probeHarmony")).toBeGreaterThanOrEqual(10);
});

test("near home, a stroke is as slow as a slow breath, and just as long in as out", async () => {
  const { pull, reach } = stroke(await inHarmonyAt(NEAR_HOME));
  expect(pull + reach).toBeGreaterThan(9.5);
  expect(pull + reach).toBeLessThan(10.5);
  expect(Math.abs(pull - reach)).toBeLessThan(0.2);
});

test("strokes that slow still count as a pace", async () => {
  const rower = new Rower(await Console.switchOn(await buildRom((source) => source.replace("#define START_X 42", `#define START_X ${MOORING - 1000}`))));
  for (let i = 0; i < 4; i++) for (const lean of [left, right]) rower.console.play(5 * 60, lean);
  expect(rower.console.u16("probeHarmony")).toBeGreaterThanOrEqual(3);
});
