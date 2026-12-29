import { beforeAll, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { Ear, decibels, loudness } from "./ear.ts";
import { MOORING } from "./lake.ts";
import { right, Rower } from "./rower.ts";
import { find } from "./sprites.ts";
import { stars } from "./stars.ts";

const CLOSE_TO_HOME = MOORING - 250;
const PLANE_A = 0xe000;
const PLANE_COLUMNS = 64;
const FONT = 1440;
const [WALL, TRIM, LIT_WINDOW] = [13, 15, 14];
const MOON = 30;
const HOME_NOTE = 62;
const LINES = 224;
let game: Awaited<ReturnType<typeof buildRom>>;

beforeAll(async () => {
  game = await buildRom((source) => source.replace("#define START_X 42", `#define START_X ${CLOSE_TO_HOME}`).replace("#define FIRST_HARMONY 0", "#define FIRST_HARMONY 12"));
});

const rowerCloseToHome = async () => new Rower(await Console.switchOn(game));

function comeHome(rower: Rower) {
  for (let i = 0; i < 30 && !rower.isHome; i++) rower.stroke(right, 3);
  expect(rower.isHome).toBe(true);
}

function brightest({ console }: Rower) {
  const { rgba } = console.picture();
  let most = 0;
  for (let i = 0; i < rgba.length; i += 4) most = Math.max(most, rgba[i], rgba[i + 1], rgba[i + 2]);
  return most;
}

function words({ console }: Rower) {
  const plane = console.videoMemory("video_ram", PLANE_A, PLANE_COLUMNS * 32 * 2);
  const letters = Array.from({ length: PLANE_COLUMNS * (LINES / 8) }, (_, i) => (plane.readUInt16LE(i * 2) & 0x7ff) - FONT);
  return letters.map((letter) => (letter > 0 && letter < 96 ? String.fromCharCode(letter + 32) : " ")).join("").replace(/\s+/g, " ").trim();
}

test("the boat stays by the jetty when you have come home, even if you go on rowing", async () => {
  const rower = await rowerCloseToHome();
  comeHome(rower);
  const { x } = rower;
  expect(find(rower.console, "CABIN")).toBeDefined();
  rower.stroke(right, 3);
  expect(rower.x).toBe(x);
});

test("if you stop on the way, the boat waits for you", async () => {
  const rower = await rowerCloseToHome();
  rower.stroke(right, 12);
  const { x } = rower;
  rower.wait(20);
  expect(rower.x).toBe(x);
  expect(rower.isHome).toBe(false);
});

/** How far the boat gets each second until it touches the jetty. The last one is cut short, so it's left out. */
function speedsUntilHome(rower: Rower, passASecond: () => void) {
  const speeds: number[] = [];
  while (!rower.isHome && speeds.length < 40) {
    const { x } = rower;
    passASecond();
    speeds.push(rower.x - x);
  }
  expect(rower.isHome).toBe(true);
  return speeds.slice(0, -1);
}

test("you row until the boat touches the jetty, and it never slows down on the way in", async () => {
  const furtherOut = await buildRom((source) => source.replace("#define START_X 42", `#define START_X ${MOORING - 600}`).replace("#define FIRST_HARMONY 0", "#define FIRST_HARMONY 12"));
  const rower = new Rower(await Console.switchOn(furtherOut));
  rower.keepRowing(60 * 10);
  const speeds = speedsUntilHome(rower, () => rower.keepRowing(60));
  const aStroke = 10;
  const strokes = speeds.slice(aStroke - 1).map((_, i) => speeds.slice(i, i + aStroke).reduce((sum, speed) => sum + speed, 0) / aStroke);
  expect(strokes.length).toBeGreaterThan(10);
  expect(Math.min(...strokes)).toBeGreaterThan(strokes[0] * 0.85);
});

test("if you let go within the last stroke, the boat drifts in at a steady pace", async () => {
  const rower = await rowerCloseToHome();
  while (rower.x < MOORING - 45) rower.stroke(right, 1.5);
  const speeds = speedsUntilHome(rower, () => rower.wait(1));
  expect(Math.min(...speeds)).toBeGreaterThanOrEqual(7);
  expect(speeds.length).toBeLessThan(7);
});

test("when the boat has touched, the oars come to rest in the middle", async () => {
  const rower = await rowerCloseToHome();
  comeHome(rower);
  rower.wait(3);
  expect(rower.console.u16("probeOars")).toBe(128);
});

const coloursOf = ({ console }: Rower) => {
  const memory = console.videoMemory("genesis_cram", 0, 128);
  return Array.from({ length: 64 }, (_, i) => memory.readUInt16LE(i * 2));
};
const colourOf = (rower: Rower, number: number) => coloursOf(rower)[number];

function brightness({ console }: Rower) {
  const { rgba } = console.picture();
  return rgba.reduce((sum, part, i) => (i % 4 < 3 ? sum + part : sum), 0) / (rgba.length * 0.75);
}

test("the dark falls while you row the last strokes, but the cabin stays lit", async () => {
  const rower = await rowerCloseToHome();
  rower.wait(14);
  rower.stroke(right, 3);
  const cabin = () => [WALL, TRIM, LIT_WINDOW].map((number) => colourOf(rower, number));
  const [before, cabinBefore] = [brightness(rower), cabin()];
  expect(stars(rower).length).toBeGreaterThan(20);
  const levels = [before];
  let pinkest = 0;
  for (let frame = 0; !rower.isHome && frame < 3000; frame += 6) {
    rower.console.play(6, frame % 180 < 90 ? right : { left: true });
    levels.push(brightness(rower));
    const moon = colourOf(rower, MOON);
    pinkest = Math.max(pinkest, (moon & 7) - ((moon >> 3) & 7));
  }
  expect(rower.isHome).toBe(true);
  expect(levels.at(-1)).toBeLessThan(before * 0.6);
  expect(levels.at(-1)).toBeGreaterThan(before * 0.15);
  expect(stars(rower).length).toBeLessThan(5);
  expect(cabin()).toEqual(cabinBefore);
  expect(pinkest).toBeLessThanOrEqual(1);
  for (let i = 0; i < 80; i++) {
    rower.console.play(6);
    levels.push(brightness(rower));
  }
  expect(Math.max(...levels.slice(1).map((level, i) => Math.abs(level - levels[i])))).toBeLessThan(4);
});

const [SECOND_HALF, ALMOST_HOME, LAST_BAR] = [4, 6, 7];

test.each([2200, 2280, 2360, 2440])("the tune never stops in the middle of a sentence, from %i pixels away", async (away) => {
  const furtherOut = await buildRom((source) => source.replace("#define START_X 42", `#define START_X ${MOORING - away}`).replace("#define FIRST_HARMONY 0", "#define FIRST_HARMONY 12"));
  const rower = new Rower(await Console.switchOn(furtherOut));
  const bar = () => rower.console.u16("probeBar");
  const [whileRowing, afterwards] = [[] as number[], [] as number[]];
  const hear = (bars: number[]) => bars.at(-1) !== bar() && bars.push(bar());
  for (let i = 0; i < 100 && !rower.isHome; i++) {
    rower.follow();
    if (!rower.isHome) hear(whileRowing);
  }
  rower.wait(0.1);
  hear(afterwards);
  for (let i = 0; i < 90; i++) {
    rower.wait(0.1);
    hear(afterwards);
  }
  expect(whileRowing, "you have heard it begin").toContain(0);
  expect(afterwards.at(-1)).toBe(LAST_BAR);
  expect(afterwards.length === 1 || afterwards.at(-2) === ALMOST_HOME).toBe(true);
  const last = whileRowing.slice(-3);
  expect(last.every((which) => which >= SECOND_HALF), `it was on its way home: ${whileRowing}, then ${afterwards}`).toBe(true);
});

test("someone who touches just as a sentence begins still hears it end", async () => {
  const beginning = await buildRom((source) =>
    source.replace("#define START_X 42", `#define START_X ${MOORING - 70}`).replace("#define FIRST_HARMONY 0", "#define FIRST_HARMONY 12").replace("if (strokesLeft >= BARS) return song;", "return song;"),
  );
  const rower = new Rower(await Console.switchOn(beginning));
  const ear = new Ear(rower.console);
  while (!rower.isHome) rower.stroke(right, 1);
  expect(rower.console.u16("probeBar")).toBeLessThan(2);
  const notes = rower.console.u16("probeNotes");
  rower.wait(8);
  expect(rower.console.u16("probeNotes") - notes).toBeGreaterThanOrEqual(5);
  expect(rower.console.u16("probeBar")).toBe(LAST_BAR);
  expect(Math.round(ear.loudestNote(ear.listen(1), 60, 78).note)).toBe(HOME_NOTE);
  rower.wait(8);
  expect(decibels(loudness(ear.listen(1)))).toBeLessThan(-70);
});

test("someone who never found the song still hears the music come home", async () => {
  const hurried = await buildRom((source) => source.replace("#define START_X 42", `#define START_X ${MOORING - 40}`));
  const rower = new Rower(await Console.switchOn(hurried));
  while (!rower.isHome) rower.stroke(right, 1);
  const heard: number[] = [];
  for (let i = 0; i < 80; i++) {
    rower.wait(0.1);
    const bar = rower.console.u16("probeBar");
    if (heard.at(-1) !== bar) heard.push(bar);
  }
  expect(heard.slice(-2)).toEqual([ALMOST_HOME, LAST_BAR]);
});

test("then everything goes out, the window last, and the only words come before you have begun to wait", async () => {
  const rower = await rowerCloseToHome();
  comeHome(rower);
  const at: Record<string, number> = {};
  let shone = 0;
  for (let second = 0; second < 40; second += 0.25) {
    rower.wait(0.25);
    const colours = coloursOf(rower);
    const window = colours[LIT_WINDOW];
    expect((window >> 3) & 7, "the window never turns green").toBeLessThanOrEqual(window & 7);
    const isDarkElsewhere = colours.every((colour, i) => i === LIT_WINDOW || colour === 0);
    if (window && isDarkElsewhere) at.alone ??= second;
    if (window === 0) at.dark ??= second;
    if (at.dark === undefined) continue;
    const [said, light] = [words(rower), brightest(rower)];
    if (!said) expect(light).toBe(0);
    else {
      at.words ??= second;
      expect(said).toBe("Now turn off the TV and go to bed.");
      shone = Math.max(shone, light);
      if (shone > 90 && light === 0) at.over ??= second;
    }
  }
  expect(at.dark).toBeGreaterThan(at.alone + 0.5);
  expect(at.words).toBeGreaterThan(at.dark);
  expect(at.words).toBeGreaterThan(5);
  expect(at.words).toBeLessThan(13);
  expect(shone).toBeGreaterThan(90);
  expect(shone).toBeLessThan(200);
  expect(at.over - at.words, "time to read them").toBeGreaterThan(8);
  expect(at.over).toBeLessThan(28);
  expect(brightest(rower)).toBe(0);
});
