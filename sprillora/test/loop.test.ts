import { expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { LAP, waitFor } from "./audience.ts";
import { Console } from "./console.ts";

const TEN_MINUTES = 10 * 60 * 60;

test("after ten minutes, a lap still looks exactly like the first full one", async () => {
  const show = await Console.switchOn(await buildRom());
  const pictures = () => {
    const hashes: number[] = [];
    for (let i = 0; i < LAP / 32; i++) {
      show.play(32);
      hashes.push(show.host.framebufferHash());
    }
    return hashes;
  };
  waitFor(show, 1);
  show.play(LAP);
  const secondLap = pictures();
  show.play((Math.ceil(TEN_MINUTES / LAP) - 2) * LAP);

  expect(show.u16("probeClock")).toBe(1);
  expect(pictures()).toEqual(secondLap);
  expect(new Set(secondLap).size).toBeGreaterThan(100);
  expect(show.u16("probeLateFrames")).toBe(0);
});
