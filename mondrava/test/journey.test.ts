import { beforeAll, describe, expect, test } from "vitest";
import type { Console } from "./console.ts";
import { flyTo, playUntil, startWith, whereToCollect, withGoalsOf, withJourneyOf, withoutRocks, withShortField } from "./play.ts";

const BESIDE_THE_HATCH = 80;
const [FIRST_LEVEL, SECOND_LEVEL] = [0, 1];
const pointsFor = (parcels: number) => (parcels * (parcels + 1)) / 2;

describe("a journey of two levels", () => {
  let game: Console;
  let start: Uint8Array;
  beforeAll(async () => {
    game = await startWith(100, withJourneyOf(2), withoutRocks, withShortField, withGoalsOf(pointsFor(3)));
    start = game.saveState();
  });

  function playLevel(missBy: number) {
    const resultsBefore = game.u16("probeResultCount");
    let delivered = 0;
    playUntil(game, () => game.u16("probeResultCount") > resultsBefore, () => {
      const side = game.s16("probeHatchX") > 160 ? -1 : 1;
      flyTo(game, whereToCollect(game) + (game.u16("probeIsHandover") ? side * missBy : 0));
      delivered = Math.max(delivered, game.u16("probeDeliveredCount"));
    });
    return delivered;
  }
  function waitForLaunch() {
    const frameBefore = game.u32("probeFrame");
    playUntil(game, () => game.u32("probeFrame") > frameBefore, () => game.play(1));
  }

  test("goes on to the next level when you reach the goal", () => {
    game.loadState(start);
    expect(pointsFor(playLevel(0))).toBeGreaterThanOrEqual(game.u16("probeGoal"));
    waitForLaunch();
    expect(game.u16("probeFlightNumber")).toBe(SECOND_LEVEL);
    expect(game.u16("probeScore")).toBe(0);
  });

  test("gives you the same level again when you miss it, as many times as it takes", () => {
    game.loadState(start);
    for (let attempt = 0; attempt < 3; attempt++) {
      expect(playLevel(BESIDE_THE_HATCH)).toBe(0);
      waitForLaunch();
      expect(game.u16("probeFlightNumber")).toBe(FIRST_LEVEL);
    }
    playLevel(0);
    waitForLaunch();
    expect(game.u16("probeFlightNumber")).toBe(SECOND_LEVEL);
  });

  test("ends with a pile of what you delivered on the levels you made it through", () => {
    game.loadState(start);
    const first = playLevel(0);
    waitForLaunch();
    playLevel(BESIDE_THE_HATCH);
    waitForLaunch();
    const second = playLevel(0);
    playUntil(game, () => game.u16("probeJourneyCount") === 1, () => game.play(1));
    expect(game.u16("probePileCount")).toBe(first + second);
  });

  test("goes back to the title screen even if you hold Start, and a new journey starts from the first level", () => {
    game.loadState(start);
    playLevel(0);
    waitForLaunch();
    playLevel(0);
    playUntil(game, () => game.u16("probeJourneyCount") === 1, () => game.play(1));
    const frameAtTheEnd = game.u32("probeFrame");
    game.play(200);
    expect(game.u32("probeFrame")).toBe(frameAtTheEnd);
    game.play(60, { start: true });
    game.play(200);
    expect(game.u32("probeFrame")).toBe(frameAtTheEnd);
    game.play(4, { start: true });
    playUntil(game, () => game.u32("probeFrame") > frameAtTheEnd + 50, () => game.play(1));
    expect(game.u16("probeFlightNumber")).toBe(FIRST_LEVEL);
  });
});
