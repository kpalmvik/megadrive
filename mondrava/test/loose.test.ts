import { beforeAll, describe, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { Pilot } from "./pilot.ts";
import { looseParcels, lost, playUntil, towed, whereToCollect, withoutPowers } from "./play.ts";

const FIRST_FLIGHT = 0;
const CUTS_PER_FLIGHT = 3;
const FRAMES_TO_SAVE = 300;
const [SCREEN_WIDTH, PARCEL_SIZE] = [320, 8];
const QUICK = 15;
const NORMAL = 40;

type Cut = { game: Console; state: Uint8Array; lost: number };

describe("cargo that came loose", () => {
  const cuts: Cut[] = [];
  beforeAll(async () => {
    const rom = await buildRom(withoutPowers);
    for (const wait of [101, 102, 104, 105, 107, 108, 110, 111]) {
      const game = await Console.switchOn(rom);
      game.leaveTitleScreen(wait);
      game.play(30);
      const pilot = new Pilot(game, { protectsRope: false });
      for (let cut = 0; cut < CUTS_PER_FLIGHT; cut++) {
        let lostNow = 0;
        playUntil(game, () => lostNow >= 2, () => {
          const before = lost(game);
          pilot.fly(whereToCollect(game));
          lostNow = lost(game) - before;
        });
        expect(game.u16("probeFlightNumber")).toBe(FIRST_FLIGHT);
        cuts.push({ game, state: game.saveState(), lost: lostNow });
        for (let frame = 0; frame < FRAMES_TO_SAVE; frame++) pilot.fly(whereToCollect(game));
      }
    }
  });

  function savedAfter({ game, state }: Cut, playFrame: (game: Console, frame: number) => void) {
    game.loadState(state);
    const [hits, savedBefore] = [game.u16("probeHitCount"), game.u16("probeSavedCount")];
    for (let frame = 0; frame < FRAMES_TO_SAVE && game.u16("probeHitCount") === hits; frame++) {
      playFrame(game, frame);
    }
    return game.u16("probeSavedCount") - savedBefore;
  }
  const total = (numbers: number[]) => numbers.reduce((sum, number) => sum + number, 0);
  const sitStill = (game: Console) => game.play(1);
  const closestLooseParcel = (game: Console) => {
    const [shipX, shipY] = [game.s16("probePlayerX"), game.s16("probePlayerY")];
    const distance = ({ x, y }: { x: number; y: number }) => Math.hypot(x - shipX, y - shipY);
    return looseParcels(game).sort((a, b) => distance(a) - distance(b))[0]?.x ?? shipX;
  };
  function chaseAfter(framesToReact: number) {
    let pilot: Pilot | undefined;
    return (game: Console, frame: number) => {
      if (frame < framesToReact) return game.play(1);
      pilot ??= new Pilot(game, { protectsRope: true });
      pilot.fly(closestLooseParcel(game));
    };
  }

  test("is mostly gone, but you can save some of it if you're quick", () => {
    const lostInAll = total(cuts.map((cut) => cut.lost));
    const shareSavedBy = (playFrame: () => (game: Console, frame: number) => void) => total(cuts.map((cut) => savedAfter(cut, playFrame()))) / lostInAll;
    const quickly = shareSavedBy(() => chaseAfter(QUICK));
    expect(quickly).toBeGreaterThan(0.2);
    expect(quickly).toBeLessThan(0.6);
    expect(shareSavedBy(() => chaseAfter(NORMAL))).toBeLessThan(quickly);
    expect(shareSavedBy(() => sitStill)).toBeLessThan(quickly / 1.5);
  });

  test("never leaves by the sides, where the ship can't follow", () => {
    for (const { game, state } of cuts) {
      game.loadState(state);
      const alreadyOutside = 32;
      for (let frame = 0; frame < FRAMES_TO_SAVE; frame++) {
        game.play(1);
        for (const { x } of looseParcels(game)) {
          expect(x).toBeGreaterThan(-alreadyOutside);
          expect(x).toBeLessThan(SCREEN_WIDTH - PARCEL_SIZE + alreadyOutside);
        }
      }
    }
  });

  test("is back on the rope when it's saved, and no longer loose", () => {
    const cut = cuts.find((candidate) => savedAfter(candidate, chaseAfter(QUICK)) > 0)!;
    const { game } = cut;
    game.loadState(cut.state);
    const savedBefore = game.u16("probeSavedCount");
    let before = { towed: 0, loose: 0 };
    const playFrame = chaseAfter(QUICK);
    let frame = 0;
    playUntil(game, () => game.u16("probeSavedCount") > savedBefore, () => {
      before = { towed: towed(game), loose: looseParcels(game).length };
      playFrame(game, frame++);
    });
    expect(towed(game)).toBe(before.towed + 1);
    expect(looseParcels(game).length).toBe(before.loose - 1);
  });
});
