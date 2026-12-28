import { describe, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { BLUE, catchingNothing, GREEN, hatchIsNear, playUntil, RED, steer, THEME_ENDS, whereToCollect, whereToGo, withoutRocks, withRopeOf, YELLOW } from "./play.ts";

const LONG_ENOUGH_TO_LAUGH = 150;
const FIRST_FLIGHT = 0;

describe("the delivery note", () => {
  const NO_THREE = [YELLOW, RED, YELLOW, RED, BLUE, GREEN, RED, BLUE];
  const THREE_YELLOW = [YELLOW, YELLOW, YELLOW, RED, BLUE, GREEN, RED, BLUE];

  async function launch(rope: number[]) {
    const game = await Console.switchOn(await buildRom((source) => withRopeOf(rope)(withoutRocks(source))));
    game.leaveTitleScreen();
    return game;
  }
  const beside = (hatchX: number) => (hatchX > 160 ? 20 : 300);
  const atNoHatch = (game: Console) => (hatchIsNear(game) || game.u16("probeIsHandover") ? beside(whereToGo(game)) : whereToCollect(game));
  const onlyAtTheEnd = (game: Console) => (hatchIsNear(game) ? beside(whereToGo(game)) : whereToCollect(game));

  test.each([
    { name: "three full ropes", rope: NO_THREE, goal: whereToCollect, fewest: 20, most: 24 },
    { name: "the extra hatches that three yellow bring", rope: THREE_YELLOW, goal: whereToCollect, fewest: 25, most: 48 },
    { name: "one full rope", rope: NO_THREE, goal: onlyAtTheEnd, fewest: 7, most: 8 },
    { name: "nothing at all", rope: NO_THREE, goal: atNoHatch, fewest: 0, most: 0 },
  ])("is counted, stamped and gone before the tune starts over, with $name", async ({ rope, goal, fewest, most }) => {
    const game = await launch(rope);
    let [delivered, stampedAt, clock] = [0, 0, 0];
    playUntil(game, () => game.u16("probeFlightNumber") !== FIRST_FLIGHT, () => {
      const before = game.u16("probeDeliveredCount");
      game.play(1, steer(game.s16("probePlayerX"), goal(game)));
      delivered += Math.max(0, game.u16("probeDeliveredCount") - before);
      const now = game.u16("probeMusicTime");
      if (game.u16("probeStampCount") === 1 && stampedAt === 0) stampedAt = now;
      if (game.u16("probeFlightNumber") === FIRST_FLIGHT) clock = now;
    });
    expect(delivered).toBeGreaterThanOrEqual(fewest);
    expect(delivered).toBeLessThanOrEqual(most);
    expect(clock).toBeLessThan(THEME_ENDS);
    expect(clock - stampedAt).toBeGreaterThan(LONG_ENOUGH_TO_LAUGH);
  });

  test("is gone in time even if you never caught anything", async () => {
    const empty = await Console.switchOn(await buildRom((source) => catchingNothing(withoutRocks(source))));
    empty.leaveTitleScreen();
    let clock = 0;
    playUntil(empty, () => empty.u16("probeFlightNumber") !== FIRST_FLIGHT, () => {
      empty.play(1);
      if (empty.u16("probeFlightNumber") === FIRST_FLIGHT) clock = empty.u16("probeMusicTime");
    });
    expect(empty.u16("probeStampCount")).toBe(1);
    expect(clock).toBeLessThan(THEME_ENDS);
  });

  test("doesn't slow the music down while the parcels are counted", async () => {
    const game = await launch(THREE_YELLOW);
    const play = () => game.play(1, steer(game.s16("probePlayerX"), whereToCollect(game)));
    playUntil(game, () => game.u16("probeIsHandover") === 1, play);
    const startedAt = game.u16("probeMusicTime");
    let frames = 0;
    playUntil(game, () => game.u16("probeStampCount") === 1, () => {
      play();
      frames++;
    });
    expect(frames - (game.u16("probeMusicTime") - startedAt)).toBeLessThanOrEqual(2);
  });
});
