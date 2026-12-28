import { beforeAll, describe, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { chaseParcel, lost, playUntil, steer, towed, towedKinds, withFewParcels, withoutHatches, withoutPowers, withoutRocks } from "./play.ts";

const ROPE_LINK_LENGTH = 11;
const SHIP_START_Y = 200;
const FIELD_STARTS = 600;

describe("the rope", () => {
  let game: Console;
  beforeAll(async () => {
    game = await Console.switchOn(await buildRom((source) => withoutRocks(withoutHatches(withoutPowers(withFewParcels(source))))));
    game.leaveTitleScreen();
  });

  test("gets its first parcel without any steering", () => {
    game.play(300);
    expect(towed(game)).toBeGreaterThan(0);
  });

  test("grows by one for each parcel, and the ship makes room for it", () => {
    playUntil(game, () => towed(game) === 6);
    game.play(ROPE_LINK_LENGTH * 6);
    expect(game.s16("probePlayerY")).toBe(SHIP_START_Y - ROPE_LINK_LENGTH * towed(game));
  });

  test("catches a near miss with its end when you swing at it", () => {
    const missBy = 16;
    const hasJustMissed = () => {
      const belowShip = game.s16("probeParcelY") - game.s16("probePlayerY");
      const besideShip = Math.abs(game.s16("probeParcelX") - game.s16("probePlayerX"));
      return belowShip > 8 && belowShip < 12 && Math.abs(besideShip - missBy) < 2;
    };
    const staysMissedWithoutSteering = () => {
      const now = game.saveState();
      const before = game.u16("probeEndCatchCount");
      game.play(45);
      const isMissed = game.u16("probeEndCatchCount") === before;
      game.loadState(now);
      return isMissed;
    };
    const isInField = () => game.u32("probeFrame") > FIELD_STARTS;
    const isCaughtBySwinging = () => {
      const missed = game.saveState();
      const before = game.u16("probeEndCatchCount");
      const side = game.s16("probeParcelX") > game.s16("probePlayerX") ? "right" : "left";
      const canCatch = [8, 16, 24, 32].some((frames) => {
        game.loadState(missed);
        game.play(frames, { [side]: true });
        game.play(45 - frames);
        return game.u16("probeEndCatchCount") > before;
      });
      game.loadState(missed);
      return canCatch;
    };
    playUntil(game, () => isInField() && hasJustMissed() && staysMissedWithoutSteering() && isCaughtBySwinging(), () => {
      const parcelX = game.s16("probeParcelX");
      game.play(1, steer(game.s16("probePlayerX"), parcelX > 160 ? parcelX - missBy : parcelX + missBy));
    });
  });

  test("holds eight, and a ninth parcel pushes out the oldest one, so the rest move up", () => {
    playUntil(game, () => towed(game) === 8);
    for (let ninth = 0; ninth < 3; ninth++) {
      const lostBefore = lost(game);
      let before: number[] = [];
      playUntil(game, () => lost(game) > lostBefore, () => {
        before = towedKinds(game);
        chaseParcel(game);
      });
      expect(lost(game)).toBe(lostBefore + 1);
      expect(towed(game)).toBe(8);
      expect(towedKinds(game).slice(0, 7)).toEqual(before.slice(1));
    }
  });
});
