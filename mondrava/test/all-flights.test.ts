import { describe, expect, test } from "vitest";
import { BLUE, collect, GREEN, hatchIsNear, playUntil, RED, startingWithFlight, startWith, withoutRocks, withRopeOf, YELLOW } from "./play.ts";

const LAST_FLIGHT = 7;

describe("every flight", () => {
  test.each([1, 2, 3, 4, 5, 6, LAST_FLIGHT])("has docks, powers and points, like flight %i", async (flight) => {
    const game = await startWith(103, startingWithFlight(flight), withoutRocks, withRopeOf([RED, RED, RED, GREEN, BLUE, YELLOW, GREEN, BLUE]));
    playUntil(game, () => hatchIsNear(game), () => collect(game));
    playUntil(game, () => !hatchIsNear(game), () => collect(game));
    expect(game.u16("probeScore")).toBeGreaterThan(0);
    expect(game.u16("probeNewPowerCount")).toBeGreaterThan(0);
  });
});
