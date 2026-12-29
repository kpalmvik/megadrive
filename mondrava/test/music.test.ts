import { readdirSync, readFileSync } from "node:fs";
import { describe, expect, test } from "vitest";
import type { Console } from "./console.ts";
import { playUntil, startingWithFlight, startWith, withGoalsOf } from "./play.ts";

const [SAMPLES_PER_FRAME, INTRO_FRAMES, LOOP_FRAMES] = [735, 384, 6 * 768];
const LEVELS = 7;

const songs = readdirSync("res").filter((file) => file.endsWith(".mml") && file !== "title.mml").map((file) => file.replace(".mml", ""));
const source = readFileSync("main.c", "utf8");

function introOf(song: string) {
  const vgm = readFileSync(`res/${song}.vgm`);
  const lengths: Record<number, number> = { 0x4f: 2, 0x50: 2, 0x52: 3, 0x53: 3, 0x61: 3, 0x90: 5, 0x91: 5, 0x92: 6, 0x93: 11, 0x94: 2, 0x95: 5, 0xe0: 5 };
  const intro: { frame: number; command: number; register: number; value: number }[] = [];
  let samples = 0;
  for (let at = 0x34 + vgm.readUInt32LE(0x34); vgm[at] !== 0x66; ) {
    const [command, register, value] = vgm.subarray(at, at + 3);
    const frame = Math.round(samples / SAMPLES_PER_FRAME);
    if (frame >= INTRO_FRAMES) break;
    intro.push({ frame, command, register, value });
    if (command === 0x61) samples += vgm.readUInt16LE(at + 1);
    if (command === 0x62) samples += 735;
    if (command === 0x63) samples += 882;
    if (command >> 4 === 7) samples += (command & 15) + 1;
    if (command >> 4 === 8) samples += command & 15;
    at += command === 0x67 ? 7 + vgm.readUInt32LE(at + 3) : (lengths[command] ?? 1);
  }
  return intro;
}

const drumHitsInTune = (song: string) => introOf(song).filter(({ command }) => command === 0x93 || command === 0x95).map(({ frame }) => frame);

const FIRST_FM_CHANNELS = 0x52;
const PITCH_OF_FIRST_CHANNEL = [0xa0, 0xa4];
const leadIn = (song: string) =>
  introOf(song).filter(({ command, register }) => command === FIRST_FM_CHANNELS && PITCH_OF_FIRST_CHANNEL.includes(register)).map(({ frame, value }) => `${frame}: ${value}`);

function drumHitsInGame(song: string) {
  const [, table] = source.match(new RegExp(`u16 ${song}DrumHits\\[\\] = \\{([^}]*)\\}`)) ?? [];
  return table?.split(",").map(Number);
}

describe.each(songs)("the song %s", (song) => {
  test("is as long as the flight", () => {
    const vgm = readFileSync(`res/${song}.vgm`);
    const [total, loop] = [0x18, 0x20].map((at) => vgm.readUInt32LE(at) / SAMPLES_PER_FRAME);
    expect(Math.round(loop)).toBe(LOOP_FRAMES);
    expect(Math.round(total - loop)).toBe(INTRO_FRAMES);
  });

  test("hits the drums when the launch tunnel breaks", () => {
    expect(drumHitsInGame(song.replace("_2", ""))).toEqual(drumHitsInTune(song));
  });
});

test.each(songs.filter((song) => song.endsWith("_2")))("%s has a tune of its own already in the intro", (song) => {
  expect(leadIn(song).length).toBeGreaterThan(5);
  expect(leadIn(song)).not.toEqual(leadIn(song.replace("_2", "")));
});

test("no song is played on more than three levels", async () => {
  const songOnLevel = async (level: number) => {
    const game = await startWith(103, startingWithFlight(level));
    playUntil(game, () => game.u16("probeMusicTime") > INTRO_FRAMES, () => game.play(1));
    return game.u16("probeSong");
  };
  const played = await Promise.all(Array.from({ length: LEVELS }, (_, i) => songOnLevel(i + 1)));
  const levelsPerSong = played.map((song) => played.filter((other) => other === song).length);
  expect(Math.max(...levelsPerSong)).toBeLessThanOrEqual(3);
});

test("trying a level again plays another version of its song", async () => {
  const game = await startWith(103, withGoalsOf(99));
  const playing = (game: Console) => [game.u16("probeSong"), game.u16("probeSongVersion")];
  const heard: number[][] = [];
  for (let flight = 0; flight < 3; flight++) {
    playUntil(game, () => game.u16("probeResultCount") === flight && game.u16("probeMusicTime") > INTRO_FRAMES && game.u16("probeMusicTime") < 2 * INTRO_FRAMES, () => game.play(1));
    heard.push(playing(game));
  }
  const [[song, first], [songAgain, second], [, third]] = heard;
  expect(songAgain).toBe(song);
  expect(second).not.toBe(first);
  expect(third).toBe(first);
});

test("the moment you press Start decides which version comes first", async () => {
  const firstVersion = async (wait: number) => (await startWith(wait)).u16("probeSongVersion");
  const [sooner, later] = await Promise.all([firstVersion(103), firstVersion(104)]);
  expect(sooner).not.toBe(later);
});
