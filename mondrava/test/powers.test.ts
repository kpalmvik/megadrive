import { beforeAll, describe, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { rocksInField } from "./pilot.ts";
import { BLUE, CLIMAX_STARTS, fallingParcels, GREEN, hasPower, hatchIsNear, looseParcels, lost, playUntil, powerEnd, RED, steer, towed, towedKinds, whereToCollect, whereToGo, withoutHatches, withoutRocks, withRopeOf, YELLOW } from "./play.ts";

const [LEFT, MIDDLE, RIGHT] = [44, 160, 268];
const COLOURS = [RED, BLUE, YELLOW, GREEN];
const FULL = 8;
const [SHIP_REACH, SHIP_WIDTH] = [12, 16];
const flyTo = (game: Console, x: number) => game.play(1, steer(game.s16("probePlayerX"), x));
const collect = (game: Console) => flyTo(game, whereToCollect(game));
const sweep = (game: Console) => flyTo(game, game.u32("probeFrame") % 200 < 100 ? LEFT : RIGHT);
const isFieldOver = (game: Console) => game.u16("probeMusicTime") >= CLIMAX_STARTS;

async function start(wait: number, ...edits: ((source: string) => string)[]) {
  const game = await Console.switchOn(await buildRom((source) => edits.reduce((edited, edit) => edit(edited), source)));
  game.leaveTitleScreen(wait);
  game.play(30);
  return game;
}

describe("three parcels of the same colour in a row", () => {
  const areThreeInARow = (kinds: number[], colour: number) => kinds.some((_, i) => [0, 1, 2].every((next) => kinds[i + next] === colour));

  test.each([
    { name: "hatches that empty it", edits: [withoutRocks, withRopeOf([BLUE, RED, RED, RED, YELLOW, GREEN, GREEN, GREEN])] },
    { name: "rocks that cut the rope", edits: [withoutHatches, withRopeOf([RED, GREEN, GREEN, GREEN, RED, YELLOW, YELLOW, YELLOW])] },
  ])("give a power wherever they hang, and only until there are fewer left, with $name", async ({ edits }) => {
    const game = await start(103, ...edits);
    const changes = { gained: 0, lost: 0 };
    let before: number[] = [];
    let had = COLOURS.map(() => false);
    playUntil(game, () => isFieldOver(game), () => {
      collect(game);
      const kinds = towedKinds(game);
      const has = COLOURS.map((colour) => hasPower(game, colour));
      if (kinds.join() === before.join()) expect(has).toEqual(COLOURS.map((colour) => areThreeInARow(kinds, colour)));
      changes.gained += has.filter((now, i) => now && !had[i]).length;
      changes.lost += has.filter((now, i) => !now && had[i]).length;
      [before, had] = [kinds, has];
    });
    expect(changes.gained).toBeGreaterThan(0);
    expect(changes.lost).toBeGreaterThan(0);
  });

  test("give two powers at once when there are two different threes", async () => {
    const game = await start(103, withoutRocks, withoutHatches, withRopeOf([RED, RED, RED, YELLOW, BLUE, BLUE, BLUE, GREEN]));
    playUntil(game, () => towed(game) === FULL, () => collect(game));
    game.play(1);
    expect(COLOURS.filter((colour) => hasPower(game, colour))).toEqual([RED, BLUE]);
  });
});

describe("three blue", () => {
  test.each([101, 107])("crack every rock that reaches the ship, but the splinters can cut the rope, after %i frames on the title screen", async (wait) => {
    const game = await start(wait, withoutHatches, withRopeOf([BLUE, BLUE, BLUE, RED, GREEN, RED, GREEN, RED]));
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
  async function sweepOnFire(wait: number, kinds: number[]) {
    const kept: { count: number; burning: number }[] = [];
    const game = await start(wait, withoutHatches, withRopeOf(kinds));
    playUntil(game, () => isFieldOver(game), () => {
      const [burning, hits] = [powerEnd(game, RED), game.u16("probeHitCount")];
      if (burning > 0) sweep(game);
      else collect(game);
      if (burning > 0 && game.u16("probeHitCount") > hits) kept.push({ count: towed(game), burning });
    });
    expect(game.u16("probeBounceCount")).toBeGreaterThan(0);
    return kept;
  }

  test("burn from the ship to the last of them, and only what hangs below can be cut off", async () => {
    const kept = await sweepOnFire(107, [BLUE, RED, RED, RED, GREEN, YELLOW, GREEN, YELLOW]);
    expect(kept.filter(({ count, burning }) => count > 0 && count < burning)).toEqual([]);
    expect(kept.filter(({ count, burning }) => count >= burning).length).toBeGreaterThan(0);
  });

  test.each([101, 107])("don't protect the ship, after %i frames on the title screen", async (wait) => {
    const kept = await sweepOnFire(wait, [RED, RED, RED, RED, RED, RED, RED, RED]);
    expect(kept.length).toBeGreaterThan(0);
    expect(kept.every(({ count }) => count === 0)).toBe(true);
  });
});

describe("three green", () => {
  const MAGNET_RANGE = 96;
  let game: Console;
  beforeAll(async () => {
    game = await start(103, withoutRocks, withoutHatches, withRopeOf([GREEN, GREEN, GREEN, RED, YELLOW, BLUE, RED, YELLOW]));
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
    game = await start(103, withoutHatches, withRopeOf([GREEN, GREEN, GREEN, RED, YELLOW, BLUE, RED, YELLOW]));
    const keepAway = ({ x }: { x: number }) => flyTo(game, x > MIDDLE ? x - 50 : x + 50);
    playUntil(game, () => isFieldOver(game), () => {
      const before = looseParcels(game);
      const [wasPulling, wasFull, lostBefore, frame] = [hasPower(game, GREEN), towed(game) === FULL, lost(game), game.u32("probeFrame")];
      if (wasPulling && before.length > 0) keepAway(before[0]);
      else collect(game);
      const now = looseParcels(game);
      const isSamePlace = game.u32("probeFrame") > frame && lost(game) === lostBefore && now.length === before.length;
      if (!wasPulling || !hasPower(game, GREEN) || wasFull !== (towed(game) === FULL) || !isSamePlace) return;
      now.forEach(({ x, speedX }, i) => {
        const distance = game.s16("probePlayerX") - before[i].x;
        if (Math.abs(distance) > 25 && Math.abs(distance) < MAGNET_RANGE - 5) pulls[wasFull ? "full" : "withRoom"].push((x - before[i].x - speedX) * Math.sign(distance));
      });
    });
    const median = (numbers: number[]) => numbers.sort((a, b) => a - b)[numbers.length >> 1];
    expect(Math.min(pulls.withRoom.length, pulls.full.length)).toBeGreaterThan(20);
    expect(median(pulls.withRoom)).toBeCloseTo(1, 1);
    expect(median(pulls.full)).toBeCloseTo(0, 1);
  });
});

describe("three yellow", () => {
  let game: Console;
  let ready: Uint8Array;
  beforeAll(async () => {
    game = await start(103, withoutRocks, withRopeOf([YELLOW, YELLOW, YELLOW, RED, BLUE, GREEN, RED, BLUE]));
    playUntil(game, () => hasPower(game, YELLOW) && game.u32("probeFrame") > 700, () => collect(game));
    ready = game.saveState();
  });

  const called = () => game.u16("probeCalledHatchCount");

  test.each(["a", "b", "c"] as const)("call a hatch on the other side of the screen with %s", (button) => {
    for (const x of [LEFT, RIGHT]) {
      game.loadState(ready);
      playUntil(game, () => Math.abs(game.s16("probePlayerX") - x) < 2, () => flyTo(game, x));
      expect(hatchIsNear(game)).toBe(false);
      game.play(2, { [button]: true });
      expect(hatchIsNear(game)).toBe(true);
      expect(whereToGo(game) > MIDDLE).toBe(x < MIDDLE);
    }
  });

  test("are used up when the hatch has taken them", () => {
    game.loadState(ready);
    game.play(2, { a: true });
    playUntil(game, () => !hatchIsNear(game), () => flyTo(game, whereToGo(game)));
    expect(game.u16("probeDeliveredCount")).toBeGreaterThanOrEqual(3);
    expect(hasPower(game, YELLOW)).toBe(false);
  });

  test("call one hatch at a time, and only when you press again", () => {
    game.loadState(ready);
    const before = called();
    game.play(2, { a: true });
    game.play(20);
    game.play(2, { a: true });
    expect(called()).toBe(before + 1);
    game.play(400, { a: true });
    expect(called()).toBe(before + 1);
  });

  test("do nothing when there are only two", () => {
    game.loadState(ready);
    game.play(2, { a: true });
    playUntil(game, () => !hatchIsNear(game), () => flyTo(game, whereToGo(game)));
    const before = called();
    playUntil(game, () => towed(game) === 2, () => collect(game));
    game.play(2);
    game.play(2, { a: true });
    expect(called()).toBe(before);
  });

  test("never call one that's in the way of the platform", () => {
    game.loadState(ready);
    let isPressed = false;
    playUntil(game, () => game.u16("probeIsHandover") === 1, () => {
      isPressed = !isPressed;
      const isLate = game.u16("probeMusicTime") > CLIMAX_STARTS - 5 * 96;
      game.play(1, { ...steer(game.s16("probePlayerX"), whereToCollect(game)), a: isLate && isPressed });
      if (game.u16("probeMusicTime") > CLIMAX_STARTS - 100) expect(hatchIsNear(game)).toBe(false);
    });
    expect(hasPower(game, YELLOW)).toBe(true);
  });
});
