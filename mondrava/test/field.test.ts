import { expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { CLIMAX_STARTS, playUntil, rocksOnScreen } from "./play.ts";
import { Pilot } from "./pilot.ts";

test.each([1, 2])("a careful pilot gets through the whole field, and the rocks are gone at the climax (flight %i)", async (seed) => {
  const game = await Console.switchOn(await buildRom());
  game.leaveTitleScreen(100 + seed);
  const pilot = new Pilot(game, { protectsRope: true });
  let mostRocks = 0;
  playUntil(game, () => game.u16("probeMusicTime") >= CLIMAX_STARTS, () => {
    pilot.fly(game.s16("probeParcelX"));
    mostRocks = Math.max(mostRocks, rocksOnScreen(game));
  });
  expect(mostRocks).toBeGreaterThan(8);
  expect(game.u16("probeHitCount")).toBeLessThanOrEqual(1);
  expect(rocksOnScreen(game)).toBe(0);
});
