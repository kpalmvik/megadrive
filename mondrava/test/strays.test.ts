import { beforeAll, describe, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { fallingParcels, hatchIsNear, playUntil, startingWithFlight, startWith, steer, towed, towedKinds, whereToCollect, withJourneyOf, withoutPowers, withoutRocks } from "./play.ts";

const THEME_INTRO_FRAMES = 384;

const inSpace = (game: Console) => game.u16("probeMusicTime") > THEME_INTRO_FRAMES;

async function parcelsOnLevel(level: number) {
  const game = await startWith(103, startingWithFlight(level), withoutRocks, withoutPowers);
  let [count, shownBefore] = [0, 0];
  playUntil(game, () => hatchIsNear(game), () => {
    game.play(1);
    const shown = fallingParcels(game).length;
    count += Math.max(0, shown - shownBefore);
    shownBefore = shown;
  });
  return count;
}

test("parcels get much scarcer towards the last level", async () => {
  const [first, middle, last] = [await parcelsOnLevel(1), await parcelsOnLevel(4), await parcelsOnLevel(7)];
  expect(middle).toBeLessThan(first);
  expect(last).toBeLessThan(middle);
  expect(last).toBeLessThan(first * 0.6);
});

describe("the parcels in space", () => {
  let game: Console;
  let start: Uint8Array;
  let hatchComes: Uint8Array;
  const collect = () => game.play(1, steer(game.s16("probePlayerX"), whereToCollect(game)));
  beforeAll(async () => {
    game = await Console.switchOn(await buildRom((source) => withJourneyOf(1)(withoutRocks(source))));
    game.leaveTitleScreen();
    playUntil(game, () => inSpace(game), collect);
    start = game.saveState();
    playUntil(game, () => hatchIsNear(game), collect);
    hatchComes = game.saveState();
  });

  test("are so many that the rope is soon full, of all kinds", () => {
    game.loadState(start);
    let mostAtOnce = 0;
    const seen = new Set<number>();
    playUntil(game, () => hatchIsNear(game), () => {
      collect();
      mostAtOnce = Math.max(mostAtOnce, fallingParcels(game).length);
      for (const kind of towedKinds(game)) seen.add(kind);
    });
    expect(mostAtOnce).toBeGreaterThanOrEqual(3);
    expect(towed(game)).toBeGreaterThanOrEqual(7);
    expect(seen.size).toBe(4);
  });

  test("all end up in the pile once they're delivered", () => {
    game.loadState(hatchComes);
    let delivered = 0;
    playUntil(game, () => game.u16("probeJourneyCount") === 1, () => {
      const before = game.u16("probeDeliveredCount");
      collect();
      delivered += Math.max(0, game.u16("probeDeliveredCount") - before);
    });
    expect(delivered).toBeGreaterThan(16);
    expect(game.u16("probePileCount")).toBe(delivered);
  });
});
