import { beforeAll, describe, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { looseParcels, playUntil, steer, towed, whereToCollect, withoutHatches, withoutPowerUps, withoutRocks } from "./play.ts";

const FULL = 8;
const FRAMES_IN_THE_AIR = 500;

describe("loose cargo, when the rope is full", () => {
  let game: Console;
  let justKnockedOff: Uint8Array;
  beforeAll(async () => {
    game = await Console.switchOn(await buildRom((source) => withoutPowerUps(withoutHatches(withoutRocks(source)))));
    game.leaveTitleScreen();
    playUntil(game, () => towed(game) === FULL && looseParcels(game).length === 1, () =>
      game.play(1, steer(game.s16("probePlayerX"), whereToCollect(game))),
    );
    justKnockedOff = game.saveState();
  });

  function followFirstParcel(goal: (parcelX: number) => number) {
    game.loadState(justKnockedOff);
    let [frames, bounces, wasRising] = [0, 0, true];
    let [last] = looseParcels(game);
    while (frames < FRAMES_IN_THE_AIR) {
      game.play(1, steer(game.s16("probePlayerX"), goal(last.x)));
      const next = looseParcels(game).find(({ x, y }) => Math.hypot(x - last.x, y - last.y) < 6);
      if (!next) break;
      const isRising = next.y < last.y;
      if (isRising && !wasRising) bounces++;
      wasRising = isRising;
      last = next;
      frames++;
    }
    return { frames, bounces };
  }

  test("bounces back up when you fly under it, and isn't tied on", () => {
    const { frames, bounces } = followFirstParcel((parcelX) => parcelX);
    expect(bounces).toBeGreaterThan(1);
    expect(frames).toBe(FRAMES_IN_THE_AIR);
    expect(game.u16("probeSavedCount")).toBe(0);
    expect(towed(game)).toBe(FULL);
  });

  test("is gone if you let it fall", () => {
    const { frames } = followFirstParcel((parcelX) => (parcelX > 160 ? 40 : 280));
    expect(frames).toBeLessThan(FRAMES_IN_THE_AIR);
  });
});
