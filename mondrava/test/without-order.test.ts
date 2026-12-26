import { beforeAll, describe, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { fallingParcels, hatchIsNear, NOTHING_MISSING, playUntil, startingWithFlight, steer, towed, towedKinds, whereToCollect, withJourneyOf, withoutRocks } from "./play.ts";

const THEME_INTRO_FRAMES = 384;
const SCREEN_WIDTH = 320;
const TOP_EDGE_OF_CORNER = { x: 13, y: 12, length: 22 };

const inSpace = (game: Console) => game.u16("probeMusicTime") > THEME_INTRO_FRAMES;

function isCornerFramed(game: Console) {
  const pixels = game.pixels();
  const isLit = (x: number, y: number) => [0, 1, 2].some((channel) => pixels[(y * SCREEN_WIDTH + x) * 4 + channel] > 0);
  return Array.from({ length: TOP_EDGE_OF_CORNER.length }, (_, i) => isLit(TOP_EDGE_OF_CORNER.x + i, TOP_EDGE_OF_CORNER.y)).every(Boolean);
}

describe("a flight without an order", () => {
  let game: Console;
  let start: Uint8Array;
  let hatchComes: Uint8Array;
  const collect = () => game.play(1, steer(game.s16("probePlayerX"), whereToCollect(game)));
  beforeAll(async () => {
    game = await Console.switchOn(await buildRom((source) => withJourneyOf(1)(withoutRocks(source))));
    game.leaveTitleScreen();
    playUntil(game, () => inSpace(game), collect);
    start = game.saveState();
    playUntil(game, () => hatchIsNear(game), collect);
    hatchComes = game.saveState();
  });

  test("asks for nothing in the corner, unlike a flight with one", async () => {
    game.loadState(start);
    game.play(30);
    expect(game.u16("probeMissingKind")).toBe(NOTHING_MISSING);
    expect(isCornerFramed(game)).toBe(false);

    const ordered = await Console.switchOn(await buildRom(startingWithFlight(2)));
    ordered.leaveTitleScreen();
    playUntil(ordered, () => inSpace(ordered));
    ordered.play(30);
    expect(isCornerFramed(ordered)).toBe(true);
  });

  test("lets so many parcels fall that the rope is soon full, of all kinds", () => {
    game.loadState(start);
    let mostAtOnce = 0;
    const seen = new Set<number>();
    playUntil(game, () => hatchIsNear(game), () => {
      collect();
      mostAtOnce = Math.max(mostAtOnce, fallingParcels(game).length);
      for (const kind of towedKinds(game)) seen.add(kind);
    });
    expect(mostAtOnce).toBeGreaterThanOrEqual(3);
    expect(towed(game)).toBeGreaterThanOrEqual(7);
    expect(seen.size).toBe(4);
  });

  test("puts everything it delivers in the pile", () => {
    game.loadState(hatchComes);
    let delivered = 0;
    playUntil(game, () => game.u16("probeJourneyCount") === 1, () => {
      const before = game.u16("probeDeliveredCount");
      collect();
      delivered += Math.max(0, game.u16("probeDeliveredCount") - before);
    });
    expect(delivered).toBeGreaterThan(16);
    expect(game.u16("probePileCount")).toBe(delivered);
  });
});
