import { beforeAll, describe, expect, test } from "vitest";
import type { Console } from "./console.ts";
import { BLUE, collect, flyTo, FULL, GREEN, hatchIsNear, MIDDLE, playUntil, RED, startWith, towed, whereToGo, withoutPowers, withoutRocks, withRopeOf, YELLOW } from "./play.ts";

const score = (game: Console) => game.u16("probeScore");
const pointsFor = (parcels: number) => (parcels * (parcels + 1)) / 2;
const SCREEN_WIDTH = 320;

function pointsShown(game: Console) {
  const [spriteCount, spriteBytes, threeTilesWide, bottomOfScreen] = [80, 8, 0b1000, 128 + 224];
  const sprites = game.read("vdpSpriteCache", spriteCount * spriteBytes);
  return Array.from({ length: spriteCount }, (_, i) => i * spriteBytes).filter((at) => sprites.readUInt8(at + 2) === threeTilesWide && sprites.readUInt16BE(at) < bottomOfScreen).length;
}

describe("the score", () => {
  let game: Console;
  let hatchComes: Uint8Array;
  beforeAll(async () => {
    game = await startWith(103, withoutRocks, withoutPowers, withRopeOf([RED, BLUE, YELLOW, GREEN, RED, BLUE, YELLOW, GREEN]));
    playUntil(game, () => hatchIsNear(game), () => collect(game));
    expect(towed(game)).toBe(FULL);
    hatchComes = game.saveState();
  });

  function deliver(goal: () => number) {
    let delivered = 0;
    playUntil(game, () => !hatchIsNear(game), () => {
      flyTo(game, goal());
      delivered = Math.max(delivered, game.u16("probeDeliveredCount"));
    });
    return delivered;
  }

  const cornerPixels = () => {
    const pixels = game.pixels();
    return Array.from({ length: 8 * 12 * 8 }, (_, i) => ((12 + Math.floor(i / 96)) * SCREEN_WIDTH + 12 + (i % 96)) * 4).map((at) => [...pixels.slice(at, at + 3)]);
  };
  const isShownIn = (matches: (color: number[]) => boolean) => cornerPixels().filter(matches).length > 20;
  const isWhite = () => isShownIn(([red, green, blue]) => red > 200 && green > 200 && blue > 200);
  const isYellow = () => isShownIn(([red, green, blue]) => red > 200 && green > 150 && blue < 100);

  test("is in the corner with the goal from the start, and turns yellow when you reach it", () => {
    game.loadState(hatchComes);
    expect([isWhite(), isYellow()]).toEqual([true, false]);
    deliver(() => whereToGo(game));
    expect(score(game)).toBeGreaterThanOrEqual(game.u16("probeGoal"));
    playUntil(game, () => game.s16("probeHatchY") > 230, () => flyTo(game, MIDDLE));
    game.play(90);
    expect([isWhite(), isYellow()]).toEqual([false, true]);
  });

  test("is in front of the rocks", () => {
    const [spriteCount, spriteBytes, oneTileHighAndFourWide, rockSize] = [80, 8, 0b1100, 0b0101];
    const sprites = game.read("vdpSpriteCache", spriteCount * spriteBytes);
    const ofSize = (size: number) => Array.from({ length: spriteCount }, (_, i) => i).filter((i) => sprites.readUInt8(i * spriteBytes + 2) === size);
    expect(Math.max(...ofSize(oneTileHighAndFourWide))).toBeLessThan(Math.min(...ofSize(rockSize)));
  });

  test("stays at nothing when you fly past the hatch", () => {
    game.loadState(hatchComes);
    expect(deliver(() => MIDDLE)).toBe(0);
    expect(score(game)).toBe(0);
  });

  test("counts each parcel in a delivery as worth more than the one before", () => {
    game.loadState(hatchComes);
    const delivered = deliver(() => whereToGo(game));
    expect(delivered).toBeGreaterThanOrEqual(FULL);
    expect(score(game)).toBe(pointsFor(delivered));
  });

  test("shows the points of each parcel as they rise from the hatch, and then takes them away", () => {
    game.loadState(hatchComes);
    let mostShown = 0;
    playUntil(game, () => !hatchIsNear(game), () => {
      flyTo(game, whereToGo(game));
      mostShown = Math.max(mostShown, pointsShown(game));
    });
    expect(mostShown).toBeGreaterThan(1);
    game.play(90);
    expect(pointsShown(game)).toBe(0);
  });

  test("starts over with the smallest points at the next hatch, and keeps what you have", () => {
    game.loadState(hatchComes);
    const first = deliver(() => whereToGo(game));
    expect(first).toBeGreaterThan(0);
    expect(score(game)).toBe(pointsFor(first));
    playUntil(game, () => hatchIsNear(game), () => collect(game));
    const second = deliver(() => whereToGo(game));
    expect(second).toBeGreaterThan(0);
    expect(score(game)).toBe(pointsFor(first) + pointsFor(second));
  });

  test("goes up at the platform too", () => {
    game.loadState(hatchComes);
    deliver(() => MIDDLE);
    playUntil(game, () => hatchIsNear(game), () => collect(game));
    deliver(() => MIDDLE);
    playUntil(game, () => game.u16("probeIsHandover") === 1, () => collect(game));
    expect(score(game)).toBe(0);
    let delivered = 0;
    playUntil(game, () => game.s16("probeHatchY") > 216, () => {
      flyTo(game, whereToGo(game));
      delivered = Math.max(delivered, game.u16("probeDeliveredCount"));
    });
    expect(delivered).toBeGreaterThan(5);
    expect(score(game)).toBe(pointsFor(delivered));
  });
});
