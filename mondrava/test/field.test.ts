import { expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { gateOnScreen, Pilot } from "./pilot.ts";
import { MIDDLE, rocksOnScreen, startingWithFlight } from "./play.ts";
import { surveyFlight } from "./survey.ts";

async function onlyDodge(flight: number) {
  const game = await Console.switchOn(await buildRom(startingWithFlight(flight)));
  game.leaveTitleScreen(102);
  return { game, survey: surveyFlight(game, new Pilot(game, { protectsRope: true }), () => MIDDLE) };
}

test.each([
  { flight: 1, gates: 0, fewestRocks: 4 },
  { flight: 7, gates: 2, fewestRocks: 5 },
])("a pilot who only dodges gets through flight $flight, and nothing is left at the climax", async ({ flight, gates, fewestRocks }) => {
  const { game, survey } = await onlyDodge(flight);
  expect(survey.averageRocks).toBeGreaterThan(fewestRocks);
  expect(survey.hits).toBeLessThanOrEqual(1);
  expect(survey.droppedFrames).toBe(0);
  expect(game.u16("probeGateCount")).toBe(gates);
  expect(rocksOnScreen(game)).toBe(0);
  expect(gateOnScreen(game)).toBeUndefined();
});
