import { readFileSync } from "node:fs";
import { expect, test } from "vitest";

const D = 2;
const FILL = 0x80;
const source = readFileSync(new URL("../main.c", import.meta.url), "utf8");
const table = source.match(/static const Bar song\[.*?\] = \{\n(.*?)\n\};/s)?.[1] ?? "";
const bars = [...table.matchAll(/^\s*\{(\d+), \{(\d+), (\d+)\}, \{(.*?)\}, (\d+)\}/gm)].map(([, bass, low, high, notes, call]) => {
  const all = notes.split(",").map((note) => ({ pitch: Number.parseInt(note, 10), isFill: note.includes("FILL") }));
  return { bass: Number(bass), pad: [Number(low), Number(high)], call: Number(call), all, tune: all.filter(({ pitch, isFill }) => pitch && !isFill).map(({ pitch }) => pitch) };
});
const pulls = bars.map(({ all }) => all[0].pitch);
const leaps = (notes: number[]) => notes.slice(1).map((note, i) => Math.abs(note - notes[i]));

test("the oars play a tune: it moves in small steps, and never leaps far", () => {
  expect(bars.length).toBe(8);
  const tune = bars.flatMap((bar) => bar.tune);
  expect(Math.max(...leaps(tune))).toBeLessThanOrEqual(7);
  expect(leaps(pulls).filter((leap) => leap <= 3).length).toBeGreaterThanOrEqual(5);
});

test("it climbs to one highest note and comes home to D", () => {
  const tune = bars.flatMap((bar) => bar.tune);
  const highest = Math.max(...tune);
  expect(tune.filter((note) => note === highest).length).toBe(1);
  expect(pulls.at(-1)! % 12).toBe(D);
  expect(tune.at(-1)! % 12).toBe(D);
  expect(bars.at(-1)!.bass % 12).toBe(D);
});

const isATriad = (notes: number[]) =>
  Array.from({ length: 12 }, (_, root) => root).some((root) =>
    [3, 4].some((third) => notes.every((note) => [0, third, 7].includes((note - root + 12) % 12))),
  );

test("the deep note, the chord, the note you pull, the accompaniment and the light's call always make one chord", () => {
  for (const { bass, pad, all, call } of bars)
    expect(isATriad([bass, ...pad, all[0].pitch, call, ...all.filter(({ isFill }) => isFill).map(({ pitch }) => pitch)])).toBe(true);
});
