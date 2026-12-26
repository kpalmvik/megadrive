import { beforeAll, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { Rower } from "./rower.ts";
import { right } from "./sea.ts";

let game: Awaited<ReturnType<typeof buildRom>>;
const newRower = async () => new Rower(await Console.switchOn(game));
const glow = (rower: Rower) => rower.clarity;

beforeAll(async () => {
  game = await buildRom();
});

test("the first stroke lights up the dark water", async () => {
  const rower = await newRower();
  expect(glow(rower)).toBe(0);
  rower.console.play(48, right);
  expect(glow(rower)).toBeGreaterThanOrEqual(4);
});

test("a steady rhythm keeps the water lit between strokes, long after a single one has faded", async () => {
  const pastBothPlaces = await buildRom((source) => source.replace("#define START_X 84", "#define START_X 660"));
  const [single, steady] = [new Rower(await Console.switchOn(pastBothPlaces)), new Rower(await Console.switchOn(pastBothPlaces))];
  single.stroke(right, 5.6);
  for (const rest of [3, 3, 5.6]) steady.stroke(right, rest);
  expect(steady.console.u16("probeAwake")).toBe(0);
  expect(glow(single)).toBe(0);
  expect(glow(steady)).toBeGreaterThanOrEqual(2);
});

test("hurrying doesn't build a rhythm, but it never puts out the light either", async () => {
  const rower = await newRower();
  const levels = Array.from({ length: 6 }, () => {
    rower.stroke(right, 0.5);
    return glow(rower);
  });
  expect(Math.min(...levels.slice(2))).toBeGreaterThan(0);
  rower.wait(3.5);
  const steady = await newRower();
  for (let i = 0; i < 4; i++) steady.stroke(right, 3);
  steady.wait(0.5);
  expect(glow(rower)).toBeLessThan(glow(steady));
});
