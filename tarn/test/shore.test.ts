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

/** The house's windows, not the one far ahead at home. */
const litWindows = (rower: Rower) =>
  shorePixels(rower).filter(([red, green, blue], i) => i % 320 < 290 && red > 200 && green > 120 && blue < 100).length;

test("the shore shows against the glow, so you can see that you are moving", async () => {
  const rower = await newRower();
  const dark = shoreContrast(rower);
  for (let i = 0; i < 4; i++) rower.stroke(right, 3);
  expect(shoreContrast(rower)).toBeGreaterThan(28);
  expect(shoreContrast(rower)).toBeGreaterThan(dark * 2);
});

test("the jetty is attached to land, all the way to the edge of the picture", async () => {
  const { console } = await newRower();
  const { rgba, width } = console.picture();
  const at = (x: number, y: number) => [...rgba.slice((y * width + x) * 4, (y * width + x) * 4 + 3)].join();
  const land = Array.from({ length: 22 }, (_, x) => at(x, 147));
  expect(new Set(land).size).toBe(1);
  expect(land[0]).not.toBe(at(50, 147));
});

test("the house sleeps until you rest beside it, and then its windows light up", async () => {
  const nearby = await buildRom((source) => source.replace("#define START_X 84", "#define START_X 700"));
  const rower = new Rower(await Console.switchOn(nearby));
  rower.stroke(right, 1.5);
  expect(litWindows(rower)).toBe(0);
  for (let i = 0; i < 4; i++) rower.stroke(right, 3);
  expect(rower.console.u16("probeAwake")).toBe(1);
  rower.wait(4);
  expect(litWindows(rower)).toBeGreaterThan(50);
});
