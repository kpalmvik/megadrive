# Agent guidelines

Mega Drive games in C on SGDK, one folder per game. [README.md](README.md) explains what the project is, how to build it and what we have learnt. This file covers what to watch out for when changing it.

The owner is here to learn how the console works. Explain hardware concepts when they come up, and prefer code that shows what the machine does over code that hides it.

## Commands

Run these in the game's folder, such as `mondrava/`:

```sh
npm ci          # once, and after dependency changes
npm run build   # writes mondrava.bin and mondrava.html
```

There is no test, lint or CI setup yet. Don't report a change as tested because it builds.

## Generated files

- `mondrava.bin` and `mondrava.html` are overwritten by every build and ignored by git. Edit `main.c` or `page.html` instead.
- `resources.h` is never written to disk. `build.ts` generates it from `res/resources.res`.
- `res/*.wav` come from `python3 res/make_samples.py`, and `res/theme.vgm` from `res/theme.mml`. Commit source and output together.
- Editing `theme.mml` alone changes nothing in the game. See "Changing the music" in the README.

## Checking a change

- **Refactoring, renaming or comments:** builds are reproducible, so compare `shasum mondrava.bin` before and after. The same hash means the same game. The exception is recompiled music: `mmlc` embeds its own build time, so another build of it changes a few bytes of the ROM.
- **Behaviour:** run `mondrava.html` in headless Chrome, press real keys and look at screenshots.
- **Game state:** `main.c` copies it into the `probe*` variables, which exist only for tests. Keep them, and keep `probeMagic`.
- **Sound:** you can't hear it. Measure levels and pitches, say that you did, and leave taste to the owner.
- **Feel:** also the owner's call.

## Traps

### SGDK

- The bundled version is 2.12, and its API has changed over time. Don't trust memory. Check the headers in `node_modules/romdev-toolchain-m68k-gcc/share/genesis/lib/sgdk/include/`, with the source next to them in `src/`.
- Don't build with Homebrew's `m68k-elf-gcc`. Version 16 miscompiles SGDK's Z80 driver upload and corrupts the sound driver.
- Our tiles start at `TILE_USER_INDEX`. Lower numbers belong to SGDK.
- `random()` is a fixed sequence. It only varies between plays because SGDK reseeds it when a button is pressed, so a test without input always sees the same fruit.

### Resources and sound

- `build.ts` has its own small `resources.res` parser that supports only `XGM2` and `WAV`. SGDK's `SPRITE`, `IMAGE` and other types fail until someone adds them.
- WAV files must be 16-bit mono at 13300 Hz.
- The drums play on PCM channel 1, so sound effects use channel 2 or 3.
- In MML, `mmlc` drops a loop point at time zero, and the music then stops after one pass. That's why every track has a one-bar pickup before `L`.

### Browser page

- Nostalgist changes the canvas id once the game starts. Select it with `canvas`, not `#screen`.
- The emulator ignores keys while a button has focus, which can leave a key stuck. That's why the Pause button calls `blur()`.
- `window.game` is the running emulator. Its memory is `game.getEmscriptenModule().HEAPU8`, where the console's RAM has the two bytes of each 16-bit word swapped.

### Git

- The repo uses SHA-256 object ids, as does the GitHub remote. Cloning works as usual, but a repo made with plain `git init` can't push to it.
- `.gitignore` names `mondrava/mondrava.html` explicitly. Add a line for each new game.

## Conventions

- Name files inside a game by role (`theme.mml`, `sfx_catch`), not after the game. Titles and themes change.
- `main.c` is commented more heavily than usual on purpose: it's a learning text. Keep the comments accurate when the code changes.
- npm versions are pinned exactly, and the emulator download is pinned by checksum. Update them deliberately.
- Update the README and this file when something here stops being true.
