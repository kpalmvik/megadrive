import { describe, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { Pilot } from "./pilot.ts";
import { lost, playUntil, towed } from "./play.ts";

describe("the rocks", () => {
  test("cut the rope where they hit, and what hangs above the cut stays", async () => {
    const game = await Console.switchOn(await buildRom());
    game.leaveTitleScreen();
    const pilot = new Pilot(game, { protectsRope: false });
    let partialCuts = 0;
    for (let hit = 1; hit <= 8; hit++) {
      let before = { towed: 0, lost: 0 };
      playUntil(game, () => game.u16("probeHitCount") === hit, () => {
        before = { towed: towed(game), lost: lost(game) };
        pilot.fly(game.s16("probeParcelX"));
      });
      const lostNow = lost(game) - before.lost;
      expect(towed(game)).toBe(before.towed - lostNow);
      if (towed(game) > 0) partialCuts++;
    }
    expect(partialCuts).toBeGreaterThan(2);
  });

  test("leave a way through for a pilot who protects the whole rope", async () => {
    const game = await Console.switchOn(await buildRom());
    game.leaveTitleScreen();
    const pilot = new Pilot(game, { protectsRope: true });
    for (let frame = 0; frame < 3000; frame++) pilot.fly(game.s16("probeParcelX"));
    expect(game.u16("probeHitCount")).toBeLessThanOrEqual(1);
  });
});
