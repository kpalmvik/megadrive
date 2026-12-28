import { describe, expect, test } from "vitest";
import { BLUE, collect, FULL, GREEN, hasPower, isFieldOver, playUntil, RED, slidingParcels, startWith, towed, towedKinds, withoutHatches, withoutRocks, withRopeOf, YELLOW } from "./play.ts";

const COLOURS = [RED, BLUE, YELLOW, GREEN];
const LONGEST_SLIDE = 50;
const TUNNEL_IS_GONE = 600;

describe("three parcels of the same colour in a row", () => {
  const areThreeInARow = (kinds: number[], colour: number) => kinds.some((_, i) => [0, 1, 2].every((next) => kinds[i + next] === colour));

  test.each([
    { name: "hatches that empty it", edits: [withoutRocks, withRopeOf([BLUE, RED, RED, RED, YELLOW, GREEN, GREEN, GREEN])] },
    { name: "rocks that cut the rope", edits: [withoutHatches, withRopeOf([RED, GREEN, GREEN, GREEN, RED, YELLOW, YELLOW, YELLOW])] },
  ])("give a power wherever they hang, and only until there are fewer left, with $name", async ({ edits }) => {
    const game = await startWith(103, ...edits);
    const changes = { gained: 0, lost: 0 };
    let before: number[] = [];
    let framesUnchanged = 0;
    let had = COLOURS.map(() => false);
    playUntil(game, () => isFieldOver(game), () => {
      const frame = game.u32("probeFrame");
      collect(game);
      if (game.u32("probeFrame") === frame) return;
      const kinds = towedKinds(game);
      const has = COLOURS.map((colour) => hasPower(game, colour));
      framesUnchanged = kinds.join() === before.join() ? framesUnchanged + 1 : 0;
      if (framesUnchanged > LONGEST_SLIDE && game.u16("probeMusicTime") > TUNNEL_IS_GONE) expect(has).toEqual(COLOURS.map((colour) => areThreeInARow(kinds, colour)));
      changes.gained += has.filter((now, i) => now && !had[i]).length;
      changes.lost += has.filter((now, i) => !now && had[i]).length;
      [before, had] = [kinds, has];
    });
    expect(changes.gained).toBeGreaterThan(0);
    expect(changes.lost).toBeGreaterThan(0);
  });

  test("give two powers at once when there are two different threes", async () => {
    const game = await startWith(103, withoutRocks, withoutHatches, withRopeOf([RED, RED, RED, YELLOW, BLUE, BLUE, BLUE, GREEN]));
    playUntil(game, () => towed(game) === FULL, () => collect(game));
    game.play(1);
    expect(COLOURS.filter((colour) => hasPower(game, colour))).toEqual([RED, BLUE]);
  });
});

describe("a new power", () => {
  const FRAMES_TO_SEE_IT = 12;

  test("stops the game for a moment when the third parcel has landed, but never in the tunnel", async () => {
    const game = await startWith(103, withoutRocks, withoutHatches, withRopeOf([RED, RED, RED, GREEN, BLUE, BLUE, BLUE, GREEN]));
    let [stoodStill, had, powers] = [0, 0, 0];
    playUntil(game, () => powers === 2, () => {
      const frame = game.u32("probeFrame");
      collect(game);
      if (game.u32("probeFrame") === frame) stoodStill++;
      else {
        const has = COLOURS.filter((colour) => hasPower(game, colour)).length;
        if (has > had) {
          powers++;
          expect(slidingParcels(game)).toBe(0);
          expect(stoodStill).toBeGreaterThanOrEqual(FRAMES_TO_SEE_IT);
          expect(game.u16("probeMusicTime")).toBeGreaterThan(384);
        } else expect(stoodStill).toBe(0);
        [had, stoodStill] = [has, 0];
      }
    });
  });
});
