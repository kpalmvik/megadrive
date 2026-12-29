import { beforeAll, expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { decibels, Ear, loudness } from "./ear.ts";
import { left, right, Rower } from "./rower.ts";

const [READY, FINISH] = [0, 256];
const [BACK, FORWARD] = [220, 294];
let game: Awaited<ReturnType<typeof buildRom>>;

beforeAll(async () => {
  // Nothing but the oars, so that only the knocks are heard.
  game = await buildRom((source) => source.replace("static void playNote(Voice voice, u16 note, u16 quieter) {", "$&\n    if (note) return;"));
});

async function listener() {
  const rower = new Rower(await Console.switchOn(game));
  const { console } = rower;
  const ear = new Ear(console);
  const oars = () => console.u16("probeOars");
  const leanUntil = (buttons: object, there: () => boolean) => {
    for (let i = 0; i < 400 && !there(); i++) console.play(1, buttons);
  };
  return { ear, oars, leanUntil };
}

test("a soft knock tells you when the oars have gone as far as they go, and it's another one at each end", async () => {
  const { ear, oars, leanUntil } = await listener();
  for (const [buttons, end, pitch] of [[left, READY, FORWARD], [right, FINISH, BACK], [left, READY, FORWARD]] as const) {
    leanUntil(buttons, () => Math.abs(oars() - end) < 40);
    const before = ear.strength(ear.listen(0.1, buttons), pitch);
    leanUntil(buttons, () => Math.abs(oars() - end) < 10);
    const knock = ear.strength(ear.listen(0.1, buttons), pitch);
    expect(oars()).toBe(end);
    expect(decibels(knock, before)).toBeGreaterThan(15);
    ear.listen(0.3, buttons);
    expect(decibels(ear.strength(ear.listen(0.1, buttons), pitch), knock), "and then it's gone, however long you hold").toBeLessThan(-12);
  }
});

test("nobody hears it who turns too early", async () => {
  const { ear, oars, leanUntil } = await listener();
  leanUntil(left, () => oars() === READY);
  ear.listen(0.5);
  const quiet = ear.strength(ear.listen(0.1), BACK);
  leanUntil(right, () => oars() > 180);
  expect(decibels(ear.strength(ear.listen(0.1, left), BACK), quiet)).toBeLessThan(12);
});

test("it sounds like wood: gone at once, and more of a thud than a tone", async () => {
  const { ear, oars, leanUntil } = await listener();
  leanUntil(left, () => oars() === READY);
  ear.listen(0.5);
  leanUntil(right, () => oars() > FINISH - 5);
  const sound = ear.listen(0.3, right);
  const moment = Math.round(sound.length / 60);
  const levels = Array.from({ length: 60 }, (_, i) => loudness(sound.slice(i * moment, (i + 1) * moment)));
  const loudest = levels.indexOf(Math.max(...levels));
  const fades = levels.slice(loudest).findIndex((level) => decibels(level, levels[loudest]) < -15);
  expect(fades * 5, "milliseconds").toBeLessThan(45);
  const knock = sound.slice(Math.max(0, loudest - 1) * moment, (loudest + 12) * moment);
  const pitches = Array.from({ length: 200 }, (_, i) => 60 + i * 20);
  const power = pitches.map((pitch) => ear.strength(knock, pitch) ** 2);
  const all = power.reduce((sum, part) => sum + part, 0);
  const inTheTone = power.filter((_, i) => Math.abs(pitches[i] - BACK) < 60).reduce((sum, part) => sum + part, 0);
  expect(inTheTone / all).toBeLessThan(0.55);
});
