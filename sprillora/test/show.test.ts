import { beforeAll, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { LAP, waitFor, watch } from "./audience.ts";
import { Console } from "./console.ts";

let show: Console;
let worst: ReturnType<typeof watch>;

beforeAll(async () => {
  show = await Console.switchOn(await buildRom());
  waitFor(show, 1);
  worst = watch(show, LAP);
});

test("no frame of the show is late", () => {
  expect(show.u16("probeLateFrames")).toBe(0);
});

test("less than 7 KB is sent to the video chip in any frame", () => {
  expect(worst.bytesSent).toBeGreaterThan(3000);
  expect(worst.bytesSent).toBeLessThan(7 * 1024);
});

test("no sprite is dropped because a line is full", () => {
  expect(worst.spritesOnLine).toBeLessThanOrEqual(20);
  expect(worst.spritePixelsOnLine).toBeLessThanOrEqual(320);
  expect(worst.spritesInAll).toBeLessThan(80);
});

test("no burst is cut short because the table reuses its palette too early", () => {
  expect(show.u16("probeCutShort")).toBe(0);
});

test("bursts that aren't lit have exactly the sky's colour", () => {
  expect(worst.framesWithVisibleTiles).toBe(0);
});

test("every burst's tiles are in place before it is lit", () => {
  expect(show.u16("probeUnprepared")).toBe(0);
});

test("no burst is cut off by another one", () => {
  expect(show.u16("probeClippedTiles")).toBe(0);
});
