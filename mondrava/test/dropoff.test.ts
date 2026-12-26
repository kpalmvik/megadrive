import { beforeAll, describe, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { hatchIsNear, missingFrom, orderedKinds, playUntil, steer, towed, towedKinds, whereToGo, withJourneyOf, withoutCrates, withoutRocks } from "./play.ts";

const NO_PARCEL = 4;
const SHIP_START_Y = 200;
const ROPE_LINK_LENGTH = 11;
const MIDDLE = 160;

describe("the hatches along the way", () => {
  let game: Console;
  let hatchComes: Uint8Array;
  let brought: number[];
  let wanted: number[];
  beforeAll(async () => {
    game = await Console.switchOn(await buildRom((source) => withJourneyOf(1)(withoutCrates(withoutRocks(source)))));
    game.leaveTitleScreen();
    playUntil(game, () => hatchIsNear(game));
    hatchComes = game.saveState();
    brought = towedKinds(game);
    wanted = orderedKinds(game);
  });

  const fly = (goal: () => number) => game.play(1, steer(game.s16("probePlayerX"), goal()));
  const flyPast = (goal: () => number) => {
    game.loadState(hatchComes);
    let delivered = 0;
    playUntil(game, () => !hatchIsNear(game), () => {
      delivered = Math.max(delivered, game.u16("probeDeliveredCount"));
      fly(goal);
    });
    return delivered;
  };

  test("come at the edge that is farthest from the ship, in time to get there", () => {
    game.loadState(hatchComes);
    const [shipX, hatchX] = [game.s16("probePlayerX"), whereToGo(game)];
    expect(hatchX < 80 || hatchX > 240).toBe(true);
    expect(hatchX < MIDDLE).toBe(shipX > MIDDLE);
    playUntil(game, () => Math.abs(game.s16("probePlayerX") - whereToGo(game)) < 4, () => fly(() => whereToGo(game)));
    expect(game.s16("probeHatchY")).toBeLessThan(SHIP_START_Y - 8 * ROPE_LINK_LENGTH);
  });

  test("take the whole rope when you fly straight across, and then want something new", () => {
    expect(brought.length).toBeGreaterThan(3);
    const delivered = flyPast(() => whereToGo(game));
    expect(delivered).toBeGreaterThanOrEqual(brought.length);
    expect(towedKinds(game)).toEqual([]);
    expect(orderedKinds(game)).toHaveLength(wanted.length);
    game.play(1);
    expect(game.u16("probeMissingKind")).toBe(orderedKinds(game)[0]);
    game.play(SHIP_START_Y);
    expect(game.s16("probePlayerY")).toBeGreaterThan(SHIP_START_Y - 3 * ROPE_LINK_LENGTH);
    playUntil(game, () => towed(game) > 2);
  });

  test("don't ask again for what they already got", () => {
    game.loadState(hatchComes);
    expect(missingFrom(wanted, brought)).toEqual([]);
    while (hatchIsNear(game)) {
      expect(game.u16("probeMissingKind")).toBe(NO_PARCEL);
      fly(() => whereToGo(game));
    }
  });

  test("can be skipped, and then you keep your rope", () => {
    expect(flyPast(() => MIDDLE)).toBe(0);
    expect(towedKinds(game).slice(0, brought.length)).toEqual(brought);
  });

  test("leave no gaps in the rope when you swerve away with the rest of it", () => {
    const delivered = flyPast(() => (game.u16("probeDeliveredCount") < 2 ? whereToGo(game) : MIDDLE));
    expect(delivered).toBeGreaterThan(0);
    expect(delivered).toBeLessThan(brought.length);
    game.play(60);
    expect(towed(game)).toBeGreaterThan(0);
    expect(towedKinds(game)).not.toContain(NO_PARCEL);
  });

  test("come twice, and everything they got ends up in the pile", () => {
    game.loadState(hatchComes);
    let [delivered, visits, wasNear] = [0, 1, true];
    playUntil(game, () => game.u16("probeJourneyCount") === 1, () => {
      const before = game.u16("probeDeliveredCount");
      fly(() => whereToGo(game));
      delivered += Math.max(0, game.u16("probeDeliveredCount") - before);
      if (hatchIsNear(game) && !wasNear) visits++;
      wasNear = hatchIsNear(game);
    });
    expect(visits).toBe(2);
    expect(delivered).toBeGreaterThan(8);
    expect(game.u16("probePileCount")).toBe(delivered);
  });
});
