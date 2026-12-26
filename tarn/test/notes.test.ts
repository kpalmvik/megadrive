import { beforeAll, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { decibels, Ear, isInScale } from "./ear.ts";
import { Rower } from "./rower.ts";

const right = { right: true };
const QUIET_OTHER = (source: string) => source.replace(/#define THEIR_VOLUME \d+/, "#define THEIR_VOLUME 127");
const HIGHEST_OF_YOURS = 65;

let alone: Awaited<ReturnType<typeof buildRom>>;
let together: Awaited<ReturnType<typeof buildRom>>;

beforeAll(async () => {
  alone = await buildRom(QUIET_OTHER);
  together = await buildRom();
});

async function listener(game: typeof alone) {
  const rower = new Rower(await Console.switchOn(game));
  return { rower, ear: new Ear(rower.console) };
}

test("every stroke sounds a note from the same scale, whichever way you row", async () => {
  const { rower, ear } = await listener(alone);
  const notes: number[] = [];
  for (const buttons of [right, right, right, { a: true }, right, { left: true }]) {
    rower.stroke(buttons, 0.3);
    const { note, strength } = ear.loudestNote(ear.listen(0.7));
    expect(decibels(strength)).toBeGreaterThan(-45);
    notes.push(note);
    rower.wait(9);
  }
  expect(notes.filter((note) => !isInScale(note))).toEqual([]);
  expect(new Set(notes).size).toBeGreaterThan(2);
});

test("a note rings for seconds, fades all the way and leaves silence", async () => {
  const { rower, ear } = await listener(alone);
  rower.stroke(right, 0.3);
  const first = ear.loudestNote(ear.listen(0.5));
  const levelAfter = (seconds: number) => {
    rower.wait(seconds);
    return decibels(ear.strength(ear.listen(0.5), 440 * 2 ** ((first.note - 69) / 12)), first.strength);
  };
  const [atThree, atSix, atFourteen] = [levelAfter(2), levelAfter(2.5), levelAfter(7.5)];
  expect(atThree).toBeGreaterThan(-25);
  expect(atSix).toBeLessThan(atThree - 5);
  expect(atFourteen).toBeLessThan(-50);
});

test("a hurried stroke is weaker than a rested one", async () => {
  const { rower, ear } = await listener(alone);
  rower.stroke(right, 0.2);
  const rested = ear.loudestNote(ear.listen(0.4)).strength;
  rower.wait(12);
  for (let i = 0; i < 4; i++) rower.stroke(right, 0.5);
  rower.stroke(right, 0.2);
  expect(decibels(ear.loudestNote(ear.listen(0.4)).strength, rested)).toBeLessThan(-4);
});

test("the light has notes of its own, higher and further away, and only when you rest", async () => {
  const { rower, ear } = await listener(together);
  const highest = (seconds: number) => ear.loudestNote(ear.listen(seconds), HIGHEST_OF_YOURS + 1, 80);
  for (let i = 0; i < 4; i++) rower.stroke(right, 2);
  rower.stroke(right, 0.3);
  const yours = ear.loudestNote(ear.listen(0.5));
  const whileRowing = highest(0.5);
  rower.wait(0.7);
  let theirs = highest(1);
  for (let i = 0; i < 6; i++) {
    const heard = highest(1);
    if (heard.strength > theirs.strength) theirs = heard;
  }
  expect(isInScale(theirs.note)).toBe(true);
  expect(theirs.strength).toBeGreaterThan(whileRowing.strength * 2);
  expect(decibels(theirs.strength, yours.strength)).toBeLessThan(-3);
  expect(decibels(theirs.strength, yours.strength)).toBeGreaterThan(-30);
});
