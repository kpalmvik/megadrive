import { beforeEach, describe, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { Pilot } from "./pilot.ts";
import { missingFrom, NOTHING_MISSING, orderedKinds, playUntil, startingWithFlight, towed, towedKinds } from "./play.ts";

const FLIGHT_WITH_A_LONG_ORDER = 5;

describe("the order", () => {
  let game: Console;
  beforeEach(async () => {
    game = await Console.switchOn(await buildRom(startingWithFlight(FLIGHT_WITH_A_LONG_ORDER)));
  });

  test("starts with something the company wants flying to you, even if you do nothing", () => {
    game.leaveTitleScreen();
    game.play(30);
    const [wantedFirst] = orderedKinds(game);
    expect(game.u16("probeMissingKind")).toBe(wantedFirst);
    playUntil(game, () => towed(game) > 0, () => game.play(1));
    expect(towedKinds(game)[0]).toBe(wantedFirst);
  });

  test.each([0, 7, 19])("asks for the first ordered parcel that isn't on the rope, after %i more frames on the title screen", (wait) => {
    game.play(wait);
    game.leaveTitleScreen();
    game.play(30);
    const pilot = new Pilot(game, { protectsRope: false });
    let changes = 0;
    let lastMissing = game.u16("probeMissingKind");
    for (let frame = 0; frame < 2000; frame++) {
      pilot.fly(game.s16("probeParcelX"));
      const [firstMissing = NOTHING_MISSING] = missingFrom(orderedKinds(game), towedKinds(game));
      expect(game.u16("probeMissingKind")).toBe(firstMissing);
      if (firstMissing !== lastMissing) changes++;
      lastMissing = firstMissing;
    }
    expect(changes).toBeGreaterThan(3);
  });
});
