import { beforeAll, describe, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { Pilot } from "./pilot.ts";
import { playUntil, powerUpIsFalling, steer, towed, whereToCollect, whereToPowerUp, withoutHatches, withoutRocks, withLatePowerUps, withOnlyPowerUp } from "./play.ts";

const [LEFT, MIDDLE, RIGHT] = [4, 160, 308];
const POWER_UP_INTERVAL = 900;
const chainLasts = (game: Console) => game.u16("probeChainStrength") > 0;
const hasShield = (game: Console) => game.u16("probeHasShield") === 1;
const flyTo = (game: Console, x: number) => game.play(1, steer(game.s16("probePlayerX"), x));

describe("a power-up", () => {
  let game: Console;
  let start: Uint8Array;
  beforeAll(async () => {
    game = await Console.switchOn(await buildRom((source) => withoutHatches(withoutRocks(source))));
    game.leaveTitleScreen();
    playUntil(game, () => towed(game) === 8, () => flyTo(game, whereToCollect(game)));
    playUntil(game, () => !powerUpIsFalling(game), () => game.play(1));
    start = game.saveState();
  });

  test.each([LEFT, MIDDLE, RIGHT])("is a detour from x = %i, but one that a ship with a full rope has time for", (x) => {
    game.loadState(start);
    playUntil(game, () => powerUpIsFalling(game), () => flyTo(game, x));
    expect(Math.abs(whereToPowerUp(game) - game.s16("probePlayerX"))).toBeGreaterThan(80);
    expect(hasShield(game) || chainLasts(game)).toBe(false);
    playUntil(game, () => !powerUpIsFalling(game), () => flyTo(game, whereToPowerUp(game)));
    expect(hasShield(game) || chainLasts(game)).toBe(true);
  });

  test("doesn't fall if you already have it", () => {
    game.loadState(start);
    const fetch = () => flyTo(game, powerUpIsFalling(game) ? whereToPowerUp(game) : MIDDLE);
    playUntil(game, () => hasShield(game) && chainLasts(game), fetch);
    for (let frame = 0; frame < POWER_UP_INTERVAL + 100; frame++) {
      fetch();
      expect(powerUpIsFalling(game)).toBe(false);
    }
  });

  test("does nothing if you let it pass", () => {
    game.loadState(start);
    playUntil(game, () => powerUpIsFalling(game), () => flyTo(game, LEFT));
    playUntil(game, () => !powerUpIsFalling(game), () => flyTo(game, LEFT));
    expect(hasShield(game) || chainLasts(game)).toBe(false);
  });
});

async function fetchPowerUp(kind: "SHIELD" | "CHAIN", wait: number, hasIt: (game: Console) => boolean) {
  const game = await Console.switchOn(await buildRom((source) => withoutHatches(withLatePowerUps(withOnlyPowerUp(kind)(source)))));
  game.leaveTitleScreen(wait);
  game.play(30);
  const pilot = new Pilot(game, { protectsRope: true });
  playUntil(game, () => hasIt(game), () => pilot.fly(powerUpIsFalling(game) ? whereToPowerUp(game) : whereToCollect(game)));
  return game;
}

describe("the shield", () => {
  test.each([101, 107])("takes one rock for the ship, and the next one gets through, after %i frames on the title screen", async (wait) => {
    const game = await fetchPowerUp("SHIELD", wait, hasShield);
    const x = game.s16("probePlayerX");
    let before = { towed: 0, hits: 0 };
    playUntil(game, () => !hasShield(game), () => {
      before = { towed: towed(game), hits: game.u16("probeHitCount") };
      flyTo(game, x);
    });
    expect(game.u16("probeBounceCount")).toBe(1);
    expect(game.u16("probeHitCount")).toBe(before.hits);
    expect(towed(game)).toBeGreaterThanOrEqual(before.towed);

    let hits = game.u16("probeHitCount");
    const isShipHit = () => game.u16("probeHitCount") > hits && towed(game) === 0;
    playUntil(game, isShipHit, () => {
      hits = game.u16("probeHitCount");
      flyTo(game, x);
    });
    expect(game.u16("probeBounceCount")).toBe(1);
  });
});

describe("the chain", () => {
  test.each([101, 107])("holds for three rocks that would have cut the rope, but doesn't protect the ship, after %i frames on the title screen", async (wait) => {
    const game = await fetchPowerUp("CHAIN", wait, chainLasts);
    const strengths = [game.u16("probeChainStrength")];
    playUntil(game, () => !chainLasts(game), () => {
      const [hits, bounces] = [game.u16("probeHitCount"), game.u16("probeBounceCount")];
      flyTo(game, game.u32("probeFrame") % 200 < 100 ? LEFT + 40 : RIGHT - 40);
      if (game.u16("probeBounceCount") > bounces) strengths.push(game.u16("probeChainStrength"));
      if (game.u16("probeHitCount") > hits) expect(towed(game)).toBe(0);
    });
    expect(strengths).toEqual([3, 2, 1, 0]);

    let kept = 0;
    let hits = game.u16("probeHitCount");
    playUntil(game, () => game.u16("probeHitCount") > hits, () => {
      kept = towed(game);
      flyTo(game, game.u32("probeFrame") % 200 < 100 ? LEFT + 40 : RIGHT - 40);
    });
    expect(towed(game)).toBeLessThan(kept);
  });
});
