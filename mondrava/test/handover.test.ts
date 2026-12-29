import { beforeAll, describe, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { Pilot } from "./pilot.ts";
import { playUntil, startingWithFlight, steer, towedKinds, whereToCollect, whereToGo, withoutRocks, withShortField } from "./play.ts";

const SHIP_WIDTH = 8;
const NO_PARCEL = 4;

describe("the handover", () => {
  let game: Console;
  let platformComes: Uint8Array;
  let towed: number[];
  beforeAll(async () => {
    game = await Console.switchOn(await buildRom((source) => [startingWithFlight(2), withoutRocks, withShortField].reduce((changed, change) => change(changed), source)));
    game.leaveTitleScreen();
    const pilot = new Pilot(game, { protectsRope: true });
    playUntil(game, () => game.u16("probeIsHandover") === 1, () => pilot.fly(whereToCollect(game)));
    platformComes = game.saveState();
    towed = towedKinds(game);
  });

  const flyPast = (goal: () => number) => {
    game.loadState(platformComes);
    playUntil(game, () => game.s16("probeHatchY") > 224, () => game.play(1, steer(game.s16("probePlayerX"), goal())));
  };

  test("delivers the whole rope when you fly straight across the hatch", () => {
    flyPast(() => whereToGo(game));
    expect(towed.length).toBeGreaterThan(3);
    expect(game.u16("probeDeliveredCount")).toBe(towed.length);
    expect(towedKinds(game)).toEqual(towed.map(() => NO_PARCEL));
  });

  test("delivers nothing when you fly beside the hatch", () => {
    flyPast(() => whereToGo(game) + (game.s16("probeHatchX") > 160 ? -1 : 1) * (game.u16("probeHatchWidth") / 2 + 3 * SHIP_WIDTH));
    expect(game.u16("probeDeliveredCount")).toBe(0);
    expect(towedKinds(game)).toEqual(towed);
  });

  test("delivers only a part when you come in swinging", () => {
    const delivered = [30, 40, 50, 60].map((swing) => {
      let frame = 0;
      flyPast(() => whereToGo(game) + (frame++ % 200 < 100 ? -swing : swing));
      return game.u16("probeDeliveredCount");
    });
    expect(delivered.filter((count) => count > 0 && count < towed.length)).not.toEqual([]);
  });

  test("is followed by the score and a new launch, with an empty rope", () => {
    game.loadState(platformComes);
    playUntil(game, () => game.u16("probeResultCount") === 1, () => game.play(1));
    const frameBefore = game.u32("probeFrame");
    playUntil(game, () => game.u32("probeFrame") > frameBefore, () => game.play(1));
    expect(towedKinds(game)).toEqual([]);
    expect(game.u16("probeIsHandover")).toBe(0);
    playUntil(game, () => towedKinds(game).length > 0, () => game.play(1));
  });
});
