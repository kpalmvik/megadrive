import { beforeAll, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { left, right, Rower } from "./rower.ts";
import { stars } from "./stars.ts";

const FULL_GLOW = 32;
const NOTICEABLE = 4; // of 255, in the mean of the whole picture
let game: Awaited<ReturnType<typeof buildRom>>;
let harmonious: typeof game;
const rowerWith = async (rom: typeof game) => new Rower(await Console.switchOn(rom));

beforeAll(async () => {
  game = await buildRom();
  harmonious = await buildRom((source) => source.replace("#define FIRST_HARMONY 0", "#define FIRST_HARMONY 12"));
});

function brightness({ console }: Rower) {
  const { rgba } = console.picture();
  let sum = 0;
  for (let i = 0; i < rgba.length; i += 4) sum += rgba[i] * 0.299 + rgba[i + 1] * 0.587 + rgba[i + 2] * 0.114;
  return sum / (rgba.length / 4);
}

/** The brightness of the whole picture, ten times a second. */
function watch(rower: Rower, seconds: number, buttons = {}) {
  return Array.from({ length: seconds * 10 }, () => {
    rower.console.play(6, buttons);
    return brightness(rower);
  });
}

const largestJump = (levels: number[]) => Math.max(...levels.slice(1).map((level, i) => Math.abs(level - levels[i])));
const deepestDip = (levels: number[]) => Math.max(...levels.map((level, i) => Math.max(...levels.slice(0, i + 1)) - level));

test("the first stroke begins to light up the dark lake, and waiting doesn't", async () => {
  const rower = await rowerWith(game);
  rower.wait(2);
  expect(rower.glow).toBe(0);
  rower.stroke(right, 4);
  expect(rower.glow).toBeGreaterThanOrEqual(4);
});

test("while you keep the pace, the lake gets brighter without ever pulsing", async () => {
  const rower = await rowerWith(game);
  const levels: number[] = [];
  rower.reachForTheFirstStroke();
  for (let lean = right as object, i = 0; i < 400; i++) {
    const oars = rower.console.u16("probeOars");
    if (oars === 256) lean = left;
    if (oars === 0) lean = right;
    levels.push(...watch(rower, 0.1, lean));
  }
  expect(largestJump(levels)).toBeLessThan(NOTICEABLE);
  expect(deepestDip(levels)).toBeLessThan(NOTICEABLE);
  expect(rower.glow).toBe(FULL_GLOW);
});

test("the light stays when you rest, and fades slowly if you stay away", async () => {
  const rower = await rowerWith(harmonious);
  for (let i = 0; i < 5; i++) rower.stroke(right, 4);
  const bright = rower.glow;
  rower.wait(8);
  expect(rower.glow).toBeGreaterThanOrEqual(bright);
  const levels = watch(rower, 60);
  expect(largestJump(levels)).toBeLessThan(NOTICEABLE);
  expect(rower.glow).toBeLessThan(bright / 2);
});

test("a lake that has been left alone is dark again", async () => {
  const rower = await rowerWith(game);
  rower.stroke(right, 4);
  expect(rower.glow).toBeGreaterThan(0);
  rower.wait(30);
  expect(rower.glow).toBe(0);
});

test("hurrying leaves the lake dimmer than an even pace does, but never puts it out", async () => {
  const [hurried, even] = [await rowerWith(game), await rowerWith(game)];
  for (let i = 0; i < 24; i++) hurried.stroke(right, 0.5);
  for (let i = 0; i < 4; i++) even.stroke(right, 3);
  expect(hurried.glow).toBeGreaterThan(0);
  expect(hurried.glow).toBeLessThan(even.glow);
});

test("the lake never gets brighter than a clear night", async () => {
  const rower = await rowerWith(harmonious);
  for (let i = 0; i < 9; i++) rower.stroke(right, 4);
  expect(rower.glow).toBe(FULL_GLOW);
  expect(brightness(rower)).toBeLessThan(70);
});

test("the stars sway from side to side in the water, and shine steadily", async () => {
  const everlasting = await buildRom((source) =>
    source.replace("#define FIRST_HARMONY 0", "#define FIRST_HARMONY 12").replace("if (harmony) harmony--;", "if (harmony) return;"),
  );
  const rower = await rowerWith(everlasting);
  rower.wait(35);
  const levels: number[] = [];
  const places: number[] = [];
  for (let i = 0; i < 40; i++) {
    rower.wait(0.5);
    levels.push(brightness(rower));
    const columns = stars(rower).filter(({ y }) => y >= 128 && y < 136).map(({ x }) => x); // each row sways in its own time
    places.push(columns.reduce((sum, x) => sum + x, 0) / columns.length);
  }
  expect(Math.max(...levels) - Math.min(...levels)).toBeLessThan(2);
  expect(Math.max(...places) - Math.min(...places)).toBeGreaterThan(5);
});

test("no reflection turns redder on the way than it was or will be", async () => {
  const REFLECTIONS = 48;
  const rower = await rowerWith(game);
  const redness = () => {
    const colours = rower.console.videoMemory("genesis_cram", REFLECTIONS * 2, 32);
    return Array.from({ length: 16 }, (_, i) => (colours.readUInt16LE(i * 2) & 7) - ((colours.readUInt16LE(i * 2) >> 3) & 7));
  };
  const seen = [redness()];
  for (let i = 0; i < 16; i++) {
    for (const buttons of [right, { left: true }]) {
      rower.console.play(50, buttons);
      seen.push(redness());
      rower.console.play(50, buttons);
      seen.push(redness());
    }
  }
  const [first, last] = [seen[0], seen[seen.length - 1]];
  for (const now of seen) now.forEach((red, i) => expect(red).toBeLessThanOrEqual(Math.max(first[i], last[i])));
});
