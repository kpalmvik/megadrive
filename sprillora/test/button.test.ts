import { beforeAll, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { LAP, waitFor, watch } from "./audience.ts";
import { Console } from "./console.ts";

let show: Console;
let worst: ReturnType<typeof watch>;

beforeAll(async () => {
  show = await Console.switchOn(await buildRom());
  waitFor(show, 1);
  worst = watch(show, LAP, (frame) => ({ a: frame % 4 < 2 }));
});

test("hammering the button for a whole lap makes no frame late", () => {
  expect(show.u16("probeLateFrames")).toBe(0);
});

test("hammering the button never sends too much to the video chip", () => {
  expect(worst.bytesSent).toBeLessThan(7 * 1024);
});

test("hammering the button never fills a line with sprites", () => {
  expect(worst.spritesOnLine).toBeLessThanOrEqual(20);
  expect(worst.spritePixelsOnLine).toBeLessThanOrEqual(320);
  expect(worst.spritesInAll).toBeLessThan(80);
});

test("extra rockets burst when the show can spare a palette, and pop when it can't", () => {
  expect(show.u16("probeExtraBursts")).toBeGreaterThan(5);
  expect(show.u16("probeExtraPops")).toBeGreaterThan(5);
});

test("extra rockets never cut the show's own bursts short", () => {
  expect(show.u16("probeCutShort")).toBe(0);
});
