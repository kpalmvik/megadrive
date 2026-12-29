import { expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { left, right, Rower } from "./rower.ts";

const FORWARD = 0;
const BACK = 256;

test("the whole way home takes five to six minutes if you follow the oars, and everything wakes on the way", async () => {
  const rower = new Rower(await Console.switchOn(await buildRom()));
  const { console } = rower;
  let lean = left;
  let frames = 0;
  for (; !rower.isHome && frames < 420 * 60; frames++) {
    const oars = console.u16("probeOars");
    if (oars === FORWARD) lean = right;
    if (oars === BACK) lean = left;
    console.play(1, lean);
  }
  expect(rower.isHome).toBe(true);
  expect(console.u16("probeAwake")).toBe(4);
  expect(frames / 60).toBeGreaterThan(300);
  expect(frames / 60).toBeLessThan(360);
  expect(console.u16("probeLateFrames")).toBeLessThanOrEqual(1);
}, 180_000);
