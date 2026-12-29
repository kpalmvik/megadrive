# Mega Drive games

Small games for the Sega Mega Drive (Genesis), written in C with an AI coding agent. The point is to learn how the console works, not only to end up with games.

There is one game, the beginning and end of another, and one tech demo.

**[Mondrava](mondrava/)** is a working title. You fly a worn-out freighter and tow the parcels you catch behind it on a swinging rope through a field of rocks, to a soundtrack played by the console's own sound chips.

![The title MONDRAVA in large pink, orange and yellow letters on a starry night sky, with PRESS START below](mondrava/title.png)

![A small patched-up freighter flying between grey rocks in space, with coloured parcels on a rope that swings out to the left. The corner says 3600/1000, and two large yellow arrows show that a dock is coming on the right](mondrava/screenshot.png)

[Mondrava's gameplay](docs/mondrava-gameplay.md) describes the game it's meant to become, which is quite different from what you can play today.

**[Tarn](tarn/)** is a quiet journey by rowing boat. The lake is dark when you set out. The water glows and the stars come out as the oars lead you to a slower pace. When you have found it, a song begins. What sleeps by the lake wakes up as you pass. Home is on the other side, a few minutes away.

![A rowing boat with a hooded rower by a jetty at night. The forest and the moon are upside down in the dark water](tarn/title.png)

![The same lake further on, now a deep blue and full of stars. A swirl glows behind the boat, and the windows of a house by the shore are lit](tarn/screenshot.png)

[Tarn's design](docs/tarn-design.md) describes what it is for, how it works and why it became that way.

**[Sprillora](sprillora/)** isn't a game but a firework show over a harbour town, about 90 seconds long, that loops for ever. It's there to find out how much the console can do with colours alone.

![The word Sprillora written in golden handwriting across a night sky, above a dark harbour town with a church and a crowd seen from behind. The writing is mirrored in the water](sprillora/title.png)

![Three fireworks over the harbour: a red one fading, a large blue one and a new green one. The roofs and the crowd are lit in green, and everything is mirrored in the water](sprillora/screenshot.png)

## Build and play

You need Node 24 or later and `unzip`. The compiler and the Mega Drive library come from npm, so there is no separate toolchain to install.

```sh
cd mondrava
npm ci
npm run build
```

The build takes a couple of seconds and makes two files:

- `mondrava.html`: the game and an emulator in one page. Open it in a browser and click Play. It works offline.
- `mondrava.bin`: the ROM, for any other Mega Drive emulator.

The first build after `npm ci` also downloads the browser emulator, so it needs a connection.

Sprillora is built the same way, in `sprillora/`. It plays by itself.

So is Tarn, in `tarn/`. Hold the right arrow key to lean back and pull the oars, and the left one to lean forward again. The game explains nothing, on purpose.

In Mondrava, press Start, which is the Enter key, to leave the title screen. The left and right arrow keys steer the ship, and Start pauses the flight and its music. The ship starts in Mondrava's launch tunnel, which hasn't been serviced for a while. Clamps hold the ship for three seconds, so you have time to read the level and its goal in white on the floor. Then the tunnel falls apart in time with the drums, in a different way each time, while undelivered parcels tumble towards you. Fly into them, or swing the end of your rope into them, and they're tied on. When the music's intro is over, what's left of the tunnel blows away and you're in space, where the rocks are.

Take whatever you can get, and hang on to it. Parcels get scarcer from level to level. They come in four colours, each with its own mark. What the ship catches slides down the rope and is tied to its end. The end of the rope catches things too, so you can save a near miss by swinging at it. The more you tow, the fuller the music gets. The ship climbs to make room for each parcel, and the rope is full at eight, when the ship is halfway up the screen. After that, a new parcel pushes out the oldest one, next to the ship, and the rest move up.

The rocks shift: each one has its own speed and direction, and about one in three heads for where you were when it appeared. A rock never turns, so you can see where it's going. They get closer together from one flight to the next. On every flight, they thin out when the music calms down and close in when it rises.

Levels 3 and 4 follow a busy trade route instead, where traffic does what the rocks do. The lanes to the left of the orange line are full of oncoming shuttles. Slow convoys fill the ones to the right, and the lane in the middle is for overtaking. Overtakers come from behind, so watch for headlights at the bottom of the screen. Couriers don't care about lanes at all.

A rock cuts the rope where it hits. The game stops for a moment and shows the rock and everything it takes in white. Then the lost parcels tumble away, still tied together, and the ship sinks back down. If a rock hits the ship, the whole rope is lost, but you fly on. What you lose falls away in about a second. If you're quick, you can catch one or two parcels again before the rest are gone.

Two small docks slide past along the way, always at the edge farthest from you, and some of the rocks are on their way there too. A doorbell rings and yellow arrows blink where the next one is coming, early enough that you can always get there. Each dock takes whatever touches its hatch. You can also skip it and keep your rope.

Each parcel you deliver gives points, and each one is worth more than the one before in the same delivery: 100, 200, 300 and so on. So eight at once give 3,600 points, and four twice only 2,000. The goal for the level is painted on the floor of the launch tunnel. While you fly, the corner shows your score next to the goal, and both turn yellow when you reach it.

Three parcels of the same colour in a row give the ship a power. It doesn't matter where on the rope they are, but you lose it when fewer than three are left:

- **Red** sets fire to the rope, from the ship down to the last red one. Rocks bounce off it.
- **Blue** is a shield around the ship. Rocks crack against it, but the splinters can cut your rope.
- **Green** is a magnet that pulls parcels closer, though not all the way.
- **Yellow** calls a dock to the other side of the screen.

When you get one, the game stops for a moment and the three parcels swell, so that you see where the power comes from.

At the music's climax, after a little more than a minute, the company's platform slides past below you. Steer so that your parcels pass over its hatch. Each one that touches it falls in. Then the ship flies off, and you see your score next to the goal. Reach it, and the next level begins. Miss it, and you get the same level again, with no points.

A journey is seven levels, and takes ten minutes if you never miss a goal. It ends with everything you delivered in one pile, and your total score. Press Start to go again.

## How it fits together

| File in `mondrava/` | What it is |
|---|---|
| [main.c](mondrava/main.c) | The whole game, with all graphics except the title's letters. It's annotated, so start here |
| [letters.h](mondrava/letters.h) | The title's letters as hex digits, 32x32 pixels each |
| [res/make_letters.py](mondrava/res/make_letters.py) | Draws those letters from a list of corners |
| [res/title.mml](mondrava/res/title.mml) | The title screen's music as text: notes, instruments and drum patterns |
| [res/theme.mml](mondrava/res/theme.mml), [res/night.mml](mondrava/res/night.mml), [res/late.mml](mondrava/res/late.mml) | The songs for levels 1-2, 3-4 and 5-7. Every song has the same length and the same places where it calms down and rises, because the flight follows them |
| `res/*_2.mml` | A second version of each song. They take turns, and the moment you press Start decides which comes first. The file holds only what differs from the original |
| `res/*.vgm` | The same music compiled to sound chip commands |
| [res/make_samples.py](mondrava/res/make_samples.py) | Generates the drum and catch sounds as WAV files |
| [res/resources.res](mondrava/res/resources.res) | Lists which sounds go into the ROM, and their names in C |
| [page.html](mondrava/page.html) | Template for the browser page |
| [build.ts](mondrava/build.ts) | Turns all of this into the ROM and the page |
| [music.ts](mondrava/music.ts) | Compiles an `.mml` tune to `.vgm` |
| [test/](mondrava/test/) | Tests that play the real ROM in an emulator, and a simulated pilot that flies by itself |
| [screenshots.ts](mondrava/screenshots.ts) | Takes the two pictures above |

Sprillora has the same `build.ts`, `page.html` and `test/`. The rest differs:

| File in `sprillora/` | What it is |
|---|---|
| [show.h](sprillora/show.h) | The show as a table: when, where, which shape, which colours, which sound. Change it freely |
| [main.c](sprillora/main.c) | The engine that plays the table |
| [res/bursts.py](sprillora/res/bursts.py), [res/lettering.py](sprillora/res/lettering.py) | Simulate the sparks and the pen that writes the title, and number each pixel by when it lights up |
| [res/town.py](sprillora/res/town.py), [res/water.py](sprillora/res/water.py) | Draw the harbour, the crowd and the ripple |
| [res/colours.py](sprillora/res/colours.py) | How each kind of firework cools, and the light it throws on the town |
| [res/make_samples.py](sprillora/res/make_samples.py) | Generates the sounds |
| [art.h](sprillora/art.h) | What the scripts above drew, as C arrays. `npm run art` writes it, so don't edit it |
| [measure.ts](sprillora/measure.ts), [record.ts](sprillora/record.ts) | `npm run measure` finds the heaviest frames, and `npm run record` makes a video with sound (needs `ffmpeg`) |

Tarn has the same `build.ts`, `page.html` and `test/` too, but no sound files, because it plays all its sounds live:

| File in `tarn/` | What it is |
|---|---|
| [main.c](tarn/main.c) | The whole game: strokes, water, light, notes and the way home |
| [res/lake.py](tarn/res/lake.py), [res/boat.py](tarn/res/boat.py), [res/light.py](tarn/res/light.py) | Draw the lake, the boat and what glows |
| [res/colours.py](tarn/res/colours.py) | The lake's colours at dusk and at night, dark and glowing |
| [res/water.py](tarn/res/water.py) | How far each line of water is pushed, at eight levels of unrest |
| [art.h](tarn/art.h) | What the scripts above drew. `npm run art` writes it, so don't edit it |
| [measure.ts](tarn/measure.ts) | `npm run measure` rows along the lake and finds the heaviest frames |

[Structuring the code](docs/structuring-code.md) explains when to split `main.c` or refactor it, and what that costs on this console.

### Testing

`npm test` builds the ROM and plays it without a browser, about twenty times faster than real time. The tests press buttons and read the game's own variables from the console's memory. A simulated pilot tries a dozen ways to steer, looks a second ahead and picks the best one. If it protects only the ship, the rocks hit it about eleven times a minute. If it protects the rope too, it's almost never hit. That difference is the skill the game is about. `npm run measure` lets both pilots fly all seven flights and prints how hard each one is, in about a minute.

### Changing the music

`npm run build` reads the `.vgm` files, not the `.mml` ones. After editing a tune, run both of these from `mondrava/`, then commit both of its files:

```sh
npm run music title   # compiles res/title.mml to res/title.vgm. Use theme, night or late for a level's song and its second version
npm run build
```

The first `npm run music` downloads and builds the compiler, [ctrmml](https://github.com/superctr/ctrmml), so it needs a connection, `git`, `make` and a C++ compiler. Its [MML reference](https://github.com/superctr/ctrmml/blob/master/mml_ref.md) explains the notation.

### Measuring the music

[tools/record_music.py](tools/record_music.py) plays a ROM in a native Genesis Plus GX and records every sound channel to its own WAV file. It prints how loud each one is, whether it clips and whether the loop repeats cleanly. It needs only Python and the emulator core. On a Mac with Apple silicon:

```sh
curl -LO https://buildbot.libretro.com/nightly/apple/osx/arm64/latest/genesis_plus_gx_libretro.dylib.zip
unzip genesis_plus_gx_libretro.dylib.zip
python3 tools/record_music.py ./genesis_plus_gx_libretro.dylib mondrava/mondrava.bin mondrava/res/title.vgm recordings
```

That records the title music. For the first level's song, add `--press-start` after the script's name and use `theme.vgm`. For another song, change `.song` on the first line of `flightPlans` in `main.c` first.

Keep the core and the recordings outside the repo, or delete them afterwards.

## What we have learnt

### The console

- **You never draw pixels.** You give the video chip (VDP) a set of 8x8 tiles and tell it which tile goes where. Swapping one parcel for another only means changing a tile number.
- **A moving background is just a few numbers.** The stars are drawn once. After that, the game only tells the VDP how far to shift each of 20 columns. Columns at different speeds look like different distances. On the trade route, four of the columns show dashed lines instead, and they become a road.
- **A new enemy can be an old one in disguise.** Every vehicle on the trade route is a rock with another picture, and a convoy is up to four rocks in a row. So the shield, the fire and the hits worked on traffic from the start.
- **Things can move without changing a pixel.** The glint across the title only changes colours. The letters are drawn in stripes, and each stripe turns white in turn. Every sprite uses one palette, so the letters the glint is passing switch to one of their own.
- **A tile is just numbers.** Each pixel is one hex digit, so a row of eight fits in one `u32`, and you can see the shape in the source. One digit also means at most 16 colours, and in sprites colour 0 is transparent.
- **Everything follows the screen.** Each frame, the game reads the controller, updates, describes the next picture and waits for the screen to finish. Speeds are counted per frame, so the game runs slower on 50 Hz European consoles.
- **A background is a loop.** It's 256 pixels high and starts over, so the launch tunnel's floor can rush past for ever without being redrawn. A hole in it comes back every lap, which is how the tunnel slowly turns into space.
- **A small background can be endless.** The platform and the empty space after it are 50 rows high, but the background only has 32. So each row is drawn just before it slides in at the top, over one that has just left at the bottom. Big scrolling levels work the same way.
- **A sprite can't rotate.** The floor plates that tumble through the air are three drawings, squashed more and more, and one of them mirrored.
- **A flash is only another palette.** When a rock hits, the rock and the lost parcels turn white. Their tiles don't change. The sprites switch to a palette where every colour is white, which takes two bits each.
- **Only what moves has to be a sprite.** The pile at the end can be more than 300 parcels, and the VDP has 80 sprites. So each parcel is a sprite while it falls, and is drawn on the background when it lands.
- **A firework can be 15 colour changes.** Sprillora's bursts are drawn once, fully expanded. Each pixel's colour number says when a spark passes it, so changing the colours in turn makes thousands of pixels fly outwards. Nothing moves. The title is written the same way, with numbers that follow the pen.
- **Light is a colour that several things share.** The roofs, the crowd's shoulders and the smoke in Sprillora each have a colour of their own in the town's palette. Setting them from the brightest burst lights up the whole town.
- **Tiles without priority can be water.** In shadow mode, the console halves the brightness where neither background has priority. Sprillora's reflections are the same tiles upside down, dimmed for free. The crowd stands there too, so its light had to be stronger.
- **One sprite colour is an order, not a colour.** In shadow mode, colour 14 in the last palette brightens whatever is behind it. That's the glare around each new burst.
- **Spread out heavy work.** Swapping a burst's tiles in one frame took up to 167% of it. In slices of six rows, while the rocket is on its way, the show's worst frame is 63%.
- **The same picture can be two things.** The title's letters become the paint on the launch tunnel's floor. They are the same sprites with the same tiles, and only the palette fades to other colours.
- **A rope has to pull back.** Everything on the rope glides freely until its link is tight, and then the link pulls equally on both ends. An earlier version only pulled the lower parcel. That made energy from nothing, and the end of the rope cracked like a whip in quick turns.
- **Right isn't always calm.** A real rope whips at its loose end too, so neighbours on ours also even out their speeds, as if it were a little stiff.
- **There are two processors.** The 68000 runs the game, while the Z80 plays the music almost for free.
- **A wall is cheaper as a background.** Mondrava once had customs, a wall across the whole screen with an opening that slid sideways. It would have needed at least ten sprites side by side, half of what the VDP can show on a line. Drawn on a background, it was free. But a background moves as one piece, so the game redrew the wall's three rows whenever the opening had moved eight pixels, and two sprites hid the jumps.
- **The music can be the clock.** The Z80 counts the frames it has played, so the first parcel in space falls on the tune's first beat, at 50 Hz too. But starting a tune only leaves the Z80 a message, and until it's read, the clock still shows the previous tune's time.
- **Wide sprites run out before many ones do.** Each line shows at most 20 sprites, but also at most 320 sprite pixels. Mondrava once had two stamps that were 224 and 160 pixels wide, and when they shared a few lines, the end of one was cut off.
- **The FM chip can be played by hand.** Tarn has no sound driver, because its tune follows the oars. The 68000 borrows the sound chip and writes each note itself, eight numbers at a time. The rest is the chip's own envelope, which rings for seconds without any help.
- **Silence has a last step.** The FM chip's output has only nine bits. A note that fades too slowly gets stuck on the smallest steps and turns into a faint buzz. Fading faster at the end hides it.
- **The processor can only multiply 16-bit numbers.** One innocent `u32` in Tarn's ripples called a helper routine for every strip of every boat. That and the colour mixing took a quarter of each frame until both were kept to 16 bits.
- **Rounding is a force.** Tarn's glide started at 244/256 of the push instead of all of it. At one stroke every ten seconds nobody could tell, but at five strokes a second it was a brake, and the boat stood almost still.
- **Mixed colours take detours.** Each colour has eight steps of red, green and blue. Darkening a grey can turn it green, because the three don't step down together. Yellow light fading into blue water also passes through green, unless it's sent another way.
- **The limits shape the design.** There is 64 KB of RAM and no floating point hardware. The screen shows at most 80 sprites, 20 on any one line, and only about 7 KB of graphics can be sent per frame. [Designing a game](docs/designing-a-game.md) has the full list, with measured costs.

- **The same time can hold different tempos.** A flight counts frames, not bars. 384 frames of intro is four bars at 150 BPM, but also exactly three at 112.5. That's how slow funk and a fast theme can fit the same rocks, docks and launch.
- **Two tunes can be one story.** The title music ends on E major, which wants to move to A minor, and the game's theme starts there. Pressing Start gives the answer the title was waiting for.
- **Epic is arrangement, not more channels.** The theme already used every channel we can, so it grows by changing what they play: a quiet breakdown, a key change and denser drums. Drum samples share one channel, so each hit cuts off the last. The crash cymbal is therefore noise from the PSG chip, which can ring while the drums play.

### The tools

- **[SGDK](https://github.com/Stephane-D/SGDK) does the heavy lifting.** It handles startup, controllers, text and the sound driver. When we counted the first version with music, only about a quarter of the used ROM was our own code and sound.
- **A new compiler can break old code.** Homebrew's GCC 16 miscompiled a loop in SGDK, so the sound driver landed one byte off in the Z80's memory. The npm build uses GCC 14.2, which doesn't have the problem.
- **[romdev](https://github.com/monteslu/romdev) replaced a hand-built toolchain.** It packages GCC and SGDK for npm. It's young and mostly one person's work, but the game is ordinary SGDK code, so only the build step depends on it.
- **The browser page is for quick checks.** Browsers can add input and sound delay, so judge game feel in a native emulator.

### Working with an AI agent

- **Text formats work well.** Music as MML and tiles as hex digits can be written, reviewed and diffed like code.
- **An agent can measure but not judge.** Recording each sound channel revealed a muddy bass and nearly inaudible hi-hats. Whether the tune is any good still takes a human.
- **"It builds" isn't "it's good".** A game made with [Drive16](https://github.com/chrissotraidis/drive16), an AI game builder, was judged ["essentially an Atari game"](https://github.com/chrissotraidis/drive16/blob/main/docs/2026-07-17-genesis-feel-gap.md): jerky movement, no sound effects, single-image sprites, the default font and a background that never scrolls. Mondrava now has smooth movement, sound, a drifting background and its own title lettering, but still fails on images and uses the default font for PRESS START.

## Known gaps

- All three have only run in one emulator, Genesis Plus GX. They're untested in others and on real hardware.
- Sprillora runs a sixth slower on 50 Hz European consoles, and it has no music.
- The build can't import images yet, only music and WAV files. It also compiles only `main.c`.
- Tarn has no title, only its first screen. Only its owner has playtested it so far.
- The rope doesn't affect how the ship flies, only how high up the screen it is.
- The song is still titled "Catch the Coins", from when you caught coins.

## Before sharing a build

The emulator inside `mondrava.html`, `sprillora.html` and `tarn.html` has a non-commercial licence. Check the [Genesis Plus GX](https://github.com/ekeeke/Genesis-Plus-GX) terms before publishing the page. The ROM doesn't contain the emulator.
