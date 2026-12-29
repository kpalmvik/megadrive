import { describe, expect, test } from "vitest";
import type { Console } from "./console.ts";
import { Pilot, rocksInField } from "./pilot.ts";
import { BLUE, collect, GREEN, hasPower, isFieldOver, playUntil, powerEnd, RED, startWith, sweep, towed, whereToCollect, withManyRocks, withoutHatches, withRopeOf, YELLOW } from "./play.ts";

const SHIP_REACH = 12;

describe("three blue", () => {
  test.each([101, 107])("crack every rock that reaches the ship, but the splinters can cut the rope, after %i frames on the title screen", async (wait) => {
    const game = await startWith(wait, withoutHatches, withRopeOf([BLUE, BLUE, BLUE, RED, GREEN, RED, GREEN, RED]));
    const middleOfShield = (thing: { x: number; y: number }) => Math.hypot(thing.x - game.s16("probePlayerX"), thing.y - game.s16("probePlayerY"));
    const splinters = () => rocksInField(game).filter(({ isSplinter }) => isSplinter);
    const isWellOnScreen = ({ x, y }: { x: number; y: number }) => x > 8 && x < 300 && y < 210;
    let cutBySplinters = 0;
    playUntil(game, () => isFieldOver(game), () => {
      const [wasShielded, splits, before] = [hasPower(game, BLUE), game.u16("probeSplitCount"), splinters()];
      if (wasShielded) sweep(game);
      else collect(game);
      const now = splinters();
      if (game.u16("probeSplitCount") > splits) expect(now.length).toBeGreaterThan(before.length);
      cutBySplinters += before.filter((splinter) => isWellOnScreen(splinter) && !now.some(({ slot }) => slot === splinter.slot)).length;
      if (!wasShielded || !hasPower(game, BLUE)) return;
      for (const rock of rocksInField(game)) if (!rock.isSplinter) expect(middleOfShield(rock)).toBeGreaterThan(SHIP_REACH);
    });
    expect(game.u16("probeSplitCount")).toBeGreaterThan(3);
    expect(cutBySplinters).toBeGreaterThan(0);
  });
});

describe("three red", () => {
  type FlyFrame = (game: Console, burning: number) => void;
  const sweepWhenBurning: FlyFrame = (game, burning) => (burning > 0 && towed(game) > burning + 1 ? sweep(game) : collect(game));
  function letRopeTakeTheHits(): FlyFrame {
    let pilot: Pilot | undefined;
    return (game) => {
      pilot ??= new Pilot(game, { protectsRope: false });
      pilot.fly(whereToCollect(game));
    };
  }

  async function flyOnFire(wait: number, kinds: number[], flyFrame: FlyFrame) {
    const kept: { count: number; burning: number }[] = [];
    const game = await startWith(wait, withoutHatches, withManyRocks, withRopeOf(kinds));
    playUntil(game, () => isFieldOver(game), () => {
      const [burning, hits] = [powerEnd(game, RED), game.u16("probeHitCount")];
      flyFrame(game, burning);
      if (burning > 0 && game.u16("probeHitCount") > hits) kept.push({ count: towed(game), burning });
    });
    return { kept, bounces: game.u16("probeBounceCount") };
  }

  test("burn from the ship to the last of them, and only what hangs below can be cut off", async () => {
    const flights = await Promise.all([107, 110, 113].map((wait) => flyOnFire(wait, [BLUE, RED, RED, RED, GREEN, YELLOW, GREEN, YELLOW], letRopeTakeTheHits())));
    const kept = flights.flatMap((flight) => flight.kept);
    expect(flights.reduce((sum, { bounces }) => sum + bounces, 0)).toBeGreaterThan(0);
    expect(kept.filter(({ count, burning }) => count > 0 && count < burning)).toEqual([]);
    expect(kept.filter(({ count, burning }) => count >= burning).length).toBeGreaterThan(0);
  });

  test.each([101, 107])("don't protect the ship, after %i frames on the title screen", async (wait) => {
    const { kept, bounces } = await flyOnFire(wait, [RED, RED, RED, RED, RED, RED, RED, RED], sweepWhenBurning);
    expect(bounces).toBeGreaterThan(0);
    expect(kept.length).toBeGreaterThan(0);
    expect(kept.every(({ count }) => count === 0)).toBe(true);
  });
});
