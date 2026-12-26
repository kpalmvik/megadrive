import { beforeAll, describe, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { hatchIsNear, playUntil, steer, THEME_ENDS, whereToCollect, whereToGo, withoutRocks } from "./play.ts";

const LONG_ENOUGH_TO_LAUGH = 150;
const FIRST_FLIGHT = 0;

describe("the delivery note", () => {
  let game: Console;
  let start: Uint8Array;
  beforeAll(async () => {
    game = await Console.switchOn(await buildRom(withoutRocks));
    game.leaveTitleScreen();
    start = game.saveState();
  });

  const beside = (hatchX: number) => (hatchX > 160 ? 20 : 300);
  const atEveryHatch = () => whereToCollect(game);
  const atNoHatch = () => (hatchIsNear(game) || game.u16("probeIsHandover") ? beside(whereToGo(game)) : whereToCollect(game));
  const onlyAtTheEnd = () => (hatchIsNear(game) ? beside(whereToGo(game)) : whereToCollect(game));

  test.each([
    { name: "three full ropes", goal: atEveryHatch, fewest: 20, most: 24 },
    { name: "one full rope", goal: onlyAtTheEnd, fewest: 7, most: 8 },
    { name: "nothing at all", goal: atNoHatch, fewest: 0, most: 0 },
  ])("is counted, stamped and gone before the tune starts over, with $name", ({ goal, fewest, most }) => {
    game.loadState(start);
    let [delivered, stampedAt, clock] = [0, 0, 0];
    playUntil(game, () => game.u16("probeFlightNumber") !== FIRST_FLIGHT, () => {
      const before = game.u16("probeDeliveredCount");
      game.play(1, steer(game.s16("probePlayerX"), goal()));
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
});
