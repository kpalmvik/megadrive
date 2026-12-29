import { expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { LAST_LILIES, MOORING } from "./lake.ts";
import { left, right, Rower } from "./rower.ts";
import { find, spritesOf } from "./sprites.ts";
import { stars } from "./stars.ts";

const MIDDLE = 3700;
const NEAR_HOME = MOORING - 270;
const inHarmonyAt = async (x: number) =>
  new Rower(await Console.switchOn(await buildRom((source) => source.replace("#define START_X 42", `#define START_X ${x}`).replace("#define FIRST_HARMONY 0", "#define FIRST_HARMONY 12").replace("#define FIRST_VOICES 4", "#define FIRST_VOICES 12"))));

/** How many notes are heard during a whole stroke. */
function notesInAStroke(rower: Rower) {
  rower.console.play(300, left);
  const before = rower.console.u16("probeNotes");
  rower.follow();
  return rower.console.u16("probeNotes") - before;
}

test("the closer to home, the fewer the voices", async () => {
  const [early, late] = (await Promise.all([inHarmonyAt(MIDDLE), inHarmonyAt(NEAR_HOME)])).map(notesInAStroke);
  expect(early).toBeGreaterThanOrEqual(8);
  expect(late).toBeLessThanOrEqual(3);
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
