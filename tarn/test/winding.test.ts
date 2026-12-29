import { beforeAll, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { MOORING } from "./lake.ts";
import { left, right, Rower } from "./rower.ts";
import { find, spritesOf } from "./sprites.ts";
import { stars } from "./stars.ts";

const MIDDLE = 1700;
const NEAR_HOME = MOORING - 270;
const inHarmonyAt = async (x: number) =>
  new Rower(await Console.switchOn(await buildRom((source) => source.replace("#define START_X 42", `#define START_X ${x}`).replace("#define FIRST_HARMONY 0", "#define FIRST_HARMONY 12"))));
let middle: Rower;
let nearHome: Rower;

beforeAll(async () => {
  [middle, nearHome] = await Promise.all([inHarmonyAt(MIDDLE), inHarmonyAt(NEAR_HOME)]);
});

/** How long a whole pull takes, and how many notes are heard during it and the way forward again. */
function stroke({ console }: Rower) {
  const oars = () => console.u16("probeOars");
  while (oars() > 0) console.play(1, left);
  const before = console.u16("probeNotes");
  let frames = 0;
  for (; oars() < 256 && frames < 600; frames++) console.play(1, right);
  while (oars() > 0) console.play(1, left);
  return { seconds: frames / 60, notes: console.u16("probeNotes") - before };
}

test("the closer to home, the slower the strokes and the fewer the voices", () => {
  const [early, late] = [stroke(middle), stroke(nearHome)];
  expect(early.seconds).toBeLessThan(2.1);
  expect(late.seconds).toBeGreaterThan(early.seconds + 0.7);
  expect(late.seconds).toBeLessThan(3.2);
  expect(early.notes).toBeGreaterThanOrEqual(8);
  expect(late.notes).toBeLessThanOrEqual(3);
});

test("and the darker the lake, however well you row, but it doesn't go out", async () => {
  for (const rower of [middle, nearHome]) rower.wait(17);
  expect(nearHome.glow).toBeLessThan(middle.glow - 4);
  expect(nearHome.glow).toBeGreaterThan(10);
  expect(stars(nearHome).length).toBeLessThan(stars(middle).length * 0.8);
  expect(stars(nearHome).length).toBeGreaterThan(20);
});

test("the last lilies close as you pass", async () => {
  const rower = await inHarmonyAt(2860);
  const { console } = rower;
  expect(find(console, "LILY_2")).toBeDefined();
  expect(find(console, "LILY_0")).toBeUndefined();
  for (let i = 0; i < 40 && rower.x < 3200; i++) rower.stroke(right, 3);
  const buds = spritesOf(console).filter(({ tile }) => tile === find(console, "LILY_0")?.tile);
  expect(buds.length).toBeGreaterThan(0);
  expect(buds.every(({ x }) => x < 180)).toBe(true);
});

test("someone who keeps their own quicker pace doesn't lose their harmony when the oars get slower", async () => {
  const rower = await inHarmonyAt(MOORING - 570);
  for (let i = 0; i < 12; i++) rower.stroke(right, 2);
  expect(rower.console.u16("probeHarmony")).toBeGreaterThanOrEqual(10);
});
