import { beforeAll, describe, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { gateOnScreen, LEFTMOST_X, RIGHTMOST_X } from "./pilot.ts";
import { playUntil, startingWithFlight, steer, towed, withoutHatches, withoutPowers, withoutRocks } from "./play.ts";

const LAST_FLIGHT = 7;
const REACTION_FRAMES = 20;
const SHORTLY_BEFORE_LAST_CUSTOMS = 2600;

const hits = (game: Console) => game.u16("probeHitCount");
const flyTo = (game: Console, x: number) => game.play(1, steer(game.s16("probePlayerX"), x));
const farthestSide = (x: number) => (x < 160 ? RIGHTMOST_X : LEFTMOST_X);

function arrival(game: Console) {
  const gate = gateOnScreen(game)!;
  const framesLeft = Math.max(0, (game.s16("probePlayerY") - 32 - gate.y) / 2);
  return { framesLeft, openingX: gate.openingX + framesLeft * gate.slideSpeed + gate.openingWidth / 2 - 4 };
}

describe("customs, with a full rope on the last flight", () => {
  let game: Console;
  let start: Uint8Array;
  beforeAll(async () => {
    game = await Console.switchOn(await buildRom((source) => [startingWithFlight(LAST_FLIGHT), withoutRocks, withoutHatches, withoutPowers].reduce((changed, change) => change(changed), source)));
    game.leaveTitleScreen(101);
    playUntil(game, () => game.u16("probeMusicTime") >= SHORTLY_BEFORE_LAST_CUSTOMS);
    expect(towed(game)).toBe(8);
    start = game.saveState();
  });

  function waitForCustomsAt(x: number) {
    game.loadState(start);
    playUntil(game, () => gateOnScreen(game) !== undefined, () => flyTo(game, x));
    return hits(game);
  }
  const isOver = (hitsBefore: number) => () => !gateOnScreen(game) || hits(game) > hitsBefore;

  test("flying into the wall costs the whole rope, once", () => {
    const hitsBefore = waitForCustomsAt(160);
    const wall = farthestSide(gateOnScreen(game)!.openingX);
    playUntil(game, isOver(hitsBefore), () => flyTo(game, wall));
    expect(towed(game)).toBe(0);
    playUntil(game, () => !gateOnScreen(game), () => game.play(1));
    expect(hits(game)).toBe(hitsBefore + 1);
  });

  test.each([LEFTMOST_X, RIGHTMOST_X])("the ship always has time to reach the opening, even from x = %i", (side) => {
    const hitsBefore = waitForCustomsAt(side);
    expect(game.s16("probePlayerX")).toBe(side);
    game.play(REACTION_FRAMES);
    playUntil(game, isOver(hitsBefore), () => flyTo(game, arrival(game).openingX));
    expect(towed(game)).toBeGreaterThan(0);
  });

  test("arriving at the last moment costs the end of the rope", () => {
    const hitsBefore = waitForCustomsAt(160);
    playUntil(game, isOver(hitsBefore), () => {
      const { framesLeft, openingX } = arrival(game);
      const hasTimeToSpare = Math.abs(openingX - game.s16("probePlayerX")) < framesLeft * 2 - 4;
      flyTo(game, hasTimeToSpare ? farthestSide(openingX) : openingX);
    });
    expect(towed(game)).toBeGreaterThan(0);
    expect(towed(game)).toBeLessThan(8);
  });
});
