import { beforeAll, describe, expect, test } from "vitest";
import type { Console } from "./console.ts";
import { Pilot } from "./pilot.ts";
import { BLUE, CLIMAX_STARTS, collect, fallingParcels, flyTo, FULL, GREEN, hasPower, hatchIsNear, isFieldOver, LEFT, looseParcels, lost, MIDDLE, playUntil, RED, RIGHT, startWith, towed, whereToCollect, whereToGo, withManyCalledHatches, withoutHatches, withoutRocks, withRopeOf, YELLOW } from "./play.ts";

const SHIP_WIDTH = 16;

describe("three green", () => {
  const MAGNET_RANGE = 96;
  let game: Console;
  beforeAll(async () => {
    game = await startWith(103, withoutRocks, withoutHatches, withRopeOf([GREEN, GREEN, GREEN, RED, YELLOW, BLUE, RED, YELLOW]));
    playUntil(game, () => hasPower(game, GREEN), () => collect(game));
  });

  test("pull parcels closer, but never all the way to the ship", () => {
    const comesCloser: number[] = [];
    let before = fallingParcels(game);
    for (let frame = 0; frame < 1500; frame++) {
      flyTo(game, MIDDLE);
      const shipX = game.s16("probePlayerX");
      const now = fallingParcels(game);
      for (const { x, y } of before) {
        const next = now.find((parcel) => parcel.y === y + 2 && Math.abs(parcel.x - x) <= 1);
        if (!next || shipX !== MIDDLE) continue;
        const [was, is] = [Math.abs(x - shipX), Math.abs(next.x - shipX)];
        if (was > MAGNET_RANGE) expect(is).toBe(was);
        if (is < was) {
          comesCloser.push(was - is);
          expect(is).toBeGreaterThanOrEqual(SHIP_WIDTH);
        }
      }
      before = now;
    }
    expect(comesCloser.length).toBeGreaterThan(100);
  });

  test("pull loose cargo closer, but only when there's room for it", async () => {
    const pulls = { withRoom: [] as number[], full: [] as number[] };
    for (const { wait, edits } of [{ wait: 101, edits: [] }, { wait: 105, edits: [] }, { wait: 107, edits: [] }, { wait: 103, edits: [withoutRocks] }]) {
      game = await startWith(wait, ...edits, withoutHatches, withRopeOf([GREEN, GREEN, GREEN, RED, YELLOW, BLUE, RED, YELLOW]));
      const pilot = new Pilot(game, { protectsRope: false });
      const keepAway = ({ x }: { x: number }) => flyTo(game, x > MIDDLE ? x - 50 : x + 50);
      playUntil(game, () => isFieldOver(game), () => {
        const before = looseParcels(game);
        const [wasPulling, wasFull, lostBefore, frame] = [hasPower(game, GREEN), towed(game) === FULL, lost(game), game.u32("probeFrame")];
        if (wasPulling && before.length > 0) keepAway(before[0]);
        else pilot.fly(whereToCollect(game));
        const now = looseParcels(game);
        const isSamePlace = game.u32("probeFrame") > frame && lost(game) === lostBefore && now.length === before.length;
        if (!wasPulling || !hasPower(game, GREEN) || wasFull !== (towed(game) === FULL) || !isSamePlace) return;
        now.forEach(({ x, speedX }, i) => {
          const distance = game.s16("probePlayerX") - before[i].x;
          if (Math.abs(distance) > 25 && Math.abs(distance) < MAGNET_RANGE - 5) pulls[wasFull ? "full" : "withRoom"].push((x - before[i].x - speedX) * Math.sign(distance));
        });
      });
    }
    const median = (numbers: number[]) => numbers.sort((a, b) => a - b)[numbers.length >> 1];
    expect(Math.min(pulls.withRoom.length, pulls.full.length)).toBeGreaterThan(20);
    expect(median(pulls.withRoom)).toBeCloseTo(1, 1);
    expect(median(pulls.full)).toBeCloseTo(0, 1);
  });
});

describe("three yellow", () => {
  const YELLOW_FIRST = [YELLOW, YELLOW, YELLOW, RED, BLUE, GREEN, RED, BLUE];
  const called = (game: Console) => game.u16("probeCalledHatchCount");
  let game: Console;
  let start: Uint8Array;
  beforeAll(async () => {
    game = await startWith(103, withoutRocks, withoutHatches, withRopeOf(YELLOW_FIRST));
    start = game.saveState();
  });

  test.each([LEFT, RIGHT])("bring a hatch to the other side of the screen when the ship is at x = %i", (x) => {
    game.loadState(start);
    playUntil(game, () => towed(game) === 2, () => collect(game));
    playUntil(game, () => called(game) === 1, () => flyTo(game, towed(game) < 3 ? whereToCollect(game) : x));
    const shipX = game.s16("probePlayerX");
    expect(hatchIsNear(game)).toBe(true);
    expect(whereToGo(game) > MIDDLE).toBe(shipX < MIDDLE);
  });

  test("are used up when the hatch has taken them, and the next three bring another", () => {
    game.loadState(start);
    playUntil(game, () => called(game) === 1, () => collect(game));
    playUntil(game, () => !hatchIsNear(game), () => flyTo(game, whereToGo(game)));
    expect(game.u16("probeDeliveredCount")).toBeGreaterThanOrEqual(3);
    game.play(1);
    expect(hasPower(game, YELLOW)).toBe(false);
    playUntil(game, () => called(game) === 2, () => collect(game));
  });

  test("only bring one, even if you hold on to them", () => {
    game.loadState(start);
    playUntil(game, () => called(game) === 1, () => collect(game));
    playUntil(game, () => !hatchIsNear(game), () => flyTo(game, whereToGo(game) > MIDDLE ? LEFT : RIGHT));
    for (let frame = 0; frame < 300 && hasPower(game, YELLOW); frame++) {
      game.play(1);
      expect(called(game)).toBe(1);
    }
  });

  test("never bring one that's in the way of the platform", async () => {
    const late = await startWith(103, withoutRocks, withManyCalledHatches, withRopeOf([YELLOW, YELLOW, YELLOW, YELLOW, YELLOW, YELLOW, YELLOW, YELLOW]));
    playUntil(late, () => late.u16("probeIsHandover") === 1, () => {
      const isLate = late.u16("probeMusicTime") > CLIMAX_STARTS - 5 * 96;
      const before = called(late);
      flyTo(late, whereToCollect(late));
      if (isLate) expect(called(late)).toBe(before);
      if (late.u16("probeMusicTime") > CLIMAX_STARTS - 100) expect(hatchIsNear(late)).toBe(false);
    });
    expect(called(late)).toBeGreaterThan(3);
  });
});
