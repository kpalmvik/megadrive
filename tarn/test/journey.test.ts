import { expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { right, Rower } from "./rower.ts";

const START = 84;
const LAP = 4096;
const PLANE_A = 0xe000;
const PLANE_SIZE = 64 * 32 * 2;
const SCROLL_TABLE = 0xf000;
const LINES = 224;

const rowerFrom = async (start: number) =>
  new Rower(await Console.switchOn(await buildRom((source) => source.replace(`#define START_X ${START}`, `#define START_X ${start}`))));
const shifts = ({ console }: Rower) => {
  const table = console.videoMemory("video_ram", SCROLL_TABLE, LINES * 4);
  return Array.from({ length: LINES * 2 }, (_, i) => table.readInt16LE(i * 2));
};
const shore = ({ console }: Rower) => console.videoMemory("video_ram", PLANE_A, PLANE_SIZE).toString("hex");

test("the lake is round: row on, and you come back to the jetty without a seam", async () => {
  const rower = await rowerFrom(LAP - 150);
  let before = shifts(rower);
  let farthest = 0;
  for (let last = 0; rower.x >= last; ) {
    last = rower.x;
    rower.console.play(1, Math.floor(rower.console.u16("probeFrame") / 100) % 2 ? { left: true } : right);
    const now = shifts(rower);
    // The planes are loops of 512 pixels, so moving by a whole one can't be seen.
    farthest = Math.max(farthest, ...now.map((shift, i) => Math.abs((((shift - before[i] + 256) % 512) + 512) % 512 - 256)));
    before = now;
  }
  rower.console.play(60);
  expect(farthest).toBeLessThan(8);
  expect(rower.x).toBeLessThan(80);
  expect(shore(rower)).toBe(shore(await rowerFrom(rower.x)));
  expect(rower.console.u16("probeLightX")).toBeLessThan(320);
  expect(rower.console.u16("probeLateFrames")).toBe(0);
});

test("a whole lap at a calm pace takes a few minutes", async () => {
  const rower = await rowerFrom(START);
  let seconds = 0;
  for (let last = 0; rower.x >= last && seconds < 400; seconds += 3.6) {
    last = rower.x;
    rower.stroke(right, 3.6);
  }
  expect(rower.console.u16("probeAwake")).toBeGreaterThanOrEqual(2);
  expect(seconds).toBeGreaterThan(120);
  expect(seconds).toBeLessThan(260);
  expect(rower.console.u16("probeLateFrames")).toBe(0);
});
