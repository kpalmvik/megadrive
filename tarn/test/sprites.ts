import type { Console } from "./console.ts";

const SPRITE_TABLE = 0xf400;

/** How full the fullest line of the picture is. The console drops what doesn't fit. */
export function fullestLine(console: Console) {
  // The emulator stores video memory with the two bytes of each word swapped.
  const table = console.videoMemory("video_ram", SPRITE_TABLE, 80 * 8).swap16();
  const lines = Array.from({ length: 224 }, () => ({ sprites: 0, pixels: 0 }));
  let index = 0;
  let count = 0;
  do {
    const at = index * 8;
    const top = (table.readUInt16BE(at) & 0x3ff) - 128;
    const width = (((table[at + 2] >> 2) & 3) + 1) * 8;
    const height = ((table[at + 2] & 3) + 1) * 8;
    for (let y = Math.max(0, top); y < Math.min(224, top + height); y++) {
      lines[y].sprites++;
      lines[y].pixels += width;
    }
    index = table[at + 3] & 0x7f;
    count++;
  } while (index && count < 80);
  return { count, sprites: Math.max(...lines.map((l) => l.sprites)), pixels: Math.max(...lines.map((l) => l.pixels)) };
}
