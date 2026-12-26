import { expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { LAP, waitFor } from "./audience.ts";
import { Console } from "./console.ts";

const RIPPLE = 256;

test("the dark sky after the title is the same as the one before it", async () => {
  const show = await Console.switchOn(await buildRom());
  waitFor(show, LAP - 1);
  waitFor(show, 20);
  const before = show.host.framebufferHash();
  show.play(3 * RIPPLE);
  expect(show.host.framebufferHash()).toBe(before);
});
