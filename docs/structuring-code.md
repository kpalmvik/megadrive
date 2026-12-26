# Structuring the code

Read this before splitting a file, adding a module or refactoring. It covers when to do it, what it costs on this console and how to prove that nothing changed.

Ordinary software engineering applies here, including Kent Beck's *Tidy First?*. Good names are free. What differs is that calls between files cost time, and that some of what modules share is hardware that no interface can hide.

**Measured** means builds of Mondrava with this repo's compiler, played for 1,500 frames with 15 catches in Genesis Plus GX (December 2026). A frame is about 128,000 cycles.

## What structure costs

| Version of the same game | Median frame, cycles | Extra |
|---|---|---|
| All in `main()`, state in local variables | 3,794 | |
| 16 small named functions, same state | 3,794 | none |
| Functions that take pointers to local structs | 3,803 | 0.01% of a frame |
| Functions that share `static` variables in the file | 3,942 | 0.1% |
| Four `.c` files with a shared header | 4,668 | 0.7% |

The compiler runs with `-O2`. It copies small `static` functions, and those called from one place, into their caller, so the call disappears. It compiles one `.c` file at a time, so it can't do that across files.

A fixed 0.7% is nothing to worry about. Calls that multiply are. Moving 40 objects:

| Where the function is | Share of a frame |
|---|---|
| Same file | 4.2% |
| Another file, called once per object | 8.2% |
| Another file, called once and looping over all 40 inside | 4.3% |

So let a module own its loop: call `ENEMIES_update()`, not `ENEMY_update(&enemies[i])`.

## Functions and comments

Extract a function when a name can say what a comment says now. `isCaught(&parcel, playerX)` needs no comment about overlapping by less than 8 pixels, and `RIGHTMOST_X` needs none about 312.

- **Names say what the game does. Comments say what the console does,** and why the code has to be like this. No function name can explain sprite links, the vertical blank or why a glint waits for it. Those comments are the learning text, so keep them.
- **Make functions `static`** unless another file calls them.
- **Pass values in and return the result** when a function works out a rule. It's then clear what it depends on, and it can be tested without the console.
- **Don't extract a line that is already clear**, or split code that only makes sense read in order, such as the steps of a frame. The game loop should read as a list of those steps.
- **Never use `NO_INLINE` for style.** It turned the same functions into real calls and cost 1.3% of a frame.

Tidying Mondrava this way halved its commented lines, from 101 to 54, and cost 2 cycles per frame. What's left is almost all about the machine.

## When to make a module

Start in `main.c`. Break something out when at least one of these is true:

- **It has its own state and rules, and the rest only asks it a few questions.** The rope is an example: tie something to it, swing it, how many it holds.
- **You keep changing it without touching the rest**, or changes to the rest keep breaking it.
- **Data hides the code**, such as pages of tiles. Move the data first, since it's the easiest part.
- **Another game needs it.** Copy it the first time. Share it when the copies have stayed alike, because two games seldom need the same thing.

The number of lines isn't a reason. A long file you read from top to bottom teaches more than six files you jump between.

Split by what things are in the game (`player.c`, `rope.c`), not by kind (`utils.c`, `constants.h`). Prefix public functions with the module, as SGDK does: `ROPE_update()`.

### Hardware is shared

Two modules with clean interfaces can still break each other through tile numbers, palette colours, sprite numbers, sample channels, the 7 KB of graphics per frame and the frame time itself. Keep the tile, palette, sprite and channel numbers for the whole game together in one place, so that a clash is easy to see.

### The first second file

`build.ts` compiles only `main.c`, so it has to change first, in a commit of its own. Do that when the first module needs it, not before.

`resources.h` can stay included only from `main.c`. Let a module report what happened and let `main.c` play the sound: `if (PARCEL_update(x)) playCatchSound();`. The four-file version above was built that way.

### Link-time optimisation

LTO would let the compiler see across files, but we can't turn it on. The npm toolchain has no linker plugin, and `-flto` is silently ignored: the ROM is identical. SGDK's own makefile uses it, but switching would mean leaving the npm toolchain to win back less than 1% of a frame.

If calls between files ever cost too much, try these in order:

1. Move the loop into the module.
2. Put the small function in the header as `static inline`.
3. Let one file `#include` the other `.c` files, a "unity build". With every function `static` it gave the same ROM as a single file. The price is that all files share one set of names, and nothing is private.

## When to tidy

| When | Do it if |
|---|---|
| First | It makes the change you are about to make easier, and you can see how |
| After | You only understood the right shape once the change worked |
| Later | It's worth doing but doesn't help now. Tell the owner instead of doing it |
| Never | The code won't change again, or it's an experiment |

- **Never mix the two kinds of change.** A commit changes either the structure or the behaviour. A tidying commit can then be checked by proving that nothing changed.
- **A bug you find while tidying stays in.** Mention it, and fix it in its own commit.
- **Get the game feel right before the structure.** Until a mechanic is fun it may be thrown away, and tidying it is wasted.
- **Optimise only after measuring**, and look at the worst frame. Speed that makes the code harder to read needs a comment with the number.

## Proving that nothing changed

1. **Compare `shasum mondrava.bin`.** Renaming, comments and moving the setup into functions gave an identical ROM. The same hash is proof, and nothing more is needed.
2. **If the hash differs, replay both versions.** Most other extractions reorder a few instructions, which is fine. `npm run compare 2` in `mondrava/` does it: it plays the last commit and the working copy with the same buttons through a shortened flight, and compares the `probe*` variables and the picture in every frame. The number picks other buttons. Check in the last frame it prints that it reached the code you moved, such as a delivery.
3. **Keep drawing in the same order.** Text and background tiles go to the video chip at once, while the screen may be being drawn. Mondrava once had a boost bar and a score, and updating the bar first instead of last changed one picture in 1,300, with the same game state. Compare every frame, or you miss it.
4. **Take the music clock out of the comparison.** The launch follows the Z80's clock, and any change in timing can make the game read it a moment earlier or later. The floor is then a fraction of a pixel off, and the stars can stay half a pixel ahead for the rest of the game. `npm run compare` counts vertical blanks instead of reading the clock. What can still differ is a few single pictures in the launch, where the floor is torn while the screen is being drawn.
5. **Break the code on purpose and check that the replay notices.** Ours first missed a catch zone that was one pixel too narrow, because the player never stood right at the edge. It noticed once the test steered there.
6. **Compare the frame time**, if the change is in the game loop.
