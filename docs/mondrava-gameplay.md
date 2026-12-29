# Mondrava's gameplay

**You'll make it through. Your cargo might not.**

You fly for Mondrava, an interplanetary shipping company with a grand name and hopeless service. Parcels trail behind you on a long, heavy rope. You steer left and right, and that's all the controls there are.

This describes the game we're building towards, as of 26 December 2026. A first version is [built and played](#what-exists-today). It works, but it's boring, so the plan has changed. Everything marked *new* is an idea that isn't built or tested yet. The owner wants shifting asteroids, drop-offs along the way, powers and less epic music. How they work in detail is only a suggestion.

## What the first playtest showed

The owner played the whole journey. The controls are responsive, nothing lags, and catching and swinging feel right. The best parts are **swinging the rope** and **the cuts and near misses**. The rest is "a 30 minute chore to drive through the countryside". It really lasts ten minutes.

- **You're done before it starts.** The hangar throws a parcel at you about every half second, so the order is often complete before you reach space.
- **After that you can only lose.** There's nothing to gain, and a lost parcel is sent again for free. The rope is the best thing in the game, but only a weakness to protect.
- **The best move is to sit still.** A simulated pilot who only moves to fetch what's missing or avoid a rock kept still for 95% of the first flight, 84% of the third, 78% of the fifth and 56% of the seventh.
- **It repeats.** Flights differ in numbers, not in what you see or do. The music repeats even more.
- **The hangar explodes for no visible reason.**

What's missing is tension: something has to be at stake, and there must be a reason to move.

## Goals

- **Simple and intuitive.** Someone who is handed the controller and told nothing understands the game by playing it.
- **Fun and engaging.** You want another go, and when you lose something you know it was your own doing.
- **Tense.** There's always something to win by taking a risk, and something you'd hate to lose. *New.*
- **Impressive and cool.** It should look and sound like more than you'd expect from a Mega Drive, mostly thanks to the rope.
- **Quirky and crazy.** The tone matters as much as the rest.

When in doubt, take something away. A new idea has to make one of these better, preferably without adding a rule.

## Not goals

