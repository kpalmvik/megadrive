import { expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { Rower } from "./rower.ts";

const SCROLL_TABLE = 0xf000;

/** How far a layer at the top of the picture has been pushed sideways. Plane A is the bank, and B the mist. */
function shifts({ console }: Rower) {
  const table = console.videoMemory("video_ram", SCROLL_TABLE, 4);
  return { bank: table.readInt16LE(0), mist: table.readInt16LE(2) };
}

test("the mist passes with the shore when you row, even if you hurry", async () => {
  const rower = new Rower(await Console.switchOn(await buildRom()));
  for (let i = 0; i < 4; i++) rower.stroke({ right: true }, 1);
  const before = shifts(rower);
  for (let i = 0; i < 10; i++) rower.stroke({ right: true }, 1);
  const after = shifts(rower);
  const [bank, mist] = [after.bank - before.bank, after.mist - before.mist];
  expect(bank).toBeLessThan(-20);
  expect(mist / bank).toBeGreaterThan(0.8);
});
