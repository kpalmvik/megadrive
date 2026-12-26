import { expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { Rower } from "./rower.ts";

/** How far apart the outermost glowing drops around the boat are. */
function widthOfTheRipples({ console }: Rower) {
  const { rgba, width } = console.picture();
  let [first, last] = [width, 0];
  for (let y = 110; y < 190; y++)
    for (let x = 0; x < width; x++) {
      const [r, g, b] = rgba.slice((y * width + x) * 4);
      const isGlowing = b > 180 && g > 160 && r < g - 60 && Math.abs(g - b) < 40;
      if (isGlowing) [first, last] = [Math.min(first, x), Math.max(last, x)];
    }
  return last - first;
}

test("rings spread over the water from where the oar went in", async () => {
  const rower = new Rower(await Console.switchOn(await buildRom()));
  rower.reachForTheFirstStroke();
  const widths = [0.5, 0.7, 0.7].map((seconds) => {
    rower.console.play(seconds * 60, { right: true });
    return widthOfTheRipples(rower);
  });
  expect(widths[1]).toBeGreaterThan(widths[0] + 10);
  expect(widths[2]).toBeGreaterThan(widths[1] + 10);
  expect(widths[2]).toBeGreaterThan(55);
});
