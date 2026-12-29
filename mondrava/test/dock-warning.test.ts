import { beforeAll, describe, expect, test } from "vitest";
import type { Console } from "./console.ts";
import { LEFTMOST_X, RIGHTMOST_X } from "./pilot.ts";
import { collect, FULL, flyTo, hatchIsNear, playUntil, startWith, towed, whereToGo, withoutPowers, withoutRocks } from "./play.ts";

const FRAMES_TO_REACT = 40;
const SHORTLY_BEFORE_THE_FIRST_DOCK = 1000;
const [SCREEN_WIDTH, HATCH_WIDTH, SIGN_TOP, SIGN_BOTTOM] = [320, 24, 24, 48];

describe.each([LEFTMOST_X, RIGHTMOST_X])("a dock, when the ship is at x = %i with a full rope", (edge) => {
  let game: Console;
  let isAnnounced: Uint8Array;
  beforeAll(async () => {
    game = await startWith(103, withoutRocks, withoutPowers);
    playUntil(game, () => game.u16("probeMusicTime") > SHORTLY_BEFORE_THE_FIRST_DOCK && towed(game) === FULL, () => collect(game));
    playUntil(game, () => hatchIsNear(game), () => flyTo(game, edge));
    expect(game.s16("probePlayerX")).toBe(edge);
    isAnnounced = game.saveState();
  });

  function yellowPixelsWhereItComes() {
    const pixels = game.pixels();
    const isYellow = (x: number, y: number) => {
      const [red, green, blue] = pixels.subarray((y * SCREEN_WIDTH + x) * 4);
      return red > 200 && green > 180 && blue < 60;
    };
    const hatchX = game.s16("probeHatchX");
    let count = 0;
    for (let y = SIGN_TOP; y < SIGN_BOTTOM; y++) for (let x = hatchX; x < hatchX + HATCH_WIDTH; x++) if (isYellow(x, y)) count++;
    return count;
  }

  test("blinks where it's coming before you can see it, and then stops", () => {
    game.loadState(isAnnounced);
    const seen: number[] = [];
    playUntil(game, () => game.s16("probeHatchY") > -32, () => {
      game.play(1);
      seen.push(yellowPixelsWhereItComes());
    });
    expect(seen.length).toBeGreaterThan(FRAMES_TO_REACT);
    expect(seen.filter((count) => count > 30).length).toBeGreaterThan(seen.length / 4);
    expect(seen.filter((count) => count === 0).length).toBeGreaterThan(seen.length / 4);
    game.play(10);
    expect(yellowPixelsWhereItComes()).toBe(0);
  });

  test("gets the whole rope, even if you need a moment to react", () => {
    game.loadState(isAnnounced);
    game.play(FRAMES_TO_REACT);
    let delivered = 0;
    playUntil(game, () => !hatchIsNear(game), () => {
      flyTo(game, whereToGo(game));
      delivered = Math.max(delivered, game.u16("probeDeliveredCount"));
    });
    expect(delivered).toBeGreaterThanOrEqual(FULL);
  });
});
