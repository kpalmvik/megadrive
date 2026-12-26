# Mondrava's gameplay

**You'll make it through. Your cargo might not.**

You fly for Mondrava, an interplanetary shipping company with a grand name and hopeless service. Parcels trail behind you on a long, heavy rope. You steer left and right, and that's all the controls there are.

This describes the game we're building towards, as of 26 December 2026. All of it is [built](#what-exists-today), but only the first step has been judged by playing. The rest is a guess until then.

## Goals

- **Simple and intuitive.** Someone who is handed the controller and told nothing understands the game by playing it.
- **Fun and engaging.** You want another go, and when you lose something you know it was your own doing.
- **Impressive and cool.** It should look and sound like more than you'd expect from a Mega Drive, mostly thanks to the rope.
- **Quirky and crazy.** The tone matters as much as the rest.

When in doubt, take something away. A new idea has to make one of these better without adding a rule.

## Not goals

- **No weapons or enemies.** Rocks and your own rope are trouble enough.
- **No losing.** There are no lives, no game over and no score. A bad flight ends with a poor delivery, not a restart.
- **No upgrades, power-ups or extra buttons.**
- **No explaining.** There's no tutorial, and no text you have to read to play.
- **No joke items.** The comedy comes from ordinary parcels and an oblivious company.
- **No long game.** One short journey with an ending, not endless play.

## The rules

1. **Everything you touch sticks to the end of the rope,** ordered or not. The rope holds eight parcels.
2. **Rocks cut the rope where they hit.** Everything below the cut is lost. If a rock hits the ship, you lose the whole rope but fly on.
3. **The company wants the flashing one.** The corner shows the first ordered parcel missing from your rope. That parcel flashes among the rocks and keeps coming until you have it.
4. **Touch to hand over.** At the end of the flight, every parcel that touches the platform's hatch is delivered. The ship touching it isn't enough.

Parcels come in four clear colours, each with its own mark for players who can't tell the colours apart: red with tape, blue with string, yellow with a strap and green with a label.

These details fill in the gaps. They're suggestions until we've tried them:

- An order is a list of colours, such as two blue and one red. Only the number of each colour counts, not their order on the rope.
- Any parcel of the right colour counts, including those from the launch tunnel.
- When you have everything, the corner shows the platform instead. From then on, you only have to keep it.
- Lost parcels are gone. You can't catch them again as they tumble away.
- Only the ship and the last parcel on the rope catch things, not the ones in between.
- A ninth parcel knocks off the last one, where you can see it.
- Each flight starts with an empty rope, before the tunnel.

## What players discover

Nothing in the game explains these. They follow from the rules.

- What you catch first hangs closest to the ship, where it's safest.
- A long rope is hit more often. It also pushes the ship up the screen, so you see 0.9 seconds ahead instead of 1.7.
- The end of the rope catches things too, so you can swing it at something you just missed.
- Rocks are also scissors. You can swing junk into one to get rid of it.

## A flight

A flight lasts one lap of the music, about 80 seconds.

1. **Launch.** You burst out of the collapsing tunnel with a few parcels in tow. It's different every time, so that it's still fun the 100th time, and it shows what you are here to do.
2. **The asteroid field.** It's different every time, put together from shuffled rock formations that always leave a way through for a careful pilot with a full rope. The rocks thin out when the music calms down and close in when it rises.
3. **The handover.** At the music's climax the rocks clear, the ship slows down and the platform slides in, with a wide hatch in its floor. You get one pass.
   - Fly in straight and the whole rope follows you across the hatch. Come in swinging and half of it sails past.
   - Parcels drop in one at a time, and the ordered ones are ticked off. The rope itself stays, so the rest keep swinging as before.
   - The platform takes parcels nobody ordered too, without noticing.
4. **The stamp.** You see what was ordered next to what arrived, and the stamp slams down.

## The comedy

The ship flies beautifully, and everything behind it is a disaster. The company never notices.

- **Losing cargo is slapstick.** You got through, and then you watch the rest not make it. The corner calmly asks for the same blue parcel again.
- **The stamp is always the same.** Whatever reached the hatch, it's a huge, proud DELIVERED. If nothing did, it's DELIVERED (ELSEWHERE).

## What makes it impressive

The rope is the special effect.

- **The cut.** The game freezes for a moment, then the lost cargo tumbles away, still tied together and swinging.
- **The catch.** A new parcel slides down the rope, bumping the others on its way.
- **The band.** The more you tow, the fuller the music. Lose the cargo and the sparkle goes with it. SGDK can set the volume of the PSG chip separately, and that chip plays the arpeggios and hi-hats.

## The journey

It takes ten minutes, seven flights, and it ends. The rules stay the same while the orders get longer and the rocks denser. Along the way, customs is a gate that slides sideways while your rope is still passing through.

**The ending is the proud pile.** Every parcel that reached a hatch rains down into one pile, large or small, and the pile gets the same stamp as always. There's nothing to steer. If nothing ever arrived, the empty floor gets DELIVERED (ELSEWHERE).

## Build order

One playable step at a time. Stop and rethink if a step doesn't pass.

1. **Parcels instead of fruit** (built). In the launch tunnel they stick to the rope instead of being smashed. *You can tell the colours apart while flying.*
2. **Rocks that cut the rope,** and the lost cargo tumbling away (built, not judged yet). *You can say why you lost each parcel, and you want another go.*
3. **The end of the rope catches** (built, not judged yet). *You swing it on purpose.*
4. **One whole flight** with an order, a handover and a stamp (built, not judged yet). *It feels finished, and a missed parcel is your own fault.*
5. **More flights,** customs and the ending (built, not judged yet). *The last flight is hard without any new rules.*

