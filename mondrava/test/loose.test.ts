import { beforeAll, describe, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { Pilot } from "./pilot.ts";
import { looseParcels, lost, playUntil, steer, towed, whereToGo } from "./play.ts";

const CUTS = 5;
const FRAMES_TO_SAVE = 200;

type Cut = { state: Uint8Array; lost: number };

describe("cargo that came loose", () => {
  let game: Console;
  const cuts: Cut[] = [];
  beforeAll(async () => {
    game = await Console.switchOn(await buildRom());
    game.leaveTitleScreen(101);
    game.play(30);
    const pilot = new Pilot(game, { protectsRope: false });
    while (cuts.length < CUTS) {
      const before = lost(game);
      playUntil(game, () => lost(game) - before >= 2, () => pilot.fly(whereToGo(game)));
      cuts.push({ state: game.saveState(), lost: lost(game) - before });
      for (let frame = 0; frame < FRAMES_TO_SAVE; frame++) pilot.fly(whereToGo(game));
    }
  });

  function savedAfter(cut: Cut, goal: () => number) {
    game.loadState(cut.state);
    const [hits, savedBefore] = [game.u16("probeHitCount"), game.u16("probeSavedCount")];
    for (let frame = 0; frame < FRAMES_TO_SAVE && game.u16("probeHitCount") === hits; frame++) {
      game.play(1, steer(game.s16("probePlayerX"), goal()));
    }
    return game.u16("probeSavedCount") - savedBefore;
  }
  const total = (numbers: number[]) => numbers.reduce((sum, number) => sum + number, 0);
  const middleOfLooseCargo = () => {
    const xs = looseParcels(game).map(({ x }) => x);
    return xs.length > 0 ? total(xs) / xs.length : game.s16("probePlayerX");
  };

  test("can be saved if you go after it, but not by sitting still", () => {
    const lostInAll = total(cuts.map((cut) => cut.lost));
    const byChasing = total(cuts.map((cut) => savedAfter(cut, middleOfLooseCargo)));
    const bySitting = total(cuts.map((cut) => savedAfter(cut, () => game.s16("probePlayerX"))));
    expect(byChasing).toBeGreaterThan(lostInAll * 0.4);
    expect(byChasing).toBeLessThanOrEqual(lostInAll);
    expect(bySitting).toBeLessThan(lostInAll * 0.2);
  });

  test("is back on the rope when it's saved, and no longer loose", () => {
    const cut = cuts.find((candidate) => savedAfter(candidate, middleOfLooseCargo) > 0)!;
    game.loadState(cut.state);
    const savedBefore = game.u16("probeSavedCount");
    let before = { towed: 0, loose: 0 };
    playUntil(game, () => game.u16("probeSavedCount") > savedBefore, () => {
      before = { towed: towed(game), loose: looseParcels(game).length };
      game.play(1, steer(game.s16("probePlayerX"), middleOfLooseCargo()));
    });
    expect(towed(game)).toBe(before.towed + 1);
    expect(looseParcels(game).length).toBe(before.loose - 1);
  });
});
