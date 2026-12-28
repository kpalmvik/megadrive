import { expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { right, Rower } from "./rower.ts";

test("the whole way home at a calm pace takes a few minutes, and everything wakes on the way", async () => {
  const rower = new Rower(await Console.switchOn(await buildRom()));
  let seconds = 0;
  while (!rower.isHome && seconds < 400) {
    rower.stroke(right, 3.6);
    seconds += 3.6;
  }
  expect(rower.isHome).toBe(true);
  expect(rower.console.u16("probeAwake")).toBe(4);
  expect(seconds).toBeGreaterThan(120);
  expect(seconds).toBeLessThan(300);
  expect(rower.console.u16("probeLateFrames")).toBe(0);
}, 180_000);
