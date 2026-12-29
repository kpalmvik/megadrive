import { describe, expect, test } from "vitest";
import type { Console } from "./console.ts";
import { playUntil, startWith, withGoalsOf } from "./play.ts";

const [SCREEN_WIDTH, PAINT_TOP, PAINT_BOTTOM] = [320, 64, 130];
const SETTLED = 50;
const THEME_INTRO_FRAMES = 384;

function paintedPixels(game: Console) {
  const pixels = game.pixels();
  const isPaint = (at: number) => pixels[at] > 150 && pixels[at + 1] > 120 && pixels[at + 2] < 30;
  const places: number[] = [];
  for (let i = PAINT_TOP * SCREEN_WIDTH; i < PAINT_BOTTOM * SCREEN_WIDTH; i++) if (isPaint(i * 4)) places.push(i);
  return places;
}

async function launchWithGoal(points: number) {
  const game = await startWith(103, withGoalsOf(points));
  game.play(SETTLED);
  return game;
}

describe("the hangar floor", () => {
  test("shows the level's goal in big letters, until the launch has ripped it apart", async () => {
    const [low, high] = await Promise.all([launchWithGoal(10), launchWithGoal(25)]);
    expect(paintedPixels(low).length).toBeGreaterThan(1500);
    expect(paintedPixels(high)).not.toEqual(paintedPixels(low));
    playUntil(low, () => low.u16("probeMusicTime") > THEME_INTRO_FRAMES + 60, () => low.play(1));
    expect(paintedPixels(low).length).toBeLessThan(200);
  });
});
