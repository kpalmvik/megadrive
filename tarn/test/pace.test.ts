import { expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { Rower } from "./rower.ts";

const travelledInHalfAMinute = async (rest: number) => {
  const rower = new Rower(await Console.switchOn(await game));
  const start = rower.x;
  for (let time = 0; time < 30; time += rest) rower.stroke({ right: true }, rest);
  return rower.x - start;
};
const game = buildRom((source) => source.replace(/#define REEDS_SLOW \w+/, "#define REEDS_SLOW FALSE"));

test("waiting for the glide to end takes you furthest", async () => {
  const hurried = await travelledInHalfAMinute(3);
  const soon = await travelledInHalfAMinute(6);
  const glided = await travelledInHalfAMinute(10);
  const late = await travelledInHalfAMinute(15);
  expect(hurried).toBeLessThan(soon);
  expect(soon).toBeLessThan(glided);
  expect(late).toBeLessThan(glided);
});
