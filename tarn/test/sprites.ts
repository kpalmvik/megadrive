import { readFileSync } from "node:fs";
import type { Console } from "./console.ts";

const SPRITE_TABLE = 0xf400;
const TILE_USER_INDEX = 16;
const art = readFileSync(new URL("../art.h", import.meta.url), "utf8");

type Sprite = { x: number; y: number; width: number; height: number; tile: number; isUpsideDown: boolean };

export function spritesOf(console: Console): Sprite[] {
  // The emulator stores video memory with the two bytes of each word swapped.
  const table = console.videoMemory("video_ram", SPRITE_TABLE, 80 * 8).swap16();
  const sprites: Sprite[] = [];
  let index = 0;
  do {
    const at = index * 8;
    const attributes = table.readUInt16BE(at + 4);
    sprites.push({
      x: (table.readUInt16BE(at + 6) & 0x1ff) - 128,
      y: (table.readUInt16BE(at) & 0x3ff) - 128,
      width: (((table[at + 2] >> 2) & 3) + 1) * 8,
      height: ((table[at + 2] & 3) + 1) * 8,
      tile: (attributes & 0x7ff) - TILE_USER_INDEX,
      isUpsideDown: Boolean(attributes & 0x1000),
    });
    index = table[at + 3] & 0x7f;
  } while (index && sprites.length < 80);
  return sprites;
}

/** Finds everything that is drawn the right way up with a picture's name in art.h. */
export function findAll(console: Console, picture: string) {
  const tile = Number(art.match(new RegExp(`#define ${picture}_TILE (\\d+)`))?.[1]);
  return spritesOf(console).filter((sprite) => sprite.tile === tile && !sprite.isUpsideDown);
}

export const find = (console: Console, picture: string) => findAll(console, picture)[0];

/** How full the fullest line of the picture is. The console drops what doesn't fit. */
export function fullestLine(console: Console) {
  const lines = Array.from({ length: 224 }, () => ({ sprites: 0, pixels: 0 }));
  const sprites = spritesOf(console);
  for (const { y: top, width, height } of sprites)
    for (let y = Math.max(0, top); y < Math.min(224, top + height); y++) {
      lines[y].sprites++;
      lines[y].pixels += width;
    }
  return { count: sprites.length, sprites: Math.max(...lines.map((l) => l.sprites)), pixels: Math.max(...lines.map((l) => l.pixels)) };
}
