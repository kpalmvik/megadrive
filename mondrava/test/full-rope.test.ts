import { beforeAll, describe, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { looseParcels, playUntil, steer, towed, whereToCollect, withoutHatches, withoutPowers, withoutRocks } from "./play.ts";

const FULL = 8;
const FRAMES_UNTIL_GONE = 150;

describe("the parcel that a ninth one pushes out", () => {
  let game: Console;
  let justKnockedOff: Uint8Array;
  beforeAll(async () => {
    game = await Console.switchOn(await buildRom((source) => withoutPowers(withoutHatches(withoutRocks(source)))));
    game.leaveTitleScreen();
    playUntil(game, () => towed(game) === FULL && looseParcels(game).length === 1, () =>
      game.play(1, steer(game.s16("probePlayerX"), whereToCollect(game))),
    );
    justKnockedOff = game.saveState();
  });

  const loose = () => looseParcels(game).length;

  test.each([
    { how: "fly under it", offset: 0 },
    { how: "get out of its way", offset: 100 },
  ])("falls past the full rope and is gone, even if you $how", ({ offset }) => {
    game.loadState(justKnockedOff);
    let x = looseParcels(game)[0].x;
    for (let frame = 0; frame < FRAMES_UNTIL_GONE && loose() > 0; frame++) {
      x = looseParcels(game)[0].x;
      game.play(1, steer(game.s16("probePlayerX"), x > 160 ? x - offset : x + offset));
    }
    expect(loose()).toBe(0);
    expect(game.u16("probeSavedCount")).toBe(0);
    expect(towed(game)).toBe(FULL);
  });
});
