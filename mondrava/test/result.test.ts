import { describe, expect, test } from "vitest";
import type { Console } from "./console.ts";
import { BLUE, collect, flyTo, GREEN, hatchIsNear, MIDDLE, playUntil, RED, startWith, THEME_ENDS, whereToGo, withoutRocks, withRopeOf, YELLOW } from "./play.ts";

const FIRST_LEVEL = 0;
const LONG_ENOUGH_TO_READ = 60;
const ONE_BAR = 96;
const beside = (hatchX: number) => (hatchX > 160 ? 20 : 300);

describe("the score between two levels", () => {
  const THREE_YELLOW = [YELLOW, YELLOW, YELLOW, RED, BLUE, GREEN, RED, BLUE];

  test.each([
    { name: "as many hatches as you can get", play: collect, next: FIRST_LEVEL + 1 },
    { name: "nothing delivered", play: (game: Console) => flyTo(game, hatchIsNear(game) || game.u16("probeIsHandover") ? beside(whereToGo(game)) : MIDDLE), next: FIRST_LEVEL },
  ])("comes and goes before the tune starts over, and doesn't slow it down, with $name", async ({ play, next }) => {
    const game = await startWith(103, withoutRocks, withRopeOf(THREE_YELLOW));
    playUntil(game, () => game.u16("probeIsHandover") === 1, () => play(game));
    const startedAt = game.u16("probeMusicTime");
    let frames = 0;
    playUntil(game, () => game.u16("probeResultCount") === 1, () => {
      play(game);
      frames++;
    });
    const shownAt = game.u16("probeMusicTime");
    expect(frames - (shownAt - startedAt)).toBeLessThanOrEqual(2);
    game.play(LONG_ENOUGH_TO_READ);
    expect(game.u16("probeMusicTime")).toBeGreaterThan(shownAt + LONG_ENOUGH_TO_READ - 5);
    expect(game.u16("probeMusicTime")).toBeLessThan(THEME_ENDS);
    const frameBefore = game.u32("probeFrame");
    game.play(2 * ONE_BAR);
    expect(game.u32("probeFrame")).toBeGreaterThan(frameBefore);
    expect(game.u16("probeFlightNumber")).toBe(next);
  });
});
