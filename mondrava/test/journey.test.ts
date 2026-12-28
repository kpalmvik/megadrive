import { beforeAll, describe, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { playUntil, steer, whereToCollect, withJourneyOf, withoutRocks, withShortField } from "./play.ts";

const BESIDE_THE_HATCH = 80;

describe("a journey of two flights", () => {
  let game: Console;
  let start: Uint8Array;
  beforeAll(async () => {
    game = await Console.switchOn(await buildRom((source) => [withJourneyOf(2), withoutRocks, withShortField].reduce((changed, change) => change(changed), source)));
    game.leaveTitleScreen();
    start = game.saveState();
  });

  function flyToTheEnd(missBy: number) {
    game.loadState(start);
    let delivered = 0;
    playUntil(game, () => game.u16("probeJourneyCount") === 1, () => {
      const before = game.u16("probeDeliveredCount");
      const side = game.s16("probeHatchX") > 160 ? -1 : 1;
      const goal = whereToCollect(game) + (game.u16("probeIsHandover") ? side * missBy : 0);
      game.play(1, steer(game.s16("probePlayerX"), goal));
      delivered += Math.max(0, game.u16("probeDeliveredCount") - before);
    });
    return delivered;
  }

  test("ends with everything you delivered in one pile, under one last stamp", () => {
    const delivered = flyToTheEnd(0);
    expect(delivered).toBeGreaterThan(5);
    expect(game.u16("probePileCount")).toBe(delivered);
    expect(game.u16("probeStampCount")).toBe(2);
  });

  test("gets its stamp even if nothing arrived", () => {
    expect(flyToTheEnd(BESIDE_THE_HATCH)).toBe(0);
    expect(game.u16("probePileCount")).toBe(0);
  });

  test("goes back to the title screen even if you hold Start, and a new journey starts from the first flight", () => {
    flyToTheEnd(BESIDE_THE_HATCH);
    const frameAtTheEnd = game.u32("probeFrame");
    game.play(200);
    expect(game.u32("probeFrame")).toBe(frameAtTheEnd);
    game.play(60, { start: true });
    game.play(200);
    expect(game.u32("probeFrame")).toBe(frameAtTheEnd);
    game.play(4, { start: true });
    playUntil(game, () => game.u32("probeFrame") > frameAtTheEnd + 50, () => game.play(1));
    expect(game.u16("probeFlightNumber")).toBe(0);
  });
});
