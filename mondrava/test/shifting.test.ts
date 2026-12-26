import { beforeAll, describe, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { LEFTMOST_X, RIGHTMOST_X, type Rock, rocksInField } from "./pilot.ts";
import { CLIMAX_STARTS, playUntil, rocksOnScreen, steer } from "./play.ts";

const SHIP_Y_WITH_A_FULL_ROPE = 112;
const FRAMES_TO_SEE_IT_COMING = 44;
const NORMAL_SPEED = 2;

const isClimax = (game: Console) => game.u16("probeMusicTime") >= CLIMAX_STARTS;
const parkAt = (game: Console, x: number) => game.play(1, steer(game.s16("probePlayerX"), x));

describe("the shifting rocks", () => {
  let game: Console;
  let start: Uint8Array;
  beforeAll(async () => {
    game = await Console.switchOn(await buildRom());
    game.leaveTitleScreen(103);
    game.play(30);
    playUntil(game, () => rocksOnScreen(game) > 0, () => game.play(1));
    start = game.saveState();
  });

  test("move differently, but each one keeps its speed and direction", () => {
    game.loadState(start);
    const seen: Rock[] = [];
    let before: Rock[] = [];
    playUntil(game, () => isClimax(game), () => {
      parkAt(game, 160);
      const now = rocksInField(game);
      for (const rock of now) {
        const earlier = before.find(({ slot }) => slot === rock.slot);
        if (!earlier || rock.y < earlier.y) {
          seen.push(rock);
          continue;
        }
        expect([rock.speedX, rock.speedY]).toEqual([earlier.speedX, earlier.speedY]);
        const isFrozen = rock.x === earlier.x && rock.y === earlier.y;
        if (isFrozen) continue;
        expect(Math.abs(rock.x - earlier.x - rock.speedX)).toBeLessThan(1);
        expect(Math.abs(rock.y - earlier.y - rock.speedY)).toBeLessThan(1);
      }
      before = now;
    });
    const share = (matches: (rock: Rock) => boolean) => seen.filter(matches).length / seen.length;
    expect(seen.length).toBeGreaterThan(40);
    expect(share(({ speedY }) => speedY < NORMAL_SPEED - 0.1)).toBeGreaterThan(0.2);
    expect(share(({ speedY }) => speedY > NORMAL_SPEED + 0.1)).toBeGreaterThan(0.2);
    expect(share(({ speedX }) => speedX < -0.25)).toBeGreaterThan(0.2);
    expect(share(({ speedX }) => speedX > 0.25)).toBeGreaterThan(0.2);
    const framesInSight = seen.map(({ speedY }) => SHIP_Y_WITH_A_FULL_ROPE / speedY);
    expect(Math.min(...framesInSight)).toBeGreaterThanOrEqual(FRAMES_TO_SEE_IT_COMING);
  });

  test.each([LEFTMOST_X, 80, 160, 240, RIGHTMOST_X])("hit a ship that sits still at x = %i, and are gone at the climax", (x) => {
    game.loadState(start);
    const before = game.u16("probeHitCount");
    playUntil(game, () => isClimax(game), () => parkAt(game, x));
    expect(game.u16("probeHitCount") - before).toBeGreaterThanOrEqual(20);
    expect(rocksOnScreen(game)).toBe(0);
  });
});