- **No weapons.** Everything out there is just on its way somewhere, and your own rope is trouble enough. A [thief](#other-ideas-from-the-owner) would be the first real enemy.
- **No losing.** Being rethought since [levels got a goal](#levels-with-a-goal). There are no lives, no game over and no score. A bad flight ends with a poor delivery, not a restart. But this went too far when nothing you did mattered. The company shouldn't notice what you lose. You should.
- **No extra buttons.** We tried one for calling a hatch, and it stuck out.
- **No explaining.** There's no tutorial, and no text you have to read to play.
- **No joke items.** The comedy comes from ordinary parcels and an oblivious company.
- **No long game.** One short journey with an ending, not endless play.

## The rules

1. **Everything you touch sticks to the end of the rope,** wanted or not. The rope holds eight parcels.
2. **Rocks cut the rope where they hit.** Everything below the cut comes loose. If a rock hits the ship, you lose the whole rope but fly on.
3. **Rocks move by themselves.** *New.* Each one has its own speed and direction.
4. **Touch to hand over.** Every parcel that touches a hatch is delivered. The ship touching it isn't enough. *New:* there are hatches all along the way, not only at the end.
5. **More is better.** *New.* Nobody asks for a certain parcel. You take what you can get and try to hold on to it.
6. **Three alike in a row give a power.** *New.* You have it until fewer than three are left.

Parcels come in four clear colours, each with its own mark: red with tape, blue with string, yellow with a strap and green with a label. On the first flight, the colour decides [which power](#powers) three of them give.

### Shifting asteroids

*New.* In the first version, every rock falls at the same speed as the parcels, so the field is a picture that scrolls past. You read it once, and then you're done. With their own speeds, gaps open and close while you're on your way into them.

This gives up a promise: there will no longer be a lane that is always clear. That lane only works when nothing shifts, and it's also why sitting still pays off. The new promise is that **you can always see it coming**:

- Each rock keeps a steady speed and direction, so you can judge where it's going.
- Some fall faster than others, and some drift sideways.
- None is too fast to react to. With a full rope, you see about a second ahead.

**Built on the first flight, and passed.** The owner found the rocks great and that flight much more fun than before. Every flight has them now. How it works:

- A rock falls at 1.5 to 2.5 pixels per frame, where parcels fall at 2, and drifts up to 0.75 to either side. With a full rope, the fastest one gives 45 frames of warning.
- **About one rock in three is aimed at where the ship is when it appears.** Without that, a ship parked at the right edge was hit only six times in a test flight. A rock never turns, so moving out of its way is always enough.
- There are about five rocks on screen, as before, so that the playtest was about shifting and not about density.
- Rocks pass over each other when their paths cross.

| First flight, simulated pilots | Formations | Shifting |
|---|---|---|
| Hits if the ship never moves | 2-17 | 42-55 |
| Hits if the pilot protects the rope and moves only when it has to | 0 | 1-2 |
| How much of the time that pilot sits still | 93-99% | 71-79% |
| Hits if the pilot only protects the ship | 5-10 | 6-8 |

If it's still too easy to sit still, change `rockGap` in `flightPlans`. At 6 instead of 28 there are nearly ten rocks on screen. The pilot who moves only when it has to then sits still 50-62% of the time and is hit 2-4 times.

### Drop-offs along the way

*New.* A hatch slides past every 20 seconds or so. Each time you choose: hand over what you have, or go for a longer rope and risk it all.

- Parcels keep coming, because you keep handing them over.
- A cut isn't the end. If you're quick, you can catch a parcel or two before they're gone.

**The hatches are built on the first flight, and passed.** The owner thinks they're great, but the first ones, about three times as large, were way too big. It isn't too much to watch. Each one had an order of its own, but that didn't matter in the slightest: the owner dropped off whatever was on the rope. That makes it a game of hoarding, like Sonic's rings, not of finding the right key for the right door. So the orders are gone from this flight. How the hatches work:

- **Hatches are hard to reach.** They are small docks, with a hatch of 24x24 pixels, at the edge farthest from the ship, so you have to cross the field with your whole rope. While one is near, about one rock in six is on its way to it, besides those aimed at you. A doorbell rings a second and a half before it appears, and then you have two more seconds until the hatch reaches a ship with a full rope.
- Two hatches come 20 seconds apart, and the big platform at the end works as a third. All three give points.
- When a hatch has passed, what's left on the rope moves up to close the gaps, and the ship sinks back.

A simulated pilot who dodges rocks on the way got about 70% of its parcels into the hatches and was hit 0-2 times per flight. One who flies straight there lost most of its cargo first, with one or two hits per visit. When half of the rocks went for the hatch, that failed almost every time. `ROCKS_PER_ROCK_TO_HATCH` sets how many do.

**Saving loose cargo is built too,** but it has been too hard, too easy and then changed again on 29 December 2026. What a rock cuts off is shoved aside and falls out of sight in about a second. After half a second, the ship and the end of the rope can catch it again, one parcel at a time. *Not playtested.*

| Saved of what was cut off, simulated pilots: 16 cuts before, 36 now | Before | Now |
|---|---|---|
| Goes after it within a quarter of a second | 92% | 34% |
| Goes after it within 0.7 seconds | 94% | 19% |
| Never moves | 10% | 14% |

The earlier version popped up before it fell, to give people time to react. With that, hitting a rock on purpose was a free way to reshuffle the rope. Four parcels come loose in an average cut, so now you save one or two if you're quick. If that's too hard, lower `DRIFT_PUSH`. If too much comes back by itself, raise `SHOVE_SPEED`.

**A full rope can't save anything,** so the parcel that a ninth one pushes out is gone. It used to bounce off the rope, and you could keep it in the air, take a new power and catch it again.

### Powers

*New.* Three parcels of the same colour in a row, anywhere on the rope, give the ship a power. You have it from the moment you catch the third one, and for as long as three of them hang together. A cut, a hatch or a ninth parcel can take it away. A gleam runs down the ones that give it. On a full rope, a new three lasts for about five more catches, until the first of them is pushed out.

**Getting one is as clear as getting cut.** When the third parcel has slid down to the other two, the game stops for a quarter of a second. The three swell to twice their size, first white and then in their own colour, and what they give is there at the same moment. The owner could tell the powers apart without this, but doubted that someone new could. It doesn't happen in the launch tunnel, which follows the drums. Three that were caught there count in space.

**Built on the first flight.** The ground rules are the owner's:

- **Blue is a shield** around the ship. Rocks crack against it into two splinters that fly out sideways. It never wears out, but it doesn't protect the rope, and the splinters can cut it.
- **Red is fire** around the rope. Rocks bounce off it. It burns from the ship to the last of the red ones, so what you catch after that hangs unprotected. It doesn't protect the ship.
- **Green is a magnet.** Falling parcels and loose cargo within 96 pixels are pulled towards you, but stop about a ship's width away, so you have to steer the last bit yourself. Loose cargo is only pulled when there's room for it.
- **Yellow calls a hatch.** A dock comes at the edge farthest from you when you catch the third one, or as soon as another dock has passed. The hatch takes the yellow ones too, so they're usually used up. Three yellow only call once, however long you hold on to them. There's room for three calls per flight on the delivery note, and none towards the end, when the platform is on its way. At first, a blinking A in the corner told you to press a button. The owner saw it in time, but it stuck out.

**Three in a row have to be likely enough to go for.** If every colour is random, only 28% of full ropes have three alike in a row. So one parcel in three matches the end of the rope, and the others are random. A simulated pilot who goes for what matches then gets about three powers per flight. `PARCELS_PER_MATCH` sets how many match. It's the first thing to change if powers are too rare or too common.

| First flight, simulated pilots, average of eight | Hits | Lost parcels | Delivered |
|---|---|---|---|
| Only protects the ship, goes for matching colours | 7.8 | 21 | 9 |
| The same, without powers | 9.1 | 29 | 8 |
| Protects the rope, goes for matching colours | 1.8 | 11 | 16 |
| The same, without powers | 1.0 | 8 | 15 |

So they help the careless a little and don't make the flight too safe. The pilots don't know that they have a power, so a player who makes use of it should gain more. More than half of the few rocks that cracked against the shield sent a splinter into the pilots' own rope. If that feels unfair, lower `SPLINTER_REACH` or raise `SPLINTER_SPEED`.

This replaces two power-ups in bubbles, a shield and a chain, that fell past now and then. The owner went for them, but couldn't really tell them apart.

### Details

These are suggestions until we've tried them:

- Only the ship and the last parcel on the rope catch things, not the ones in between.
- A ninth parcel pushes out the oldest one, next to the ship, and the rest move up. It used to knock off the last one, and then nothing else on a full rope ever changed. A new three in a row was only possible if parcels six and seven already matched, so most full ropes were stuck until a rock or a hatch made room. The owner noticed: "you either have to cut or lose everything", and cutting is hard.
- Each flight starts with an empty rope, before the hangar falls apart.

## What players discover

Nothing in the game explains these. They follow from the rules.

- What you catch first hangs closest to the ship, where it's safest from rocks. But when the rope is full, it's also the first to go.
- A long rope is hit more often. It also pushes the ship up the screen, so you see 0.9 seconds ahead instead of 1.7.
- The end of the rope catches things too, so you can swing it at something you just missed.
- Rocks are also scissors. You can swing junk into one to get rid of it.

## A flight

A flight lasts about 80 seconds.

1. **Launch.** You burst out of the collapsing hangar with a few parcels in tow. It's different every time, so that it's still fun the 100th time, and it shows what you are here to do. *New:* you can see why it collapses. Rocks crash through the roof on the drumbeats, and then you fly out into where they came from.
2. **The asteroid field.** It's never the same twice and never stands still. Parcels fall among the rocks, and hatches come past.
   - Fly in straight and the whole rope follows you across the hatch. Come in swinging and half of it sails past.
   - Parcels drop in one at a time. The rope itself stays, so the rest keep swinging as before.
   - The hatch takes anything, without noticing.
   - *New:* near misses count. A parcel that grazes a rock throws sparks and makes a sound, so that a tight gap feels like a feat.
3. **The score.** You see your points and the goal for a few seconds. Then comes the next launch, or the same one again.

## The comedy

The ship flies beautifully, everything behind it is a disaster, and Mondrava has never been prouder. It's a 90s company: all slogan, no service. The tone is Arch Rivals meets ToeJam & Earl.

- **Losing cargo is slapstick.** You got through, and then you watch the rest not make it.
- **You're promoted for failing.** *New.* Needs a new home, because it was meant for the delivery note. Every flight ends with your new job title. Deliver everything and you're still COURIER, because you're far too useful to promote. Lose a few and you're REGIONAL ROPE MANAGER. Lose the lot and you're VICE PRESIDENT OF GRAVITY.
- **The company never shuts up.** *New.* Needs a new home too. Every flight has another slogan. There have to be plenty, because a joke in text wears out fast:
  - IT DEFINITELY LEFT OUR BUILDING!
  - 30 MINUTES OR IT'S YOUR FAULT!
  - NOW WITH MORE ROPE!
  - 99% OF ASTEROIDS NOT HIT!
  - YOUR PARCEL IS IMPORTANT TO SOMEONE!
  - COMPLAINTS? CALL 1-900-MONDRAVA! ONLY $4.99 A MINUTE!
- **The hold music.** *New.* The company shouts, but its music is polite and plays on, whatever happens. See [The music](#the-music).

Any text belongs where there's nothing to dodge. You can skip reading it and still know how to play.

## What makes it impressive

The rope is the special effect.

- **The cut.** The game freezes for a moment, then the lost cargo tumbles away, still tied together and swinging.
- **The catch.** A new parcel slides down the rope, bumping the others on its way.
- **The band.** The music follows how you're doing. SGDK can set the volume of the PSG chip separately, so some instruments can come and go while the tune plays on.

## The music

*New.* The theme is too epic for something this mundane, and it wears out after a flight or two. It was made epic for the fruit-catching game that came before the shipping company. Its main melody is three of its six parts, and every flight starts it over, so you hear it 21 times in a journey. A calmer tune built the same way would wear out just as fast.

- **The company chooses the music, and it chooses hold music.** A small, slightly too cheerful bossa that plays on, unmoved, while your cargo is shredded.
- **A groove instead of a tune.** Mostly bass, drums and chords, with scraps of melody.
- **The danger makes the music, not the clock.** Tense layers come in when rocks are close or the rope is cut, and fade when you're safe.
- **A real melody is a reward,** saved for a delivery.

Today the launch, the rocks and the handover are all timed to the theme, so changing it means retiming the flight. That's why the music comes after the gameplay. A short sketch to listen to can be made at any time.

## Levels with a goal

*New.* Decided on 28 December 2026, after the playtest of the powers. Without a score, delivering parcels means nothing, and the delivery note says nothing worth stopping for. So:

- **Every delivered parcel gives points,** and each one in the same delivery is worth more than the one before: 1, 2, 3 and so on. A full rope gives 36 points and two half ropes 20, so waiting pays off, if you dare. It also makes three alike a question: cash them in or keep the power? The points rise from the hatch, one parcel at a time, and the total is in the corner. *Built on the first flight*, shown with two extra zeros: 100, 200 and up to 800. The big platform at the end counts as one more delivery.
- **The game is split into levels,** and each one asks for a certain score before the next one opens. *Built.* The owner chose this over one unbroken journey and over an endless game.
- **All seven flights become levels,** with the same rules as the first one. *Built.* They have docks, powers, points and shifting rocks now, and no orders.
- **If you miss the goal, you fly the same level again,** right away and with no points. *Built.* A level takes less than a minute and a half, so it costs little.
- **Between two levels you see your score and the goal,** and then comes the next launch. *Built.* The delivery note is gone, and so is the stamp, completely. While you fly, the corner shows both numbers, and they turn yellow when you have enough.
- **Parcels get scarcer from level to level.** *Built, not playtested:* one every 40 frames on the first level and every 100 on the last. In the playtest the owner always cashed in, and rightly so: an empty rope was full again after 6 seconds, while the docks came 22 seconds apart. Three simulated strategies gave about the same score, whether they delivered at every dock or waited for a longer rope. Points that rise don't make a choice as long as there's plenty. On the last level a full rope at a dock is now rare, 1 of 29 times instead of about half. But for the simulated pilot, always delivering is still best: 2,300 points on average, against 2,000 if it waits for four parcels and 1,500 for six. If waiting still isn't tempting when a person plays, the next idea is a streak: points that keep rising from one delivery to the next, until a cut resets them. Then a shield or fire protects your points too.

**For later: every level has its own look and its own music.** The owner's idea. They could go beyond space: over the surface of a planet, or over landscapes in the style of Micro Machines, where a kitchen table or a garden is the whole world. The game is seen from above already, so only what's underneath has to change. The rocks and docks would need to become something that belongs there. The rules should stay the same, or each level has to be learnt from the start. On the console, each level could load its own tiles and palettes while the screen is dark. The stars use one of the two backgrounds, so a landscape would replace them, and docks would still slide past on the other.

## What the playtest of the levels showed

The owner played them on 29 December 2026. [What we do about it](#four-worlds) was decided the same day.

- **The goal is hard to see when a level starts.** It's only in the corner, in small letters, and rocks pass in front of it.
- **A cut costs almost nothing.** You can hit a rock on purpose to reshuffle the rope, because what comes loose bounces up. In 12 measured cuts, a simulated pilot who needs 0.7 seconds to react got back 46 of 48 parcels.
- **Some docks can't be reached in time.** The owner wants to deliver as soon as possible, so this matters more than how long to wait. From the far edge, with a full rope and no rocks at all, a pilot who reacts at once delivers 4-6 of 8 parcels. One who needs 0.7 seconds delivers 3-4 of 8 from anywhere more than 200 pixels away.
- **The levels feel alike.** They need music and graphics that change the atmosphere completely.
- **Customs is pointless,** easy to dodge and not much fun.
- **The pile is a nice touch, but not enough of an ending.**

## Four worlds

*New.* Decided on 29 December 2026.

- **A cut hurts.** *Built.* What comes loose no longer bounces up but falls away faster, so you can save one or two parcels if you're quick. The rest are gone. The owner chose this over dented parcels, which are worth less, and over a streak that a cut breaks.
- **Docks give a warning.** *Built.* A doorbell rings and yellow arrows blink at the edge where the dock is coming, a second and a half before it appears. With a full rope at the far edge and 0.7 seconds to react, a simulated pilot now delivers all eight parcels if no rocks are in the way. Before, it was three or four. `DOCK_WARNING_FRAMES` sets how early it comes. We stop trying to make you wait for a longer rope. Delivering as soon as possible is the game, and getting there in time is the exciting part.
- **The goal is painted on the hangar floor,** in big letters, and the launch rips it apart. *Built.* The first version tore the floor from the very first drum hit, and the goal was gone in a second and a half. Now clamps hold the ship for the first half of the intro, about three seconds, and the painted part stays whole until they open. The paint is white, because the worn yellow title outshone it. The score in the corner is also in front of the rocks now.
- **Customs is gone.** *Built.*
- **Seven levels, four worlds:** space, two new ones with two levels each, and Mondrava's own warehouse as the last level. The rules stay the same everywhere, but each world has its own picture, obstacles and tune, and **does something new to the rope.**
- **The first new world is a busy trade route in space.** See [below](#the-trade-route). It was going to be a city at night, but the owner would rather use space more and make it varied. The rope, the docks and the rocks already belong there. One place is finished and played before the next one is started.
- **The ending is the pile, a job title and the next shift.** You get an absurd title based on what you lost, and then the journey starts again, harder, with your best score to beat.

- **No song is played on more than three levels.** *Built.* The owner found the music extremely repetitive after a few levels. The theme now has levels 1-2, a funk tune for the trade route has 3-4, and a dark, heavy one has 5-7 until the last worlds are decided. Each song also has a second version with another opening tune, order and lead instruments, but the same chords and feeling. They take turns from flight to flight, so trying a level again doesn't sound the same either. At first, every new game began with the first version, and both had the same intro, so the owner never noticed the second one. Now the moment you press Start decides which comes first, and the second version has its own intro.

The new tunes have the theme's length: 384 frames of intro and six parts of 768 frames, with the calm in the fourth part and the climax in the sixth. Then nothing in a flight has to be retimed. The tempo is free as long as whole bars fit. There's room for new pictures, since the game uses less than a third of its 1,425 tiles.

### The trade route

*Built,* but not played by the owner yet. Decided on 29 December 2026. It has levels 3 and 4, and the funk song.

- **Traffic instead of rocks,** in five lanes of 64 pixels. You fly on the right: the two lanes to the left are oncoming and fast, the middle one is for overtaking, and the two to the right are slow freight.
- **Overtakers come from behind.** Rocks reach the ship first, but these reach the end of the rope first. Headlights at the bottom edge give a second's warning.
- **Freight comes in convoys,** a moving wall. The ship gets across in time, but the rope is still on its way.
- **Couriers ignore the lanes.** One vehicle in three is a courier, and half of them are aimed at where you were. In the first version there were fewer, and a ship parked between two lanes was hit 15 times per flight, against 50 among the rocks. Now it's hit about 40 times, so sitting still doesn't pay off here either.
- **A lane is closed where a dock is.** Getting there is the risk, since you have to cross the others.
- **It looks like another place:** a violet sky, and dashed lines between the lanes that roll by as fast as the docks.

It's about as hard as the rocks were on the same levels. Over six flights each, a careful simulated pilot is hit once or twice per flight and gets a little over twice the goal. One who only protects the ship is hit about seven times.

### Other ideas from the owner

From 29 December 2026, in the order we'd try them:

1. **Harder.** The owner usually ends up with far more points than needed. A careful simulated pilot gets four times the goal on level 1 and 1.3 times on level 7.
2. **You can lose what you have stored.** A hit on the ship could knock delivered parcels out into space, where you can catch some of them. Today a hit with an empty rope costs nothing. It needs a cause you can see, or a dock is no relief any more.
3. **A thief** that grabs the end of the rope. You shake it off by swinging. This changes "no enemies" below.
4. **Other dangers, one per place:** laser beams in a scrapyard, which cut the rope where they cross it, or a nebula where you only see what's close.
5. **Something other than parcels,** with different properties, that you collect in space. Neither matching colours nor orders worked, so the difference has to be felt in the rope. Suggestions, none of them decided: ice that melts and is worth less the longer you tow it, scrap metal that is heavy and swings wide, and a fuel tank that explodes when hit and takes its neighbours with it. The trade route could introduce them, as cargo that freighters drop. It's last because it's the riskiest, not because it matters least.

## The journey

It takes ten minutes, seven flights, and it ends. We leave it as it is until a single flight is fun, and then fit it to that flight. The flights will have to differ in what you see and do, not only in numbers.

**The ending is the proud pile.** Every parcel that reached a hatch rains down into one pile, large or small, and then you see your total score. There's nothing to steer. Only levels where you reached the goal count.

## Build order

One playable step at a time. **Stop and rethink if a step doesn't pass.** We didn't do that the first time: steps 3-5 were built before anyone had found out if step 2 was fun.

Built and played:

1. **Parcels instead of fruit.** Passed.
2. **Rocks that cut the rope,** and the lost cargo tumbling away. The cuts are among the best parts, but protecting the rope isn't enough to make you want another go.
3. **The end of the rope catches.** Works well.
4. **One whole flight** with an order, a handover and a stamp. Works, but it's boring.
5. **More flights,** customs and the ending. Works, but it repeats.

Next, on a single flight, with the journey, customs, music and ending left alone:

6. **Shifting asteroids.** Passed on 26 December 2026. First, because it's the smallest change and goes straight at the driving through the countryside. *Sitting still is a bad idea, and you still know why you were hit.*
7. **Drop-offs along the way,** and saving cargo that came loose. The hatches passed on 26 December 2026, except for their orders, which are gone. The owner sometimes went after loose cargo, but found it hard to save, so it was made easier. Now it's fairly easy, but sometimes a parcel right below the ship can't be caught. *You hesitate at a hatch.*
8. **Three alike become a crate.** Didn't pass on 26 December 2026, and is gone: collecting many is fun, matching colours isn't.
9. **Power-ups to pick up.** Half passed on 26 December 2026: the owner took risks to get them, but the two kinds seemed very similar. Replaced by step 10.
10. **Three alike in a row give a power,** one for each colour. Mostly passed on 28 December 2026: the colours make sense, and no power is clearly better than the others. But a full rope was stuck, someone new wouldn't understand which power they have, and the button in the corner sticks out. *You know what you have, and you'd hate to lose it.*

Next, still on the first flight:

11. **Better powers.** Mostly passed on 28 December 2026: the owner thinks someone new might understand them. The parcel that a ninth one pushes out bounces up, so you can lose it, take a new power and catch it again. It stayed for a day, and then turned out to make the game too easy. The oldest parcel gives way on a full rope. Getting a power is as clear as getting cut. The third yellow one calls the hatch by itself. *Someone new can tell which power they have, and why.*
12. **Score,** where each parcel in a delivery is worth more than the one before. Half passed on 28 December 2026: delivering means something, but there was never a reason to wait. *You wait for a longer rope, and regret it now and then.*
13. **Levels with a goal,** and no delivery note. Mostly passed on 29 December 2026: "We are really getting somewhere now!" But [the levels are too alike and too easy](#what-the-playtest-of-the-levels-showed). *You want another go when you miss, and full ropes feel precious later on.*

After that:

14. **Fair and tense.** Cuts that hurt, docks that give a warning, the goal on the hangar floor, and no customs. *You're careful around rocks, and a dock you miss is your own fault.*
15. **The trade route.** Lanes, convoys, overtakers from behind and a sky of its own. *It feels like another place, and you check your mirrors before you change lanes.*
16. **The other two worlds,** and goals that fit them.
17. **The ending,** with job titles and a next shift.
18. **Polish:** our own lettering, sparks and sound for near misses, and rocks that destroy the hangar.

The owner decides whether a step passes. It also helps to hand the controller to someone new, say nothing, and ask "What just happened?" after their first cut. If they can't answer, make the cut clearer before judging whether the game is fun.

## Open questions

- **Is it too much to watch?** Not with rocks and hatches. Ask again with powers, and with traffic from both directions.
- Do you notice the headlights in time, or does an overtaker need a horn too?
- What are the job titles based on, now that there are no orders?
- Does a flight still need a big handover at the end?
- What does an empty rope feel like after a ship hit? It mustn't mean waiting for the flight to end.
- Is the pile a good enough ending, or does it need one more joke?

## What exists today

- **The launch,** in time with the drums and different each time. Whatever you touch in the tunnel sticks to the rope.
- **The rope,** with up to eight parcels, heavy and slow to swing. The ship and the end of the rope catch. What the ship catches slides down the rope and bumps the others. A ninth parcel pushes out the oldest one.
- **The ship,** a worn-out freighter mended with whatever was lying around. It looks 16 pixels wide, but only the 8x8 in the middle can be hit.
- **The band.** The arpeggios and hi-hats get louder with every parcel on the rope.
- **The parcels,** in all four colours.
- **The rocks,** which shift and follow the music. A simulated pilot who only dodges is hit at most about once per flight, even on the last one, so there is always a way through. One who protects the rope but also goes after parcels is hit 2-3 times, and one who only protects the ship 7-11 times.
- **The trade route** on levels 3 and 4, with [traffic instead of rocks](#the-trade-route).
- **The cut.** The game freezes for a sixth of a second with the rock and everything it takes in white. Then the lost cargo tumbles away and the ship sinks back down. Each rock only hits once.

- **The handover.** The platform slides past at the climax. Its hatch is 64 pixels wide, which is forgiving: only slow, wide swings make you miss. Then the ship flies off.
- **The result.** The score counts up next to the goal, and then it says GOAL REACHED or TRY AGAIN. All of it takes about three seconds, so the tune never has time to start over.

- **The journey.** Seven flights, in `flightPlans` in `main.c`. The goals rise, the rocks get denser and the hatch of the last platform gets narrower.

`npm run measure` shows how hard each flight is.

- **The ending.** The pile builds up in time with the theme, which plays on after the last flight and gets fuller with every parcel. There's room for 336 parcels, which is more than anyone can deliver. Pressing Start leads back to the title screen.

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

Power-ups were dropped too, because they'd weaken the one problem that makes the game interesting. They came back, since the playtest showed that the problem isn't interesting enough yet, and turned into [powers](#powers) that hang on the rope.

Ideas we dropped, and why:

- **Fruit as cargo.** It was left over from an earlier catching game and had nothing to do with a shipping company. Colours are also easier to tell apart than an 8x8 cherry and strawberry.
- **A platform that takes everything by itself.** You would only watch. Now the handover is the last test of flying with a rope.
- **Extra items as protection.** An item's risk depends mostly on how far it hangs from the ship, not on what hangs below it.
- **Three alike become a crate.** Three of the same colour in a row were packed into one sturdy crate that survived a rock. It worked, and simulated pilots got twice as many crates by going for what matched. But to the owner, matching wasn't natural after the rest of the game, and the colours were pointless. What was fun was collecting many, so the extra parcels stayed. Matching is back in the [powers](#powers), where the colours have a point and the parcels stay on the rope.
- **Power-ups in bubbles.** A shield and a chain fell past now and then. They were worth going for, but had nothing to do with the cargo, and were too alike.
- **An order at every hatch.** Nobody cared what the hatch wanted.
- **The score.** It would only tell players to grab everything. It's [coming back](#levels-with-a-goal), since there's no order to fill any more. Grabbing everything is the game now.
- **A lane that is always clear.** It made the field fair, and sitting still the best way to fly.
- **Free replacements.** An ordered parcel that kept coming until you had it meant that losing it cost nothing.
- **Customs.** A wall across the screen with an opening that slid sideways while your rope was still passing through. It was easy to dodge, pointless and not much fun.
- **The boost.** Double speed for a second. It was older than the rope, and its bar sat where the order goes. It also made the rope swing almost flat, which used 17 of the 20 sprites on a line.
- **Odd items with habits,** such as a goose and a piano. They didn't seem fun enough to be worth their extra rules.
- **Gary,** an innocent man at his grill who gets everything you lose on his head after each flight. The owner chose the job titles and slogans instead.
- **Shouted voice samples** when the rope is cut. Dropped in the same choice.
- **Bigger cargo, five items at 16x16 pixels.** It was mostly for the odd items, and the rope would have needed retuning.
