import { beforeAll, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { Rower } from "./rower.ts";

const right = { right: true };
const WATERLINE = 56;
const SHORE_LINES = 48;
let game: Awaited<ReturnType<typeof buildRom>>;
const newRower = async () => new Rower(await Console.switchOn(game));

beforeAll(async () => {
  game = await buildRom();
});

function shorePixels({ console }: Rower) {
  const { rgba, width } = console.picture();
  return Array.from({ length: width * SHORE_LINES }, (_, i) => {
    const at = (WATERLINE * width + i) * 4;
    return [rgba[at], rgba[at + 1], rgba[at + 2]];
  });
}

/** How different the light and dark parts of the shore are, 0-255. */
function shoreContrast(rower: Rower) {
  const light = shorePixels(rower).map(([red, green, blue]) => (red + green + blue) / 3).sort((a, b) => a - b);
  return light[Math.floor(light.length * 0.9)] - light[Math.floor(light.length * 0.1)];
}

const litWindows = (rower: Rower) => shorePixels(rower).filter(([red, green, blue]) => red > 200 && green > 120 && blue < 100).length;

test("the shore stays visible in broken water, so you can see that you are moving", async () => {
  const rower = await newRower();
  rower.stroke(right, 1.5);
  expect(rower.clarity).toBe(0);
  expect(shoreContrast(rower)).toBeGreaterThan(45);
});

test("the light in the windows is only there in still water", async () => {
  const rower = await newRower();
  expect(litWindows(rower)).toBeGreaterThan(50);
  rower.stroke(right, 1.5);
  expect(litWindows(rower)).toBe(0);
});

test("you can't row out of the lake behind the jetty", async () => {
  const rower = await newRower();
  for (let i = 0; i < 3; i++) rower.stroke({ left: true }, 5);
  expect(rower.x).toBeGreaterThanOrEqual(24);
  expect(rower.x).toBeLessThan(84);
});
