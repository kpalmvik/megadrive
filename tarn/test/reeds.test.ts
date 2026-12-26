import { expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { Rower } from "./rower.ts";

const right = { right: true };
const FIRST_BED = { left: 528, right: 576, bottom: 168 };

test("reeds slow you down, but you can always push through", async () => {
  // Starting next to the first bed saves half a minute.
  const rower = new Rower(await Console.switchOn(await buildRom((source) => source.replace("#define START_X 84", "#define START_X 500"))));
  expect(rower.y).toBeLessThan(FIRST_BED.bottom);
  rower.stroke(right, 7);
  expect(rower.x).toBeGreaterThan(FIRST_BED.left - 10);
  expect(rower.x).toBeLessThan(500 + 50);
  for (let i = 0; i < 6; i++) rower.stroke(right, 3);
  expect(rower.x).toBeGreaterThan(FIRST_BED.right + 15);
});
