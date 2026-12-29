import { beforeAll, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { decibels, Ear, loudness } from "./ear.ts";
import { left, right, Rower } from "./rower.ts";

const [D2, F2] = [38, 41];
const [A4, C5, D5] = [69, 72, 74];
let game: Awaited<ReturnType<typeof buildRom>>;

beforeAll(async () => {
  game = await buildRom((source) => source.replace("modu(vtimer, TUNES)", "0").replace("#define FIRST_HARMONY 0", "#define FIRST_HARMONY 12"));
});

async function listener() {
  const rower = new Rower(await Console.switchOn(game));
  rower.console.play(300, left);
  const ear = new Ear(rower.console);
  /** Follows the oars all the way, and returns what the beginning of the pull sounded like. */
  const stroke = () => {
    const heard = ear.listen(0.6, right);
    rower.follow();
    return heard;
  };
  return { rower, ear, stroke };
}
const tuneNote = (ear: Ear, sound: Float64Array) => ear.loudestNote(sound, 57, 80).note;

test("each stroke plays the next note of the tune, over a deep one", async () => {
  const { ear, stroke } = await listener();
  const heard = [stroke(), stroke(), stroke()];
  expect(heard.map((sound) => tuneNote(ear, sound))).toEqual([A4, C5, D5]);
  expect(decibels(ear.note(heard[0], F2), ear.note(heard[0], A4))).toBeGreaterThan(-25);
});

test("the last note makes room when the next one begins", async () => {
  const { ear, stroke } = await listener();
  stroke();
  const before = ear.note(stroke(), C5);
  ear.listen(0.6, right);
  expect(decibels(ear.note(ear.listen(0.4, right), C5), before)).toBeLessThan(-15);
});

test("when the oars have been still for a while, the music comes home, and then the tune starts over", async () => {
  const { rower, ear, stroke } = await listener();
  stroke();
  stroke();
  rower.wait(2.5);
  const waiting = ear.note(ear.listen(0.4), D2);
  rower.wait(0.3);
  expect(decibels(ear.note(ear.listen(0.6), D2), waiting)).toBeGreaterThan(15);
  expect(tuneNote(ear, stroke())).toBe(A4);
});

test("the deep note is let go before it gets so weak that it turns into a buzz", async () => {
  const { rower, ear } = await listener();
  const first = ear.note(ear.listen(0.5, right), F2);
  while (rower.console.u16("probeOars") < 256) rower.console.play(1, right);
  while (rower.console.u16("probeOars") > 20) rower.console.play(1, left);
  expect(decibels(ear.note(ear.listen(0.3, left), F2), first)).toBeLessThan(-35);
});

test("the tune goes on undisturbed when something wakes up", async () => {
  const { rower, ear, stroke } = await listener();
  const heard = Array.from({ length: 8 }, () => tuneNote(ear, stroke()));
  expect(rower.console.u16("probeAwake")).toBeGreaterThan(0);
  expect(heard).toEqual([A4, C5, D5, C5, A4, 67, 64, 62]);
});

test("a hurried little stroke repeats the note instead of rushing through the tune", async () => {
  const { ear, stroke } = await listener();
  stroke();
  stroke();
  for (let i = 0; i < 4; i++) {
    ear.listen(0.25, right);
    ear.listen(0.25, left);
  }
  expect([C5, D5]).toContain(tuneNote(ear, ear.listen(0.5, right)));
});

test("what you play rings for seconds, fades all the way and leaves only the water", async () => {
  const { rower, ear } = await listener();
  const first = ear.note(ear.listen(0.5, right), A4);
  rower.wait(2);
  expect(decibels(ear.note(ear.listen(0.5), A4), first)).toBeGreaterThan(-25);
  rower.wait(9);
  const [lapping, home] = [ear.listen(0.5), 57];
  expect(decibels(ear.note(lapping, A4), first)).toBeLessThan(-40);
  expect(decibels(ear.note(lapping, home), first)).toBeLessThan(-40);
  expect(decibels(loudness(lapping))).toBeLessThan(-40);
});

test("the moment you first press decides which tune you get, and you keep it all evening", async () => {
  const any = await buildRom();
  const tunesAfter = async (frames: number) => {
    const { console } = new Rower(await Console.switchOn(any));
    console.play(frames);
    const tune = () => {
      console.play(120, left);
      console.play(10, right);
      return console.u16("probeTune");
    };
    const first = tune();
    console.play(600);
    return [first, tune()];
  };
  const evenings = await Promise.all([0, 1, 2, 3].map(tunesAfter));
  expect(new Set(evenings.map(([first]) => first)).size).toBe(4);
  for (const [first, later] of evenings) expect(later).toBe(first);
});
