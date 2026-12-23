# Designing a game for this console and this repo

Read this before planning a new game or a large feature. It covers what the console can do, what things cost, what the build here can't do yet, and what separates a good Mega Drive game from a working one.

**Measured** means we ran test ROMs built with this repo's compiler and SGDK 2.12 in Genesis Plus GX, on an NTSC console (December 2026). The figures are good for planning, but no real console was involved. Other facts link to their source or come from the SGDK code in `node_modules`.

## Settle these first

The build was made for one small game. A bigger one needs some of this fixed before the gameplay:

| Gap | Consequence |
|---|---|
| No image import | `SPRITE`, `IMAGE`, `TILESET`, `MAP` and `PALETTE` resources don't work. SGDK's own converter, `rescomp`, needs Java. Until there is a converter, art is hex digits in C |
| `build.ts` compiles only `main.c` | Other `.c` files are ignored. See [when to add one](structuring-code.md#when-to-make-a-module) |
| `resources.h` contains the data itself, not just declarations | Including it from two `.c` files fails with "multiple definition" |
| Compiler warnings are only shown when the build fails | `s16 q = 70000` builds without a word. Print `result.log` when in doubt |
| The ROM header is fixed | The game is called "SAMPLE PROGRAM" and claims to be 1 MB |

SGDK's sprite engine works without `rescomp`: we wrote its `SpriteDefinition` structs by hand in C and it animated them. A PNG converter in `build.ts` could generate the same structs.

SGDK is linked as a prebuilt library. Editing `config.h` changes what your code sees but not the library, and a `config.h` passed to the build is ignored.

## The frame budget

A frame is about 128,000 CPU cycles at 60 Hz. Go over and the game doesn't get slightly slower: it waits for the next frame and runs at half speed. Design for the worst frame, not the average one.

| Work per frame (measured) | Share of a frame |
|---|---|
| Scroll both planes | 0.5% |
| Cycle 8 palette colours | 2% |
| Scroll one plane in 28 separate rows | 3% |
| Scroll one plane in 20 separate columns, at three speeds | 3% |
| Scroll one plane in 224 separate lines | 12% |
| `sprintf` and draw a score, 1 digit / 5 digits | 4.5% / 11% |
| 80 moving sprites, set directly with `VDP_setSpriteFull` | 33% |
| 20 / 40 / 80 moving objects in the sprite engine, one hardware sprite each | 15% / 28% / 55% |
| The same with a new animation frame every 6 frames, on average | 22% / 43% / 83% |
| Compare every object with every other, 20 / 40 / 80 objects | 12% / 45% / 180% |

What follows from this:

- **Redraw text only when it changes.** Mondrava used to redraw its score every frame, and that was about 70% of all the work it did. Redrawing it only on a catch cut an ordinary frame from 9% to under 3%. The frame with the catch still costs about 12%.
- **Spread out animations.** Forty sprites that changed frame together peaked at 108% and dropped frames. With their timers offset they peaked at 43%.
- **Don't compare everything with everything.** Test the player against enemies and bullets against enemies, or divide the screen into zones.
- **Reuse a fixed set of objects.** Create them at the start instead of allocating during play.

### Arithmetic

- **Divide with `u16` variables, or with `divu()` and `modu()`.** The CPU can only divide a 32-bit number by a 16-bit one, and `int` is 32 bits here. Two `u16` variables take about 170 cycles, but `50000 / x` takes 640, and casting the literal to `u16` doesn't help. `divu(50000, x)` takes 260. On a `u32`, `% 10` takes 890 and `modu(value, 10)` 140. Both helpers only work when the quotient fits in 16 bits.
- **Avoid floating point.** It's all software: roughly 1,300 cycles to add and 2,400 to multiply.
- **`fix16` only reaches ±512.** It has 10 integer bits, so it can't hold a position in a level wider than that. Use `fix32` for world positions and `fix16` for speeds.
- **Prefer powers of two** for sizes, speeds and tables, so that divisions become shifts.

### Measuring it

`SYS_getCPULoad()` and `getSubTick()` can't see work done during the vertical blank, which is where your loop starts. They showed 6% for loops that really took 2% and 8%. Use them to spot trouble, not to compare small changes. See [Measuring in Node](#measuring-in-node).

## Sending graphics to the video chip

The video chip has its own memory, and the only fast time to write to it is the vertical blank between two pictures.

- **About 7 KB fits per frame** (measured), including the sprite table and scroll data. That's some 220 tiles.
- **Overflowing is expensive.** The rate drops from about 200 bytes per screen line to 18. Each extra KB stalls the CPU for about a fifth of a frame. By default SGDK's queue sends everything anyway, with no warning.
- **Load big things behind a fade or with the display off.** A full screen of tiles is 35 KB, or five frames' worth.
- **Use `DMA_QUEUE` in the game loop.** Plain `DMA` transfers at once, wherever the screen is being drawn.
- **Don't redraw a scrolling background.** Scroll it in hardware and draw only the column that's about to appear.

## The picture

| Limit | Value |
|---|---|
| Screen | 320x224 pixels, 40x28 tiles |
| Colours | 4 palettes of 16, from 512 possible. Colour 0 is transparent, so 61 at once |
| Per tile or sprite | One palette |
| Layers | Two scrolling planes, plus sprites. The window replaces part of plane A and doesn't scroll |
| Sprite size | 1 to 4 tiles each way, so at most 32x32. Bigger characters use several |
| Sprites | 80 per screen, 20 per line, and 320 sprite pixels per line |
| Free tiles | 1,425, or 1,005 after `SPR_init()` reserves 420 (measured) |

- **The per-line limits are the ones you hit.** Ten 32-pixel sprites side by side fill a line, and the rest vanish. Sprites off the left or right edge still count (measured), so move hidden ones off vertically. Classic games flicker because they rotate which sprites get dropped.
- **A unique full-screen picture doesn't fit** beside the sprite engine: it needs 1,120 tiles. Backgrounds have to repeat and mirror tiles.
- **Plan palettes before drawing.** A common split is player, enemies and two for the background. SGDK's font uses colour 15 of palette 0.
- **Text scrolls with plane A** unless you call `VDP_setTextPlane(WINDOW)`. The window is the natural place for a score bar.
- **Planes wrap at 512 pixels** by default. Wider levels stream in new columns.
- **Tiles in a sprite run down each column first**, not across.
- **Keep important things away from the edges.** [Old TVs cut them off](https://plutiedev.com/hardware-issues).

## Memory

- **RAM: 64 KB**, of which about 51 KB is free, or 46 KB with the sprite engine (measured). Mark tables and art `const` so they stay in ROM.
- **Stack: 2.5 KB, unchecked.** A 4,000-byte local array ran without any error. Make large buffers `static`.
- **ROM: 4 MB** without extra hardware, and the linker doesn't warn when you pass it. An empty SGDK program is already 362 KB.
- **Samples: 13 KB per second** each.

## Sound

- **All sound effects are samples.** The XGM2 driver [can't play effects on the FM or PSG channels](https://github.com/Stephane-D/SGDK/blob/master/bin/xgm2.txt) while it plays music.
- **There are three sample channels**, and music with drums takes the first. That leaves two, so decide which effects may interrupt which. `XGM2_playPCMEx` takes a priority.
- **Samples take over the sixth FM channel.** Music has five FM and four PSG channels.
- **Large transfers pause the sound processor.** XGM2 is built to cope. If samples crackle, check `XGM2_getDMAWaitTime()`.

## Emulator and real console

- **RAM starts as garbage on a real console** but [often as zeros in emulators](https://plutiedev.com/hardware-issues). Initialise everything.
- **Reading a `u16` or `u32` from an odd address crashes the CPU.** Beware of casting `u8` pointers. Genesis Plus GX catches it, and SGDK then shows a crash screen with the address. Division by zero does the same.
- **ROM data can't be transferred across a 128 KB boundary.** `DMA_queueDma` splits such transfers for you. `DMA_queueDmaFast` doesn't.
- **European consoles run at 50 Hz.** Per-frame speeds become a sixth slower.
- **Assume a three-button controller** and treat X, Y, Z and Mode as extras.

## What makes it good

Fitting the limits gives a game that works. An [audit of an AI-made game](https://github.com/chrissotraidis/drive16/blob/main/docs/2026-07-17-genesis-feel-gap.md) that was called "essentially an Atari game" found that every check had passed, because they all measured minimums. Aim for this from the first playable version:

- **Smooth movement:** position with fractions, acceleration, and movement every frame. Never step a character by whole tiles.
- **A response to every action:** a sound, an animation and something on screen. A few frames' pause on a hit and a small shake from the scroll registers cost almost nothing.
- **Depth:** at least two layers at different speeds. Row scrolling gives many more for 3% of a frame.
- **Things that move by themselves:** water, lights and fire through palette cycling, also nearly free.
- **Animated characters** with a clear silhouette, not single images.
- **Its own lettering** for the title and score. The default font looks like a demo.
- **A whole game around it:** title, start, pause, game over and rising difficulty.

Pick an idea the console is good at: many small sprites over scrolling, repeating backgrounds. Large rotating or scaled objects, 3D and free-form drawing all fight the hardware. Build one screen that feels right before making more.

An agent can check most of this list by measuring, such as pixels moved per frame, sounds per action and layer speeds. Whether it's fun is for the owner to say, so get a playable version to them early.

## Measuring in Node

[romdev-core-host](https://www.npmjs.com/package/romdev-core-host) runs the emulator without a browser and records the time of every CPU instruction. It isn't a dependency of the project. Install it in a temporary folder:

```sh
npm init -y && npm install --ignore-scripts romdev-core-host@0.14.3 romdev-core-gpgx@0.15.3
```

Save this as `measure.mjs` and run `node measure.mjs /path/to/megadrive/mondrava`:

```js
import { createRequire } from "node:module";
import { writeFileSync } from "node:fs";
import { LibretroHost } from "romdev-core-host";
import { core } from "romdev-core-gpgx";

const project = createRequire(`${process.argv[2]}/package.json`);
const { buildGenesisC, finalizeGenesisRom } = await import(project.resolve("romdev-toolchain-m68k-gcc"));

const source = `#include <genesis.h>
// The bodies must differ, or the compiler merges them into one function.
static NO_INLINE void markStart(void) { asm volatile("nop"); }
static NO_INLINE void markEnd(void) { asm volatile("nop\\n nop"); }
int main(bool hard) {
    char text[16];
    while (TRUE) {
        markStart();
        sprintf(text, "SCORE %u", 12345);
        VDP_drawText(text, 1, 1);
        markEnd();
        SYS_doVBlankProcess();
    }
}`;

const result = await buildGenesisC({ sources: { "main.c": source } });
if (!result.ok) throw new Error(result.log);
const address = (name) => parseInt(result.symbols.match(new RegExp(`\\.text\\.${name}\\s+0x([0-9a-f]+)`))[1], 16);
const [start, end] = [address("markStart"), address("markEnd")];

const host = new LibretroHost({ log() {} });
await host.loadCore(core.jsPath, core.wasmPath);
await host.loadMedia({ platform: "genesis", bytes: finalizeGenesisRom(result.binary), name: "test.md" });
host.stepFrames(60);

const FRAME = 3420 * 262; // master clock ticks. The recorded clock restarts every frame.
const shares = [];
let started;
let read = 0;
host.setTrace({ capacity: 1 << 17, enabled: true, cpuMask: 1 });
for (let frame = 0; frame < 60; frame++) {
  host.stepFrames(1);
  const { count } = host.traceInfo();
  const { pc, clock } = host.readTrace(read, count);
  read = count;
  pc.forEach((at, i) => {
    const now = frame * FRAME + clock[i];
    if (at === start) started = now;
    if (at === end && started !== undefined) shares.push(((now - started) / FRAME) * 100);
  });
}
const mean = shares.reduce((a, b) => a + b, 0) / shares.length;
console.log(`mean ${mean.toFixed(1)}%, worst ${Math.max(...shares).toFixed(1)}% of a frame`);
writeFileSync("screen.png", Buffer.from(host.screenshot().pngBase64, "base64"));
```

- **Look at the worst frame**, not only the mean.
- **Check that the compiler kept the work.** It removes unused results and moves constant calculations out of loops.
- **Press buttons with** `host.setInput({ ports: [{ left: true }] })`. The console's A, B and C are called `y`, `b` and `a`.
- **Read variables with** `host.readMemory("system_ram", address & 0xffff, 2)`. Unlike in the browser page, the bytes are in the console's order.
