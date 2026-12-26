import { beforeAll, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { isInScale } from "./ear.ts";
import { Rower } from "./rower.ts";
import { right } from "./sea.ts";

const left = { left: true };
let game: Awaited<ReturnType<typeof buildRom>>;
let harmonious: typeof game;

beforeAll(async () => {
  game = await buildRom();
  harmonious = await buildRom((source) => source.replace("#define FIRST_HARMONY 0", "#define FIRST_HARMONY 12"));
});

const rowerWith = async (rom: typeof game) => new Rower(await Console.switchOn(rom));

/** How many different colours the open sky in the water has, and how much green and violet there is. */
function sky({ console }: Rower) {
  const { rgba, width } = console.picture();
  let green = 0;
  let violet = 0;
  for (let y = 112; y < 184; y++)
    for (let x = 180; x < 312; x++) {
      const at = (y * width + x) * 4;
      const [r, g, b] = rgba.slice(at, at + 3);
      if (g > b + 20 && g > r + 20) green++;
      if (r > g + 40 && b > g + 40) violet++;
    }
  return { green, violet };
}

test("keeping the pace unfolds northern lights in the water, and they shine on when you rest", async () => {
  const [new_, settled] = [await rowerWith(game), await rowerWith(harmonious)];
  for (const rower of [new_, settled]) rower.wait(17);
  expect(sky(new_).green).toBeLessThan(50);
  expect(sky(new_).violet).toBeLessThan(10);
  expect(sky(settled).green).toBeGreaterThan(400);
  expect(sky(settled).violet).toBeGreaterThan(50);
});

test("they come little by little", async () => {
  const rower = await rowerWith(game);
  const greens: number[] = [];
  for (let i = 0; i < 12; i++) {
    rower.console.play(110, right);
    rower.console.play(110, left);
    greens.push(rower.console.u16("probeAurora"));
  }
  expect(greens[2]).toBeLessThan(10);
  expect(greens[6]).toBeGreaterThan(greens[2]);
  expect(greens[11]).toBeGreaterThan(greens[6]);
});

test("the oars play one note a stroke at first, and a whole figure when you have kept the pace", async () => {
  const notesDuringAStroke = async (rom: typeof game) => {
    const rower = await rowerWith(rom);
    rower.console.play(130, left);
    const before = rower.console.u16("probeNotes");
    rower.console.play(130, right);
    rower.console.play(130, left);
    return rower.console.u16("probeNotes") - before;
  };
  // The waiting light may call once in the meantime.
  expect(await notesDuringAStroke(game)).toBeLessThanOrEqual(2);
  expect(await notesDuringAStroke(harmonious)).toBeGreaterThanOrEqual(6);
});

test("everything the oars can play is in the same scale", async () => {
  const { readFileSync } = await import("node:fs");
  const source = readFileSync(new URL("../main.c", import.meta.url), "utf8");
  const song = source.match(/static const u8 song\[.*?\] = \{(.*?)\};/s)![1];
  const notes = song.match(/\d+/g)!.map(Number);
  expect(notes.length).toBe(32);
  expect(notes.filter((note) => !isInScale(note))).toEqual([]);
});
