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

test("the mist slides the other way when you turn around, even if you hurry", async () => {
  const game = await buildRom((source) => source.replace(/#define START_X \d+/, "#define START_X 800"));
  for (const buttons of [{ left: true }, { right: true }]) {
    const rower = new Rower(await Console.switchOn(game));
    const before = shifts(rower);
    for (let i = 0; i < 16; i++) rower.stroke(buttons, 0.5);
    const after = shifts(rower);
    const [bank, mist] = [after.bank - before.bank, after.mist - before.mist];
    expect(Math.sign(bank)).toBe(buttons.left ? 1 : -1);
    expect(mist / bank).toBeGreaterThan(0.5);
  }
});
