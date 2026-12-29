import { readFileSync } from "node:fs";
import { describe, expect, test } from "vitest";

const D = 2;
const source = readFileSync(new URL("../main.c", import.meta.url), "utf8");
const table = source.match(/static const Bar songs\[.*?\] = \{\n(.*?)\n\};/s)?.[1] ?? "";
const songs = table.split(/^ {4}\},?$/m).map((song) =>
  [...song.matchAll(/^\s*\{(\d+), \{(\d+), (\d+)\}, \{(.*?)\}\}/gm)].map(([, bass, low, high, notes]) => {
    const all = notes.split(",").map((note) => ({ pitch: Number.parseInt(note, 10), isFill: note.includes("FILL") }));
    return { bass: Number(bass), pad: [Number(low), Number(high)], all, tune: all.filter(({ pitch, isFill }) => pitch && !isFill).map(({ pitch }) => pitch) };
  }),
).filter((song) => song.length);
const leaps = (notes: number[]) => notes.slice(1).map((note, i) => Math.abs(note - notes[i]));

const isATriad = (notes: number[]) =>
  Array.from({ length: 12 }, (_, root) => root).some((root) =>
    [3, 4].some((third) => notes.every((note) => [0, third, 7].includes((note - root + 12) % 12))),
  );

test("there are four tunes, and no two begin alike", () => {
  expect(songs.length).toBe(4);
  expect(new Set(songs.map(([first, second]) => [...first.tune, ...second.tune].join())).size).toBe(4);
});

describe.each(songs.map((bars, i) => ({ bars, number: i + 1 })))("tune $number", ({ bars }) => {
  const tune = bars.flatMap((bar) => bar.tune);

  test("moves in small steps, and never leaps far", () => {
    expect(bars.length).toBe(8);
    expect(Math.max(...leaps(tune))).toBeLessThanOrEqual(7);
    expect(leaps(tune).filter((leap) => leap <= 3).length).toBeGreaterThanOrEqual(leaps(tune).length * 0.7);
  });

  test("climbs to one highest note and comes home to D", () => {
    const highest = Math.max(...tune);
    expect(tune.filter((note) => note === highest).length).toBe(1);
    expect(tune.at(-1)! % 12).toBe(D);
    expect(bars.at(-1)!.bass % 12).toBe(D);
  });

  test("is always in one chord with the deep note, the pad and the accompaniment", () => {
    for (const { bass, pad, all } of bars)
      expect(isATriad([bass, ...pad, all[0].pitch, ...all.filter(({ isFill }) => isFill).map(({ pitch }) => pitch)]), `over ${bass}`).toBe(true);
  });
});

test("the steps up to the song rise all the way, each in one chord with its deep note", () => {
  const steps = [...(source.match(/static const Bar climb\[.*?\] = \{\n(.*?)\n\};/s)?.[1] ?? "").matchAll(/\.deep = (\d+), \.notes = \{(\d+), SILENT, (\d+), SILENT\}/g)].map(([, ...notes]) => notes.map(Number));
  expect(steps.length).toBe(12);
  const pulls = steps.map(([, pull]) => pull);
  expect(pulls[0] % 12).toBe(D);
  for (const step of pulls.slice(1).map((note, i) => note - pulls[i])) expect([1, 2]).toContain(step);
  for (const step of steps) expect(isATriad(step), `${step}`).toBe(true);
});
