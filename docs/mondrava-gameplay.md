# Mondrava's gameplay

**You'll make it through. Your cargo might not.**

You fly for Mondrava, an interplanetary shipping company with a grand name and hopeless service. Cargo trails behind you on a long, heavy rope. You steer left and right, and that's all the controls there are.

This describes the game we're building towards, as of 25 December 2026. [What exists today](#what-exists-today) is much less. Everything else is a plan to be tested one step at a time.

## The rules

1. **Everything you touch sticks to the end of the rope,** ordered or not. The rope holds eight items.
2. **Rocks cut the rope where they hit.** Everything below the cut is lost. If a rock hits the ship, you lose the whole rope but fly on.
3. **The company wants the flashing one.** The corner shows the first ordered item missing from your rope. That item flashes among the rocks and keeps coming until you have it.

## What players discover

Nothing in the game explains these. They follow from the rules.

- What you catch first hangs closest to the ship, where it's safest.
- A long rope is hit more often. It also pushes the ship up the screen, so you see 0.9 seconds ahead instead of 1.7.
- The end of the rope catches things too, so you can swing it at something you just missed.
- Rocks are also scissors. You can swing junk into one to get rid of it.

## A flight

A flight lasts one lap of the music, about 80 seconds.

1. **Launch.** You burst out of the collapsing tunnel with a few fruits in tow. It's different every time, so that it's still fun the 100th time.
2. **The asteroid field.** It's put together from shuffled rock formations that always leave a way through for a careful pilot with a full rope. The rocks thin out when the music calms down and close in when it rises.
3. **The platform.** You reach it at the music's climax. It shows what was ordered next to what arrived, and slams down a stamp.

You can't fail a flight, and there is no score.

## The comedy

The ship flies beautifully, and everything behind it is a disaster. The company never notices.

- **Losing cargo is slapstick.** You got through, and then you watch the rest not make it. The corner calmly asks for the same cherry again.
- **The stamp is always the same.** Whatever is left on the rope, it's a huge, proud DELIVERED. If nothing arrived, it's DELIVERED (ELSEWHERE).

The jokes are in what happens to the cargo, not in special joke items.

## What makes it impressive

The rope is the special effect.

- **The cut.** The game freezes for a moment, then the lost cargo tumbles away, still tied together and swinging.
- **The catch.** A new item slides down the rope, bumping the others on its way.
- **The band.** The more you tow, the fuller the music. Lose the cargo and the sparkle goes with it. SGDK can set the volume of the PSG chip separately, and that chip plays the arpeggios and hi-hats.

## The journey

It takes 10-15 minutes, about seven flights, and it ends. The rules stay the same while the orders get longer and the rocks denser. Along the way, customs is a gate that slides sideways while your rope is still passing through.

## Build order

One playable step at a time. Stop and rethink if a step doesn't pass.

1. **Rocks that cut the rope,** and the lost cargo tumbling away. *You can say why you lost each item, and you want another go.*
2. **The end of the rope catches.** *You swing it on purpose.*
3. **One whole flight** with an order and a platform. The score and the boost go. *It feels finished.*
4. **More flights,** customs and the ending. *The last flight is hard without any new rules.*

Step 1 needs about eight rocks on screen. A single rock proves nothing, because cargo follows the ship's path and nearly always clears it.

## Open questions

- **Is it fun to protect a long rope while watching for rocks ahead?** This is the biggest risk, and step 1 answers it.
- What happens when you touch a ninth item? Suggestion: it knocks the last one off, where you can see it.
- Can players tell the fruits apart at 8x8 pixels? The cherry and the strawberry are both small and red.
- What is the ending? It should grow from what turns out to be funny, and use what you actually delivered.

## What exists today

- **The launch,** in time with the drums and different each time. Smashed parcels put fruit on the rope.
- **The rope,** with up to eight fruits, heavy and slow to swing. Only the ship catches.
- **A boost and a score,** which will both go.

There are no rocks, orders or platforms, and nothing can be lost.

## Why it looks like this

We ran the rope's physics with simulated pilots and about eight small rocks on screen. That shows where skill matters, not what is fun.

| Full rope, small rocks | Rocks that hit cargo, per minute |
|---|---|
| The pilot only protects the ship | 18 |
| The pilot protects the rope too | 1 |

The simulation also showed that the end of a full rope can always save a near miss of up to 16 pixels.

Ideas we dropped, and why:

- **Extra items as protection.** An item's risk depends mostly on how far it hangs from the ship, not on what hangs below it.
- **The score.** It would only tell players to grab everything.
- **The boost.** It's older than the rope, and its bar sits where the order goes.
- **Power-ups.** Steadier ropes, shields and bundled cargo weaken the one problem that makes the game interesting.
- **Odd items with habits,** such as a goose and a piano. They didn't seem fun enough to be worth their extra rules.
- **Bigger cargo, five items at 16x16 pixels.** It was mostly for the odd items, and the rope would have needed retuning.
