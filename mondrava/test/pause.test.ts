import { beforeEach, describe, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { collect, startWith } from "./play.ts";

const [SCREEN_WIDTH, SIGN_TOP, SIGN_BOTTOM] = [320, 104, 120];
const LONG_BREAK = 150;

const pressStart = (game: Console) => {
  game.play(4, { start: true });
  game.play(4);
};
const flight = (game: Console) => ({ frame: game.u32("probeFrame"), x: game.s16("probePlayerX"), musicTime: game.u16("probeMusicTime") });

function whitePixelsInSign(game: Console) {
  const pixels = game.pixels();
  let count = 0;
  for (let i = SIGN_TOP * SCREEN_WIDTH; i < SIGN_BOTTOM * SCREEN_WIDTH; i++) if (Math.min(pixels[i * 4], pixels[i * 4 + 1], pixels[i * 4 + 2]) > 220) count++;
  return count;
}

describe("Start", () => {
  let game: Console;
  beforeEach(async () => {
    game = await startWith(103);
    for (let frame = 0; frame < 500; frame++) collect(game);
  });

  test("freezes the flight, and carries on from the same beat when it's pressed again", () => {
    pressStart(game);
    const paused = flight(game);
    game.play(LONG_BREAK, { left: true });
    expect(flight(game)).toEqual(paused);
    pressStart(game);
    game.play(60);
    const resumed = flight(game);
    const framesFlown = resumed.frame - paused.frame;
    expect(framesFlown).toBeGreaterThan(50);
    expect(Math.abs(resumed.musicTime - paused.musicTime - framesFlown)).toBeLessThanOrEqual(2);
  });

  test("shows a sign while the game is paused", () => {
    const before = whitePixelsInSign(game);
    pressStart(game);
    expect(whitePixelsInSign(game)).toBeGreaterThan(before + 500);
    pressStart(game);
    expect(whitePixelsInSign(game)).toBeLessThan(before + 100);
  });

  test("can pause many times", () => {
    for (let i = 0; i < 5; i++) {
      pressStart(game);
      const paused = flight(game);
      game.play(20);
      expect(flight(game)).toEqual(paused);
      pressStart(game);
      game.play(20);
      expect(flight(game).frame).toBeGreaterThan(paused.frame + 15);
    }
  });
});

test("holding Start on the title screen doesn't pause the game", async () => {
  const rom = await buildRom();
  const framesFlownAfterHolding = async (framesHeld: number) => {
    const game = await Console.switchOn(rom);
    game.play(100);
    game.play(framesHeld, { start: true });
    game.play(150 - framesHeld);
    return game.u32("probeFrame");
  };
  const [tapped, held] = await Promise.all([2, 90].map(framesFlownAfterHolding));
  expect(tapped).toBeGreaterThan(100);
  expect(held).toBe(tapped);
});