Step 2 has about eight rocks on screen. A single rock proves nothing, because cargo follows the ship's path and nearly always clears it. With a full rope in the finished step, a simulated pilot who only protects the ship was hit about 12 times a minute, and one who protects the rope too about once. If it feels too empty or too crowded, change `density` in `main.c`.

The owner decides whether a step passes. It also helps to hand the controller to someone new, say nothing, and ask "What just happened?" after their first cut. If they can't answer, make the cut clearer before judging whether the game is fun.

## Open questions

- **Is it fun to protect a long rope while watching for rocks ahead?** This is the biggest risk. Step 2 is built, so now it can be answered by playing.
- Is it funny or annoying to miss the hatch after a whole flight? It should start out wide enough that it's hard to miss everything.
- Does the same tune wear out after seven flights?
- Is customs clear the first time you meet it? The first one is slow on purpose.
- Is the pile a good enough ending, or does it need one more joke?

## What exists today

- **The launch,** in time with the drums and different each time. Whatever you touch in the tunnel sticks to the rope.
- **The rope,** with up to eight parcels, heavy and slow to swing. The ship and the end of the rope catch. What the ship catches slides down the rope and bumps the others. A ninth parcel knocks off the last one.
- **The ship,** a worn-out freighter mended with whatever was lying around. It looks 16 pixels wide, but only the 8x8 in the middle can be hit.
- **The band.** The arpeggios and hi-hats get louder with every parcel on the rope.
- **The parcels,** in all four colours. A stray one falls past now and then.
- **The rocks,** in seven formations in random order along a lane that is always clear. They follow the music. A simulated pilot who protects the rope got through three whole flights without a hit, and one who only protects the ship was hit 7-12 times per flight.
- **The order.** The corner shows what is missing, and that parcel flashes and keeps falling. When nothing is missing, the corner shows the platform.
- **The cut.** The game freezes for a sixth of a second with the rock and everything it takes in white. Then the lost cargo tumbles away and the ship sinks back down. Each rock only hits once.

- **The handover.** The platform slides past at the climax. Its hatch is 64 pixels wide, which is forgiving: only slow, wide swings make you miss. Then the ship flies off.
- **The stamp.** A delivery note shows what was ordered next to what arrived, and calls what nobody ordered a bonus. The stamp slams down on a bar line, and the next flight starts when the tune ends.

- **The journey.** Seven flights, in `flightPlans` in `main.c`. The orders grow from three to seven parcels, the rocks get denser and the hatch narrower.
- **Customs,** from the third flight. The opening is 64 pixels wide, and its speed decides how hard it is. Up to half a pixel per frame the rope usually just follows the ship through. At ¾, reaching the opening at the last moment costs 1-3 parcels, and at 1, the fastest we use, about 3. Wherever the ship is, it has a third of a second to react and still reach the opening.

`npm run measure` shows how hard each flight is. In three rounds, the pilot who only protects the ship was hit 5-11 times in the first two flights and 9-14 times in the rest. The curve is flatter than the plan wants, even though the number of rocks on screen rises evenly from 5 to 8. The pilot who protects the rope was hit at most once per flight. It never tires or panics, so it shows that there is a way through, not that the last flight is easy.

- **The ending.** The pile builds up in time with the theme, which plays on after the last flight and gets fuller with every parcel. In two whole journeys, the pilot who protects the rope ended with 56 parcels, which is all there's room for, and the one who doesn't with 16. Pressing Start leads back to the title screen.

## Why it looks like this

We copied the rope's physics into a throwaway script, which isn't in the repo, and let simulated pilots fly through about eight randomly placed 16x16 rocks on screen. That shows where skill matters, not what is fun.

| Full rope, small rocks | Rocks that hit cargo, per minute |
|---|---|
| The pilot only protects the ship | 18 |
| The pilot protects the rope too | 1 |

It also showed:

- **A longer rope is harder by itself.** A pilot who only protects the ship loses cargo to 4 rocks a minute with two items, 10 with four and 18 with eight. The game can get harder without new rules.
- **The end of the rope is worth using.** It could always save a near miss of up to 16 pixels.
- **Slow weaving swings the rope, quick wiggling doesn't.** The end of a full rope can reach 60-75 pixels to the side of the ship.
- **There's a limit to how dense the field can be.** With fourteen 32x32 rocks on screen, even the ship was hit 4-6 times a minute.

And for the hardware:

- **It fits.** With a full rope and twelve 32x32 rocks, the worst frame took 48% of the time available. The finished game uses more: about 85% in the fullest frames among the rocks and 94% in the busiest launches, but no frames are dropped. There isn't room for much more at once.
- **The VDP shows 20 sprites per line.** The ship and a full rope use up to 9 of them, which leaves 11 for rocks and loose parcels.

Ideas we dropped, and why:

- **Fruit as cargo.** It was left over from an earlier catching game and had nothing to do with a shipping company. Colours are also easier to tell apart than an 8x8 cherry and strawberry.
- **A platform that takes everything by itself.** You would only watch. Now the handover is the last test of flying with a rope.
- **Extra items as protection.** An item's risk depends mostly on how far it hangs from the ship, not on what hangs below it.
- **The score.** It would only tell players to grab everything.
- **The boost.** Double speed for a second. It was older than the rope, and its bar sat where the order goes. It also made the rope swing almost flat, which used 17 of the 20 sprites on a line.
- **Power-ups.** Steadier ropes, shields and bundled cargo weaken the one problem that makes the game interesting.
- **Odd items with habits,** such as a goose and a piano. They didn't seem fun enough to be worth their extra rules.
- **Bigger cargo, five items at 16x16 pixels.** It was mostly for the odd items, and the rope would have needed retuning.
