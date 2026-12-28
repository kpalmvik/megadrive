import { beforeAll, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { Ear, decibels, loudness } from "./ear.ts";
import { right, Rower } from "./rower.ts";
import { find } from "./sprites.ts";
import { stars } from "./stars.ts";

const CLOSE_TO_HOME = 3620;
const MOORING = 3828;
const PLANE_A = 0xe000;
const PLANE_COLUMNS = 64;
const FONT = 1440;
const LIT_WINDOW = 14;
const LINES = 224;
let game: Awaited<ReturnType<typeof buildRom>>;

beforeAll(async () => {
  game = await buildRom((source) => source.replace("#define START_X 84", `#define START_X ${CLOSE_TO_HOME}`).replace("#define FIRST_HARMONY 0", "#define FIRST_HARMONY 12"));
});

const rowerCloseToHome = async () => new Rower(await Console.switchOn(game));

function comeHome(rower: Rower) {
  for (let i = 0; i < 30 && !rower.isHome; i++) rower.stroke(right, 3);
  expect(rower.isHome).toBe(true);
}

function brightest({ console }: Rower) {
  return console.picture().rgba.reduce((most, part, i) => (i % 4 < 3 ? Math.max(most, part) : most), 0);
}

function words({ console }: Rower) {
  const plane = console.videoMemory("video_ram", PLANE_A, PLANE_COLUMNS * 32 * 2);
  const letters = Array.from({ length: PLANE_COLUMNS * (LINES / 8) }, (_, i) => (plane.readUInt16LE(i * 2) & 0x7ff) - FONT);
  return letters.map((letter) => (letter > 0 && letter < 96 ? String.fromCharCode(letter + 32) : " ")).join("").replace(/\s+/g, " ").trim();
}

test("the boat finds its way to the jetty wherever you come from, and stays there", async () => {
  for (const lean of [{ up: true }, { down: true }]) {
    const rower = await rowerCloseToHome();
    rower.console.play(200, lean);
    comeHome(rower);
    const { x, y } = rower;
    expect(find(rower.console, "CABIN")).toBeDefined();
    rower.stroke(right, 3);
    expect([rower.x, rower.y]).toEqual([x, y]);
    expect(Math.abs(y - 158)).toBeLessThan(3);
  }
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
  const rower = await rowerCloseToHome();
  for (let i = 0; i < 3; i++) rower.stroke(right, 3);
  const { console } = rower;
  let frame = 0;
  const speeds = speedsUntilHome(rower, () => {
    for (let i = 0; i < 60; i++) console.play(1, frame++ % 180 < 90 ? right : { left: true });
  });
  expect(speeds.length).toBeGreaterThan(3);
  expect(Math.min(...speeds)).toBeGreaterThanOrEqual(10);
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

test("then the stars go out, then the lake, and last the window, and the only words come out of the dark", async () => {
  const rower = await rowerCloseToHome();
  comeHome(rower);
  const wentOut: Record<string, number> = {};
  let [spoken, shone, secondsAlone] = ["", 0, 0];
  for (let second = 0; second < 70; second += 0.5) {
    rower.wait(0.5);
    const colours = rower.console.videoMemory("genesis_cram", 0, 128);
    const window = colours.readUInt16LE(LIT_WINDOW * 2);
    const isDarkElsewhere = Array.from({ length: 64 }, (_, i) => i === LIT_WINDOW || colours.readUInt16LE(i * 2) === 0).every(Boolean);
    if (window && isDarkElsewhere) secondsAlone += 0.5;
    expect((window >> 3) & 7, "the window never turns green").toBeLessThanOrEqual(window & 7);
    if (wentOut.stars === undefined && stars(rower).length < 10) wentOut.stars ??= second;
    if (rower.glow === 0) wentOut.lake ??= second;
    if (window === 0) wentOut.window ??= second;
    if (wentOut.window && wentOut.everything === undefined && brightest(rower) === 0) wentOut.everything ??= second;
    if (words(rower)) {
      spoken = words(rower);
      shone = Math.max(shone, brightest(rower));
    } else expect(spoken).toBe("");
  }
  expect(wentOut.stars).toBeLessThan(wentOut.lake);
  expect(wentOut.lake).toBeLessThan(wentOut.window);
  expect(secondsAlone, "the window burns alone in the dark").toBeGreaterThan(2);
  expect(wentOut.everything).toBeLessThan(wentOut.window + 3);
  expect(spoken).toBe("Now turn off the TV and go to bed.");
  expect(shone).toBeGreaterThan(90);
  expect(shone).toBeLessThan(200);
  expect(brightest(rower)).toBe(0);
  expect(decibels(loudness(new Ear(rower.console).listen(1)))).toBeLessThan(-70);
});
