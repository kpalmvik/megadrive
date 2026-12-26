import { beforeAll, describe, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { lost, playUntil, steer, towed } from "./play.ts";

const ROPE_LINK_LENGTH = 11;
const SHIP_START_Y = 200;
const FIELD_STARTS = 600;

describe("the rope", () => {
  let game: Console;
  beforeAll(async () => {
    const withoutRocks = (source: string) => source.replace("else moveRocks(&flight.rocks, flight.falling);", "");
    game = await Console.switchOn(await buildRom(withoutRocks));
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
    playUntil(game, () => game.u32("probeFrame") > FIELD_STARTS && hasJustMissed(), () => {
      const parcelX = game.s16("probeParcelX");
      game.play(1, steer(game.s16("probePlayerX"), parcelX > 160 ? parcelX - missBy : parcelX + missBy));
    });
    const missed = game.saveState();
    const before = game.u16("probeEndCatchCount");

    game.play(45);
    expect(game.u16("probeEndCatchCount")).toBe(before);

    game.loadState(missed);
    const side = game.s16("probeParcelX") > game.s16("probePlayerX") ? "right" : "left";
    game.play(24, { [side]: true });
    game.play(21);
    expect(game.u16("probeEndCatchCount")).toBe(before + 1);
  });

  test("holds eight, and a ninth parcel knocks off the last one", () => {
    playUntil(game, () => towed(game) === 8);
    const before = lost(game);
    playUntil(game, () => lost(game) > before);
    expect(lost(game)).toBe(before + 1);
    expect(towed(game)).toBe(8);
  });
});
