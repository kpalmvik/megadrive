import { beforeAll, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { right, Rower } from "./rower.ts";
import { stars } from "./stars.ts";

const left = { left: true };
let game: Awaited<ReturnType<typeof buildRom>>;
let harmonious: typeof game;

beforeAll(async () => {
  game = await buildRom();
  harmonious = await buildRom((source) => source.replace("#define FIRST_HARMONY 0", "#define FIRST_HARMONY 12").replace("#define FIRST_VOICES 4", "#define FIRST_VOICES 12"));
});

const rowerWith = async (rom: typeof game) => new Rower(await Console.switchOn(rom));

test("keeping the pace brings out the stars in the water, and they stay when you rest", async () => {
  const [new_, settled] = [await rowerWith(game), await rowerWith(harmonious)];
  for (const rower of [new_, settled]) rower.wait(17);
  expect(stars(new_).length).toBeLessThan(10);
  expect(stars(settled).length).toBeGreaterThan(200);
});

test("they come little by little", async () => {
  const rower = await rowerWith(game);
  const counts: number[] = [];
  for (let i = 0; i < 12; i++) {
    rower.follow();
    counts.push(stars(rower).length);
  }
  expect(counts[1]).toBeLessThan(10);
  expect(counts[6]).toBeGreaterThan(counts[1] + 30);
  expect(counts[9]).toBeGreaterThan(counts[6] + 30);
});

test("the oars play a note over a bass at first, and a whole arrangement when the song has gone on for a while", async () => {
  const notesDuringAStroke = async (rom: typeof game) => {
    const rower = await rowerWith(rom);
    rower.console.play(300, left);
    const before = rower.console.u16("probeNotes");
    rower.follow();
    return rower.console.u16("probeNotes") - before;
  };
  expect(await notesDuringAStroke(game)).toBeLessThanOrEqual(3);
  expect(await notesDuringAStroke(harmonious)).toBeGreaterThanOrEqual(8);
});
