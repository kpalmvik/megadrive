import { expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { Rower } from "./rower.ts";

const game = buildRom();
const PIXELS_PER_SECOND_WHEN_GLIDING = 16;

test.each([0.2, 0.5, 1.5])("a stroke every %d seconds is slower than gliding, but keeps you moving", async (rest) => {
  const rower = new Rower(await Console.switchOn(await game));
  const rowFor = (seconds: number) => {
    for (let time = 0; time < seconds; time += rest) rower.stroke({ right: true }, rest);
  };
  rowFor(10); // the first stroke is always a strong one, so let it run out
  const before = rower.x;
  rowFor(9);
  const speed = (rower.x - before) / 9;
  expect(speed).toBeGreaterThan(PIXELS_PER_SECOND_WHEN_GLIDING / 4);
  expect(speed).toBeLessThan(PIXELS_PER_SECOND_WHEN_GLIDING / 2);
});
