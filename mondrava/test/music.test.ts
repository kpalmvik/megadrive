import { readdirSync, readFileSync } from "node:fs";
import { describe, expect, test } from "vitest";
import type { Console } from "./console.ts";
import { playUntil, startingWithFlight, startWith, withGoalsOf } from "./play.ts";

const [SAMPLES_PER_FRAME, INTRO_FRAMES, LOOP_FRAMES] = [735, 384, 6 * 768];
const LEVELS = 7;

const songs = readdirSync("res").filter((file) => file.endsWith(".mml") && file !== "title.mml").map((file) => file.replace(".mml", ""));
const source = readFileSync("main.c", "utf8");

function drumHitsInTune(song: string) {
  const vgm = readFileSync(`res/${song}.vgm`);
  const lengths: Record<number, number> = { 0x4f: 2, 0x50: 2, 0x52: 3, 0x53: 3, 0x90: 5, 0x91: 5, 0x92: 6, 0x94: 2, 0xe0: 5 };
  const hits: number[] = [];
  let samples = 0;
  for (let at = 0x34 + vgm.readUInt32LE(0x34); vgm[at] !== 0x66; ) {
    const command = vgm[at];
    if (command === 0x93 || command === 0x95) hits.push(Math.round(samples / SAMPLES_PER_FRAME));
    if (command === 0x61) samples += vgm.readUInt16LE(at + 1);
    if (command === 0x62) samples += 735;
    if (command === 0x63) samples += 882;
    if (command >> 4 === 7) samples += (command & 15) + 1;
    if (command >> 4 === 8) samples += command & 15;
    if (command === 0x67) at += 7 + vgm.readUInt32LE(at + 3);
    else at += { 0x61: 3, 0x62: 1, 0x63: 1, 0x93: 11, 0x95: 5 }[command] ?? lengths[command] ?? 1;
  }
  return hits.filter((frame) => frame < INTRO_FRAMES);
}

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
