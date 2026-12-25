# Mondrava's gameplay

**You'll make it through. Your cargo might not.**

You fly for Mondrava, an interplanetary shipping company with a grand name and hopeless service. Parcels trail behind you on a long, heavy rope. You steer left and right, and that's all the controls there are.

This describes the game we're building towards, as of 25 December 2026. [What exists today](#what-exists-today) is much less. Everything else is a plan to be tested one step at a time.

## The rules

1. **Everything you touch sticks to the end of the rope,** ordered or not. The rope holds eight parcels.
2. **Rocks cut the rope where they hit.** Everything below the cut is lost. If a rock hits the ship, you lose the whole rope but fly on.
3. **The company wants the flashing one.** The corner shows the first ordered parcel missing from your rope. That parcel flashes among the rocks and keeps coming until you have it.
4. **Touch to hand over.** At the end of the flight, every parcel that touches the platform's hatch is delivered. The ship touching it isn't enough.

Parcels come in four clear colours, each with its own mark for players who can't tell the colours apart.

## What players discover

Nothing in the game explains these. They follow from the rules.

- What you catch first hangs closest to the ship, where it's safest.
- A long rope is hit more often. It also pushes the ship up the screen, so you see 0.9 seconds ahead instead of 1.7.
- The end of the rope catches things too, so you can swing it at something you just missed.
- Rocks are also scissors. You can swing junk into one to get rid of it.

## A flight

A flight lasts one lap of the music, about 80 seconds.

1. **Launch.** You burst out of the collapsing tunnel with a few parcels in tow. It's different every time, so that it's still fun the 100th time.
2. **The asteroid field.** It's put together from shuffled rock formations that always leave a way through for a careful pilot with a full rope. The rocks thin out when the music calms down and close in when it rises.
3. **The handover.** At the music's climax the rocks clear, the ship slows down and the platform slides in, with a wide hatch in its floor. You get one pass.
   - Fly in straight and the whole rope follows you across the hatch. Come in swinging and half of it sails past.
   - Parcels drop in one at a time, and the ordered ones are ticked off. The rope itself stays, so the rest keep swinging as before.
   - The platform takes parcels nobody ordered too, without noticing.
4. **The stamp.** You see what was ordered next to what arrived, and the stamp slams down.

You can't fail a flight, and there is no score.

## The comedy

The ship flies beautifully, and everything behind it is a disaster. The company never notices.

- **Losing cargo is slapstick.** You got through, and then you watch the rest not make it. The corner calmly asks for the same blue parcel again.
- **The stamp is always the same.** Whatever reached the hatch, it's a huge, proud DELIVERED. If nothing did, it's DELIVERED (ELSEWHERE).

The jokes are in what happens to the cargo, not in special joke items.

## What makes it impressive

The rope is the special effect.

- **The cut.** The game freezes for a moment, then the lost cargo tumbles away, still tied together and swinging.
- **The catch.** A new parcel slides down the rope, bumping the others on its way.
- **The band.** The more you tow, the fuller the music. Lose the cargo and the sparkle goes with it. SGDK can set the volume of the PSG chip separately, and that chip plays the arpeggios and hi-hats.

## The journey

It takes 10-15 minutes, about seven flights, and it ends. The rules stay the same while the orders get longer and the rocks denser. Along the way, customs is a gate that slides sideways while your rope is still passing through.

## Build order

One playable step at a time. Stop and rethink if a step doesn't pass.

1. **Parcels instead of fruit.** In the launch tunnel they stick to the rope instead of being smashed. *You can tell the colours apart while flying.*
2. **Rocks that cut the rope,** and the lost cargo tumbling away. *You can say why you lost each parcel, and you want another go.*
3. **The end of the rope catches.** *You swing it on purpose.*
4. **One whole flight** with an order, a handover and a stamp. The score and the boost go. *It feels finished, and a missed parcel is your own fault.*
5. **More flights,** customs and the ending. *The last flight is hard without any new rules.*

Step 2 needs about eight rocks on screen. A single rock proves nothing, because cargo follows the ship's path and nearly always clears it.

## Open questions

- **Is it fun to protect a long rope while watching for rocks ahead?** This is the biggest risk, and step 2 answers it.
- Is it funny or annoying to miss the hatch after a whole flight? It should start out wide enough that it's hard to miss everything.
- What happens when you touch a ninth parcel? Suggestion: it knocks the last one off, where you can see it.
- What is the ending? It should grow from what turns out to be funny, and use what you actually delivered.

## What exists today

- **The launch,** in time with the drums and different each time. Smashed parcels put fruit on the rope.
- **The rope,** with up to eight fruits, heavy and slow to swing. Only the ship catches.
- **A boost and a score,** which will both go.

The cargo is still fruit. There are no rocks, orders or platforms, and nothing can be lost.

## Why it looks like this

We ran the rope's physics with simulated pilots and about eight small rocks on screen. That shows where skill matters, not what is fun.

| Full rope, small rocks | Rocks that hit cargo, per minute |
|---|---|
| The pilot only protects the ship | 18 |
| The pilot protects the rope too | 1 |

The simulation also showed that the end of a full rope can always save a near miss of up to 16 pixels.

Ideas we dropped, and why:

- **Fruit as cargo.** It was left over from an earlier catching game and had nothing to do with a shipping company. Colours are also easier to tell apart than an 8x8 cherry and strawberry.
- **A platform that takes everything by itself.** You would only watch. Now the handover is the last test of flying with a rope.
- **Extra items as protection.** An item's risk depends mostly on how far it hangs from the ship, not on what hangs below it.
- **The score.** It would only tell players to grab everything.
- **The boost.** It's older than the rope, and its bar sits where the order goes.
- **Power-ups.** Steadier ropes, shields and bundled cargo weaken the one problem that makes the game interesting.
- **Odd items with habits,** such as a goose and a piano. They didn't seem fun enough to be worth their extra rules.
- **Bigger cargo, five items at 16x16 pixels.** It was mostly for the odd items, and the rope would have needed retuning.
