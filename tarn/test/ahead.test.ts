import { expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { right, Rower } from "./rower.ts";
import { find } from "./sprites.ts";

const HORIZON = 56;
const WINDOW_IN_THE_CABIN = { x: 15, y: 29 };
const rowerAt = async (x: number) =>
  new Rower(await Console.switchOn(await buildRom((source) => source.replace("#define START_X 84", `#define START_X ${x}`))));
const lightAhead = ({ console }: Rower) => find(console, "FAR_WINDOW_0") ?? find(console, "FAR_WINDOW_1") ?? find(console, "FAR_WINDOW_2");

test("far ahead by the horizon is a tiny lit window, which stays where it is", async () => {
  const rower = await rowerAt(84);
  const first = lightAhead(rower);
  expect(find(rower.console, "FAR_WINDOW_0")).toBeDefined();
  expect(first?.x).toBeGreaterThan(280);
  expect(first?.y).toBeLessThan(HORIZON + 8);
  for (let i = 0; i < 5; i++) {
    rower.stroke(right, 3);
    expect(lightAhead(rower)).toEqual(first);
  }
});

test("it only comes closer near the end, and becomes the window of the cabin without a jump", async () => {
  const rower = await rowerAt(3300);
  let last = lightAhead(rower);
  const heights: number[] = [];
  for (let i = 0; i < 60 && !find(rower.console, "CABIN"); i++) {
    const light = lightAhead(rower);
    if (light && last) {
      expect(Math.abs(light.y - last.y)).toBeLessThanOrEqual(6);
      heights.push(light.y);
      last = light;
    }
    rower.stroke(right, 1);
  }
  expect(heights.at(-1)).toBeGreaterThan(heights[0] + 10);
  while (lightAhead(rower) && !rower.isHome) {
    last = lightAhead(rower);
    rower.wait(0.1);
    rower.stroke(right, 0.5);
  }
  const cabin = find(rower.console, "CABIN");
  expect(lightAhead(rower)).toBeUndefined();
  expect(Math.abs((cabin?.y ?? 0) + WINDOW_IN_THE_CABIN.y - (last?.y ?? 0))).toBeLessThan(8);
  expect(Math.abs((cabin?.x ?? 0) + WINDOW_IN_THE_CABIN.x - (last?.x ?? 0))).toBeLessThan(16);
});
