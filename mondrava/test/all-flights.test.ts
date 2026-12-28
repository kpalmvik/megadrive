import { describe, expect, test } from "vitest";
import type { Console } from "./console.ts";
import { gateOnScreen } from "./pilot.ts";
import { BLUE, callingHatchesNonstop, collect, flyTo, GREEN, hatchIsNear, isFieldOver, MIDDLE, playUntil, RED, startingWithFlight, startWith, withoutRocks, withRopeOf, YELLOW } from "./play.ts";

const LAST_FLIGHT = 7;
const isDockShown = (game: Console) => game.s16("probeHatchY") > -24 && game.s16("probeHatchY") < 224;

describe("every flight", () => {
  test.each([1, 2, 3, 4, 5, 6, LAST_FLIGHT])("has docks, powers and points, like flight %i", async (flight) => {
    const game = await startWith(103, startingWithFlight(flight), withoutRocks, withRopeOf([RED, RED, RED, GREEN, BLUE, YELLOW, GREEN, BLUE]));
    playUntil(game, () => hatchIsNear(game), () => collect(game));
    playUntil(game, () => !hatchIsNear(game), () => collect(game));
    expect(game.u16("probeOrderCount")).toBe(0);
    expect(game.u16("probeScore")).toBeGreaterThan(0);
    expect(game.u16("probeNewPowerCount")).toBeGreaterThan(0);
  });

  test("lets customs and the docks take turns, however often you call one", async () => {
    const yellowEverywhere = withRopeOf([YELLOW, YELLOW, YELLOW, RED, BLUE, GREEN, RED, BLUE]);
    const game = await startWith(103, startingWithFlight(LAST_FLIGHT), withoutRocks, callingHatchesNonstop, yellowEverywhere);
    let [docks, wasNear] = [0, false];
    playUntil(game, () => isFieldOver(game), () => {
      if (hatchIsNear(game)) flyTo(game, MIDDLE);
      else collect(game);
      if (hatchIsNear(game) && !wasNear) docks++;
      wasNear = hatchIsNear(game);
      if (gateOnScreen(game)) expect(hatchIsNear(game) || (docks > 0 && isDockShown(game))).toBe(false);
    });
    expect(docks).toBeGreaterThan(3);
    expect(game.u16("probeGateCount")).toBe(2);
    expect(gateOnScreen(game)).toBeUndefined();
  });
});
