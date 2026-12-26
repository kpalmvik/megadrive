import { expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { gateOnScreen, Pilot } from "./pilot.ts";
import { rocksOnScreen, startingWithFlight } from "./play.ts";
import { surveyFlight } from "./survey.ts";

async function flyCarefully(flight: number) {
  const game = await Console.switchOn(await buildRom(startingWithFlight(flight)));
  game.leaveTitleScreen(102);
  return { game, survey: surveyFlight(game, new Pilot(game, { protectsRope: true })) };
}

test.each([
  { flight: 1, gates: 0, fewestRocks: 4 },
  { flight: 7, gates: 2, fewestRocks: 7 },
])("a careful pilot gets through flight $flight, and nothing is left at the climax", async ({ flight, gates, fewestRocks }) => {
  const { game, survey } = await flyCarefully(flight);
  expect(survey.averageRocks).toBeGreaterThan(fewestRocks);
  expect(survey.hits).toBeLessThanOrEqual(2);
  expect(survey.droppedFrames).toBe(0);
  expect(game.u16("probeGateCount")).toBe(gates);
  expect(rocksOnScreen(game)).toBe(0);
  expect(gateOnScreen(game)).toBeUndefined();
});
