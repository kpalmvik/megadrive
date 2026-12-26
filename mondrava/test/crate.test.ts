import { describe, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { Pilot } from "./pilot.ts";
import { hatchIsNear, playUntil, steer, towed, towedKinds, whereToGo, withCaughtKinds, withJourneyOf, withoutRocks } from "./play.ts";

const [RED, BLUE] = [0, 1];
const [RED_CRATE, DENTED_RED_CRATE] = [5, 9];
const CRATE_SIZE = 3;

async function startCatching(kinds: number[], change = withoutRocks) {
  const game = await Console.switchOn(await buildRom((source) => withJourneyOf(1)(withCaughtKinds(kinds)(change(source)))));
  game.leaveTitleScreen();
  game.play(30);
  return game;
}

describe("crates", () => {
  test("are made of three alike in a row, wherever they hang", async () => {
    const game = await startCatching([BLUE, RED, RED, RED, BLUE]);
    playUntil(game, () => towed(game) === 3 && game.u16("probeCrateCount") === 1 && towedKinds(game)[2] === BLUE);
    expect(towedKinds(game)).toEqual([BLUE, RED_CRATE, BLUE]);
  });

  test("aren't made of three alike with something else between them", async () => {
    const game = await startCatching([RED, RED, BLUE, RED]);
    playUntil(game, () => towed(game) === 4);
    game.play(60);
    expect(towedKinds(game).slice(0, 4)).toEqual([RED, RED, BLUE, RED]);
  });

  test("can be completed even when the rope is full, and nothing is knocked off", async () => {
    const game = await startCatching([RED, BLUE, RED, BLUE, RED, BLUE, RED, RED, RED]);
    playUntil(game, () => towed(game) === 8);
    playUntil(game, () => game.u16("probeCrateCount") === 1);
    expect(towedKinds(game)).toEqual([RED, BLUE, RED, BLUE, RED, BLUE, RED_CRATE]);
    expect(game.u16("probeLostCount")).toBe(0);
  });

  test("deliver everything that's in them, and it all ends up in the pile", async () => {
    const game = await startCatching([RED]);
    playUntil(game, () => hatchIsNear(game));
    const [brought, crates] = [towed(game), towedKinds(game).filter((kind) => kind === RED_CRATE).length];
    expect(crates).toBeGreaterThan(1);
    let [delivered, deliveredFirst] = [0, 0];
    playUntil(game, () => game.u16("probeJourneyCount") === 1, () => {
      const before = game.u16("probeDeliveredCount");
      game.play(1, steer(game.s16("probePlayerX"), whereToGo(game)));
      delivered += Math.max(0, game.u16("probeDeliveredCount") - before);
      if (hatchIsNear(game)) deliveredFirst = Math.max(deliveredFirst, game.u16("probeDeliveredCount"));
    });
    expect(deliveredFirst).toBeGreaterThanOrEqual(brought + crates * (CRATE_SIZE - 1));
    expect(game.u16("probePileCount")).toBe(delivered);
  });

  test("take one rock without the rope being cut, and are dented", async () => {
    const game = await startCatching([RED], (source) => source);
    const pilot = new Pilot(game, { protectsRope: false });
    let before = { kinds: [] as number[], hits: 0 };
    playUntil(game, () => game.u16("probeBounceCount") === 1, () => {
      before = { kinds: towedKinds(game), hits: game.u16("probeHitCount") };
      pilot.fly(whereToGo(game));
    });
    const after = towedKinds(game);
    const dented = after.indexOf(DENTED_RED_CRATE);
    expect(before.kinds[dented]).toBe(RED_CRATE);
    expect(after.slice(0, before.kinds.length)).toEqual(before.kinds.with(dented, DENTED_RED_CRATE));
    expect(game.u16("probeHitCount")).toBe(before.hits);
  });
});
