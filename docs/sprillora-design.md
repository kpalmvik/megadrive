# Sprillora: a firework show for the Mega Drive

**Sprillora** is a Mega Drive ROM in [`sprillora/`](../sprillora/). It is a tech demo, not a game: a night-time firework show over a harbour town, about 90 seconds long, that loops forever. Success means that someone who knows the console asks "how is it doing that?", and someone who doesn't just keeps watching.

This was the plan before it was built, and now describes what was built and why. Read it before changing the show, and [the guide on designing for this console](designing-a-game.md) for the limits.

## What the viewer sees

A dark harbour, seen from behind the crowd on the quay. Houses on both sides, a church spire, open water in the middle, a tiny ship on the horizon.

1. **The title.** The rocket from the ship becomes a sparkler that writes "Sprillora" across the sky. It fades, and it's silent: dark town, a few lit windows, water lapping. Then one rocket goes up. One burst.
2. **The show builds.** More bursts, more colours, different shapes. Each one lights the rooftops and the crowd in its own colour and is mirrored in the water.
3. **Finale.** The densest few seconds the console can hold at full speed. The whole town is lit. Then a breath, and gold rain over the whole sky.
4. **Dark again.** Smoke, silence. Then one small rocket rises from the ship. Loop, so that rocket is also the one that writes the title.

There is no text except the title, in its own lettering. There is one control: any button launches an extra rocket. Don't explain it on screen. If the show can spare a palette, the rocket becomes a real burst. If not, it goes off as a handful of sprites. The show's own bursts always come first.

## The central trick

Don't build the bursts from sprites. The limit of 20 sprites per line makes dense bursts fall apart: a test with 64 sparks plus a sprite-based light broke up visibly and took about 47% of a frame.

Draw each burst once, in background tiles, fully expanded. Let each pixel's colour index say **when** it lights up: 1 near the centre, 14 near the rim, 15 for the twinkling tips. Animate only the palette. Each index goes from sky colour to white, then through the burst's colours and back to sky. Thousands of pixels appear to fly outwards for the cost of 15 colour changes.

The title works the same way, but there the numbers follow the pen. It needs more than 15 steps, so it is three pieces side by side with a palette each.

Measured over a whole lap in Genesis Plus GX (NTSC):

| | The show | Hammering the button |
|---|---|---|
| Average frame | 20.5% | 29.9% |
| Heaviest frame | 62.6% | 70.8% |
| Most sent to the video chip in a frame | 4.4 KB | 4.5 KB |
| Most sprites on a line, of 20 | 10 | 17 |
| Most sprite pixels on a line, of 320 | 272 | 304 |

All art fits in video memory at once, 1,333 tiles of about 1,425, so nothing is loaded during the show. The heavy part is instead to write which tile goes where. A whole swap in one frame took up to 167% of it. Now old tiles are cleared as soon as a burst has burnt out, and new ones are placed six rows per frame while the rocket is on its way. That's why a palette needs 12 dark frames between two bursts.

What makes it work, and what breaks it:

- **Unlit pixels must match the sky exactly.** They are opaque. If the sky flashes, they must flash with it. For the same reason, a gradient sky can't run behind a burst. Keep the sky flat there and put any gradient near the horizon.
- **Each burst needs its own palette while it is lit.** Palette 0 belongs to the town, which leaves three independent bursts at a time. Bursts that share a palette fire together, which is useful for the finale. In the show table, that is a burst with a twin.
- **Bursts can't overlap on the same plane.** Each owns a rectangle of tiles. A burst can be anywhere, even partly outside the picture, as long as its tiles are free. The tests say if two collide.
- **Mirror the art left to right.** It halves the tiles, and fireworks forgive symmetry. Don't mirror top to bottom, because gravity should show. The ring is the exception: it is tilted, and looks the same turned upside down.
- **Start fast, slow down.** Space the lighting times so the burst jumps out and then hangs. Even spacing looks like a loading spinner.

## The rest of the picture

- **Water:** use the same tiles, flipped vertically, below the horizon. They share the palette, so the reflection animates by itself. Turn on shadow/highlight mode and give those tiles low priority on both planes to draw them at half brightness. Ripple them with line scrolling. Precompute the ripple: calculating it every frame cost 33% in an early test. It is now a table in the ROM, copied straight to the video chip.
- **The mirror is a lie.** A true reflection of a high burst would be hidden behind the crowd, so the bursts are mirrored four rows higher up than they should be.
- **Town light:** reserve colours in palette 0 for roof edges to the left and right, walls, shoulders and smoke. Set them from the brightest burst on screen, and let them fade with it. The side furthest from the burst gets less. The crowd stands where the console halves the brightness, so its colour has to be stronger. This does more for the illusion than extra sparks.
- **Sprites:** save them for what tiles can't do, such as rising rockets, a few falling embers, drifting smoke and the ship. Keep them spread out vertically. The glare around a new burst is also sprites, in a colour that tells the console to brighten what is behind.
- **Variety:** nine shapes: peony, pompom, willow, ring, palm, crossette, heart, glitter and fountain. A new shape is only a new way of numbering the pixels. The finale's salute has the peony's tiles, but burns faster so that it can fire more often.
- **Crowd:** small signs of life, such as a raised arm or a child on someone's shoulders. A few tile swaps are enough. Each third of the crowd raises its arms in its own time.

## Sound

Sound is half the effect, so don't leave it until the end.

- **Delay the boom.** Light arrives before sound. It comes 13 frames after the flash for a big burst and 24 for a small one, which reads as further away. It costs nothing and gives the scene its size.
- **Use samples** for the launch whistle, the boom, the crackle, the sparkler and the crowd. Generate them with a script, so that no licensed material is needed.
- **Three sample channels exist.** The whistle and the crowd share one, big booms have one, and small booms share the last with crackle and sparkler. A boom may cut off a crackle, never the reverse. The lapping water is noise from the PSG chip, so it takes no channel.
- **Start without music.** Silence between bursts is part of the show. Whether it should have music is still open.

## Working on it

- **The art comes from scripts.** `npm run art` runs the ones in `res/`, which write `art.h` and the WAV files. Never edit those by hand. The build turns the WAV files into C arrays, and you can also listen to them.
- **The show is a table of events** in `show.h`: frame, palette, shape, colours, place, sound. Tuning it should never mean touching the engine.
- **A lap is 5,376 frames.** The ripple repeats every 256, so a multiple of that makes every lap look the same, which can be tested. The random numbers also start over with each lap.
- **Don't lower the quality of the single burst.** Everything else is repetition.

## What must stay true

`npm test` checks the first five, with and without someone hammering the button where that matters. `npm run measure` finds the heaviest frames.

- No dropped frames over a full loop, finale included. Look at the worst frame, not the average, and aim to stay under 70%.
- Less than 7 KB sent to the video chip in any frame.
- No missing sprites, no bursts cut off, and no visible rectangles around unlit bursts.
- The loop runs for ten minutes without drifting or crashing.
- The button works at any moment, including during the finale, without breaking the rules above.
- No flicker or coloured dots. Nothing tests this, so look at recorded frames.

## Still open

- **No real console has been involved so far.** Shadow/highlight mode, colour changes and sample playback are worth testing on one.
- **The sound is measured, not heard.** Levels and timing are right on paper. The cheer may be too quiet.
- **50 Hz consoles** run the show a sixth slower.
- **Whether it is impressive** is for the owner to say.
