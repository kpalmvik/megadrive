import { expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { MOORING } from "./lake.ts";
import { right, Rower } from "./rower.ts";

const HOUSE_WINDOW = 28;
const CABIN_WINDOW = 14;
const LANTERN = [42, 43];
const LANTERN_IN_THE_WATER = [58, 59];
const WORDS = 47;
const LIT_WINDOW = "751";

const asItIs = (source: string) => source;
const withEveryShade = (source: string) => 
  source.replace("mixSomeColours(5);", "for (u16 i = 0; i < COLOURS; i++) if (shines(i)) colours[i] = mixColour(i); mixSomeColours(5);");
const rowerAt = async (x: number, change = asItIs) =>
  new Rower(await Console.switchOn(await buildRom((source) => change(source).replace("#define START_X 42", `#define START_X ${x}`).replace("#define FIRST_HARMONY 0", "#define FIRST_HARMONY 12"))));

function partsOf({ console }: Rower, number: number) {
  const colour = console.videoMemory("genesis_cram", 0, 128).readUInt16LE(number * 2);
  return [colour & 7, (colour >> 3) & 7, (colour >> 6) & 7];
}

/** Less than half as much green as red is orange, and no green is red. More green than red is lime. */
const isYellowOrDark = ([red, green]: number[]) => green <= red && green * 2 >= red;

test("the house's windows are yellow from the first glimmer, and light up slowly", async () => {
  const rower = await rowerAt(740);
  const shades: string[] = [];
  let frames = 0;
  while (shades.at(-1) !== LIT_WINDOW && frames < 900) {
    rower.console.play(1, frames % 180 < 90 ? right : { left: true });
    const parts = partsOf(rower, HOUSE_WINDOW);
    if (parts[0]) {
      frames++;
      expect(isYellowOrDark(parts), parts.join("")).toBe(true);
    }
    if (shades.at(-1) !== parts.join("")) shades.push(parts.join(""));
  }
  expect(shades.at(-1)).toBe(LIT_WINDOW);
  expect(shades.length).toBeGreaterThan(5);
  expect(frames / 60).toBeGreaterThan(2);
  expect(frames / 60).toBeLessThan(6);
});

test.each([
  ["as the console shows it", asItIs],
  ["even in the shades that it usually skips", withEveryShade],
])("the lantern and the cabin's window are yellow until they are out, %s", async (_, change) => {
  const rower = await rowerAt(MOORING - 250, change);
  const lights = [CABIN_WINDOW, ...LANTERN, ...LANTERN_IN_THE_WATER];
  const tinted = new Set<string>();
  for (let frame = 0; frame < 60 * 40; frame++) {
    rower.console.play(1, frame % 180 < 90 ? right : { left: true });
    for (const light of lights) if (!isYellowOrDark(partsOf(rower, light))) tinted.add(`${light}: ${partsOf(rower, light).join("")}`);
  }
  expect([...tinted]).toEqual([]);
  expect(lights.map((light) => partsOf(rower, light).join(""))).toEqual(lights.map(() => "000"));
});

test("the last words come and go without changing colour", async () => {
  const rower = await rowerAt(MOORING - 90);
  const shades = new Set<string>();
  for (let frame = 0; frame < 60 * 40; frame += 2) {
    rower.console.play(2, frame % 180 < 90 ? right : { left: true });
    const shade = partsOf(rower, WORDS).join("");
    if (shades.size || (rower.isHome && shade === "000")) shades.add(shade); // until it's dark, the colour belongs to the swans
  }
  const greys = [...shades].map((shade) => [...shade].map(Number));
  expect(greys.length).toBeGreaterThan(3);
  for (const [red, green, blue] of greys) {
    expect(red).toBe(green);
    expect(blue - red).toBeLessThanOrEqual(1);
  }
});
