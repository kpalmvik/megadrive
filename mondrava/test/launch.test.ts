import { describe, expect, test } from "vitest";
import type { Console } from "./console.ts";
import { playUntil, startWith, withGoalsOf } from "./play.ts";

const [SCREEN_WIDTH, PAINT_TOP, PAINT_BOTTOM] = [320, 32, 48];
const SETTLED = 50;
const THEME_INTRO_FRAMES = 384;
const THREE_SECONDS_IN = 178;

function paintedPixels(game: Console) {
  const pixels = game.pixels();
  const isPaint = (at: number) => pixels[at] > 200 && pixels[at + 1] > 200 && pixels[at + 2] > 200;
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
  test("shows the level's goal in big letters", async () => {
    const [low, high] = await Promise.all([launchWithGoal(10), launchWithGoal(25)]);
    expect(paintedPixels(low).length).toBeGreaterThan(500);
    expect(paintedPixels(high)).not.toEqual(paintedPixels(low));
  });

  test("holds the goal still and whole for three seconds, and then rips it apart", async () => {
    const game = await launchWithGoal(25);
    const painted = paintedPixels(game);
    playUntil(game, () => game.u16("probeMusicTime") > THREE_SECONDS_IN, () => game.play(1));
    const stillPainted = new Set(paintedPixels(game));
    expect(painted.filter((place) => stillPainted.has(place)).length).toBeGreaterThan(0.95 * painted.length);
    playUntil(game, () => game.u16("probeMusicTime") > THEME_INTRO_FRAMES + 60, () => game.play(1));
    expect(paintedPixels(game).length).toBeLessThan(50);
  });
});
