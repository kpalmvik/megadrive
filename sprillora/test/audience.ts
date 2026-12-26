import { type Buttons, Console } from "./console.ts";

export const LAP = 5376;
const SPRITE_TABLE = 0xf400;

type Sprite = { x: number; y: number; width: number; height: number };

export function spritesOn(console: Console): Sprite[] {
  // The emulator stores video memory with the two bytes of each word swapped.
  const table = console.videoMemory("video_ram", SPRITE_TABLE, 80 * 8).swap16();
  const sprites: Sprite[] = [];
  let index = 0;
  do {
    const at = index * 8;
    const size = table[at + 2];
    sprites.push({
      y: (table.readUInt16BE(at) & 0x3ff) - 128,
      x: (table.readUInt16BE(at + 6) & 0x1ff) - 128,
      width: (((size >> 2) & 3) + 1) * 8,
      height: ((size & 3) + 1) * 8,
    });
    index = table[at + 3] & 0x7f;
  } while (index && sprites.length < 80);
  return sprites;
}

export function fullestLine(sprites: Sprite[]) {
  const counts = new Uint16Array(224);
  const pixels = new Uint16Array(224);
  for (const { y, width, height } of sprites)
    for (let line = Math.max(0, y); line < Math.min(224, y + height); line++) {
      counts[line]++;
      pixels[line] += width;
    }
  return { sprites: Math.max(...counts), pixels: Math.max(...pixels) };
}

function hasVisibleTiles(console: Console) {
  const lit = console.u16("probeLit");
  const colours = console.videoMemory("genesis_cram", 0, 128);
  return [1, 2, 3].some((palette) => {
    if (lit & (1 << (palette - 1))) return false;
    for (let i = 0; i < 16; i++) if (colours.readUInt16LE((palette * 16 + i) * 2) !== colours.readUInt16LE(0)) return true;
    return false;
  });
}

/** Watches the show frame by frame and notes the worst it sees. */
export function watch(console: Console, frames: number, buttons: (frame: number) => Buttons = () => ({})) {
  const worst = { bytesSent: 0, spritesOnLine: 0, spritePixelsOnLine: 0, spritesInAll: 0, framesWithVisibleTiles: 0 };
  for (let frame = 0; frame < frames; frame++) {
    console.host.setInput({ ports: [buttons(frame)] });
    const { dmas } = console.host.watchDma(1);
    const bytes = dmas.reduce((sum: number, dma: { lengthWords: number }) => sum + dma.lengthWords * 2, 0);
    const sprites = spritesOn(console);
    const line = fullestLine(sprites);
    worst.bytesSent = Math.max(worst.bytesSent, bytes);
    worst.spritesInAll = Math.max(worst.spritesInAll, sprites.length);
    worst.spritesOnLine = Math.max(worst.spritesOnLine, line.sprites);
    worst.spritePixelsOnLine = Math.max(worst.spritePixelsOnLine, line.pixels);
    if (hasVisibleTiles(console)) worst.framesWithVisibleTiles++;
  }
  return worst;
}

/** Plays until the show's clock is at this frame. */
export function waitFor(console: Console, clock: number) {
  while (console.u16("probeClock") === 0) console.play(1); // starting up
  console.play((clock - console.u16("probeClock") + LAP) % LAP);
  if (console.u16("probeClock") !== clock) throw new Error(`The show missed frame ${clock}, so a frame was late`);
}
