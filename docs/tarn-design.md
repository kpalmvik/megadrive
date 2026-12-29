# Tarn: design document

Dec 26, 2026 · @Kristofer Palmvik

## The idea

Tarn is a fifteen-minute journey by rowing boat for the Mega Drive. You follow someone through one night, and you can’t quite see who it is.

Mist hides the world, but still water shows it. Every stroke moves you forward and breaks up the reflection you’re steering by. Then you glide, the water settles, and you can see the way again.

That one exchange is the whole game. Doing takes you onward, and not doing lets you see.

![The first screen: a jetty, a rowing boat, and the forest upside down in the water](../tarn/title.png)

Above the mist line, there is only a faint glow. In the water, you can see the light by the far shore. This is the game itself, running in an emulator.

**The game no longer works this way.** Playtesting showed that a rule which takes something away with each stroke gives nobody a reason to row. See "What the fourth playtest changed". Up to "What is built", this document describes the original idea.

## Goals

Tarn is an evening that takes you from restless to sleepy. Rowing gives your hands and your attention one simple, even thing to follow. The lake answers that rhythm and asks for nothing else. Then it takes itself away, little by little, until all that is left to do is to turn off the TV and go to bed.

**The test for every part: does it follow your rhythm, or does it interrupt it?** Something that calls for attention, asks for a choice or makes you wait works against the goal, however beautiful it is.

- **You always know what to do,** because there is only one thing to do.
- **What you do is answered at once,** by a note, a ring on the water or some light.
- **Nothing is demanded or judged.** You can stop, hurry or miss things.
- **It ends.** The last thing it does is to let you go.

These goals are from after the twelfth playtest. The first ones said that Tarn isn’t a relaxation tool, and that a player who starts out pressing buttons should end up choosing not to. That belonged to a game where every stroke took something away.

## Mindfulness, played instead of taught

Mindfulness here means paying attention to what is in front of you, on purpose and without judging it. The game never uses the word. Each part of the practice is something you do with the boat.

| Practice | In the game |
| --- | --- |
| Paying attention | The small things, like a child waving, are only visible in still water |
| Drifting off and coming back | You row too much and lose sight. You glide, and it returns, as often as you need |
| Not judging | No score, no failure and no praise |
| Following the breath | Row a little, glide, look: a cycle of about ten seconds that is never pointed out |
| Letting go | The last thing you do is stop rowing |

### What the research supports

The ten seconds are chosen on purpose. Studies of slow breathing often use [about six breaths a minute](https://link.springer.com/article/10.1007/s12671-023-02294-2), one every ten seconds. A review of 31 studies found small to moderate immediate effects on blood pressure and heart rate variability, but only a marginal one on negative emotion. Whether a player’s breath follows the oar is our guess, and it needs testing.

The wider evidence is modest too. A [review of 47 trials](https://pubmed.ncbi.nlm.nih.gov/24395196/) found that mindfulness programmes gave some relief from anxiety and depression, but did no better than other active treatments. Those were training programmes, not fifteen minutes with a game.

The closest precedent is Tenacity, a research game about counting breaths. In a [trial with 95 adolescents](https://pmc.ncbi.nlm.nih.gov/articles/PMC6904443), brain connectivity changed, but the players did not do significantly better on the attention task than those who played Fruit Ninja.

So Tarn makes no health claims. It promises an experience, not a treatment.

## How it plays

Hold right to lean back and pull the oars, and hold left to lean forward for the next stroke. There are no other controls.

A stroke moves you forward, sounds one note and breaks up the reflection. You row at a natural pace, a stroke every three seconds or so, and the water never quite clears. When you rest the oars, it’s still again within three seconds of the last stroke, and the boat glides on for another four. The numbers are starting points for testing.

A few calm strokes and then a rest take you almost as far as rowing without a pause, and you see where you are going. Pressing faster only makes splashes: the boat slows down and the water stays blind. It’s Track & Field in reverse.

**You can’t lose.** Reeds slow you down and let you push off again. The light always keeps the same distance, so there is nothing to race. What you can do is miss things, and that is the right stake for a game about attention.

**Nothing is explained.** On the first screen there is mist, a jetty and a lantern in the water, moving away. Any press is a stroke, and the lantern vanishes. Wait, and it comes back. That is the whole lesson.

## The night

The story has no words. At dusk, a small house stands by a forest lake. The jetty has room for two boats, and one is gone. In the water, you see its lantern moving away. You take the other boat.

The rule never changes. The water does.

| Stretch | Minutes | What happens | What it asks of you |
| --- | --- | --- | --- |
| Forest lake | 2 | The lantern vanishes when you row and returns when you wait | Learn to glide |
| River | 2 | The current carries you. Ahead, the other rower’s strokes form a slow, unfinished tune | Do less |
| Village | 2 | Lit windows hang upside down in the water, and a child waves from one of them | Notice |
| Ferry | 1 | A huge dark shape passes, and its wash destroys the reflection | Don’t fight it |
| Rain | 3 | Your lantern goes out and theirs is hidden. Only the tune is left | Listen |
| Open lake | 2 | No banks, only stars. The tune is so faint that your own strokes drown it | Stop completely |
| Sea | 3 | At first light, the other boat has stopped | Let go |

The open lake is the heart of the game. You do nothing at all, and then you hear the tune, and then you see the light.

### The ending

You glide up beside the other boat. The rower is old and wears the same coat as you. You row side by side, and your notes fill the gaps in theirs until the tune is whole.

Then the old rower goes on, out to sea. You can try to follow, but the swell keeps bringing you gently back, and nothing tells you what to do. When you stop rowing, the sun rises, the mist lifts and the view tilts up. After a night of seeing the sky only in the water, you see the real one, and a small boat on its way out.

All night, not rowing has been how you found them. Now it’s how you let them go. The game never says who it was.

## Look and sound

**The water is the picture.** It fills the lower three quarters of the screen, with mist above. Everything worth seeing is upside down. The colours move from dusk to night to dawn over the journey, one small change at a time.

**The art is still and dithered,** closer to Loom than to an action game. Detail goes where the player looks when the water clears: windows, treetops and the lantern. The only warm light comes from the windows and the two lanterns.

**The player makes the music.** Each of your strokes sounds a note, and so does each of theirs. All the notes come from one scale, so nothing you play can be wrong. There is no background music, only water, rain and distance.

**Silence is part of the score.** Notes are allowed to ring until they are gone. On the open lake there is nothing to hear until you stop.

## Made in 1994, knowing what we know today

Everything in the cartridge belongs to 1994: a standard Mega Drive, a three-button pad, a CRT television and no extra chips. Only the knowledge is from today.

### What the hardware already does

| Part of the game | How a Mega Drive does it | Status |
| --- | --- | --- |
| Ripples | Each screen line is shifted sideways by its own amount | Built. 12% of a frame, now that banks also pass at different speeds |
| Reflections | The same tiles drawn upside down, with colours of their own | Built |
| Dusk to dawn | Colours in the palette change a few at a time | Built |
| Depth | Banks scroll at different speeds while the moon stays with you | Built |
| The boats’ notes | Played live on the FM sound chip | Built. They ring for ten seconds, but nobody has judged how they sound |

The journey fits in one sitting, so the cartridge needs no battery for saving. Strokes and glides are timed in seconds, not frames, because European consoles run a sixth slower.

### What hindsight adds

- **Calm can carry a game.** Flower and Journey showed it much later. In 1990, Loom had already dropped dying and inventories.
- **An effect can be the meaning.** In 1994, wobbling water was there to impress. Here the wobble is the restless mind, and the aim is to let it stop.
- **Leaving things out is a feature.** A 1994 publisher would have asked for lives, levels and a password screen.
- **The research gives us a tempo,** and reasons not to promise too much.

The moment was closer than it seems. Jon Kabat-Zinn’s bestseller on mindfulness, *Wherever You Go, There You Are*, [came out in 1994](https://tricycle.org/magazine/wherever-you-go-there-you-are/). It would still have been a hard sell at full cartridge price.

## What to test first

Build the first lake and the last scene before anything in between. If either fails, the rest doesn’t matter.

| Risk | How to test it | Good sign |
| --- | --- | --- |
| Waiting feels like nothing is happening | Hand over the first lake and say nothing | Within two minutes, the player glides on purpose |
| The water clears too fast or too slowly | Try three timings with the same scene | Players look at the water, not at the boat |
| It makes people sleepy | Play the full journey in the evening | They can describe the ferry and the child afterwards |
| Nobody stops rowing at the end | Play the last scene without hints | Most stop by themselves, and few think it is broken |
| The FM notes sound thin | Two boats, one scale, no picture | People want to keep playing the notes |

**Open question:** the rain and the open lake depend on hearing the tune. For players who can’t hear it, the other rower’s strokes could also send a faint swell that rocks your boat.

## What is built

A forest lake between two jetties. You row from one to the other, home, in a few minutes. Another last scene was built first, with the old rower, the tune and the sunrise, and then taken out. It still had the first rule, where strokes break up the reflection. Everything is in commit `c9520ea`: `git show c9520ea:tarn/main.c`.

### How the design became rules

These numbers and rules were chosen while building. They’re guesses until someone has played.

| In the design | In the game |
| --- | --- |
| A few calm strokes and then a rest | Leaning back and leaning forward take 1.2 seconds each. Resting four seconds after every third stroke costs less than a quarter of your speed |
| Pressing faster only makes splashes | The oars never move faster than the rower can lean. So hurrying gives short strokes, and the boat is slower |
| A stroke breaks up the reflection | Not any more. The shore wobbles a little |
| Any press is a stroke | Only left and right row. The oars begin in the middle, so both do something at once |

### What the first playtest changed

Kristofer rowed the way anyone would at first: quickly. The boat hardly moved, the shoreline vanished, and the other boat looked like a graphics glitch. So it seemed broken instead of slow.

- **Hurrying must work, only worse.** Quick strokes used to brake the boat. Someone who gets nowhere doesn’t conclude that they should row less.
- **Hide the way, not the movement.** The shore was the only sign that the boat moved.
- **The mist has to follow you.** Its own wind was stronger than quick rowing, so it kept drifting the same way when you turned around.

### What the second playtest changed

- **It felt like playing tag.** The other boat was as large as yours and sometimes only a boat’s length ahead. Now there is only a small light by the far shore, which keeps its distance.
- **Nobody waits ten seconds between strokes.** Ten seconds came from breathing, not from rowing. Now it’s the whole cycle: a few strokes and a rest.
- **Up and down shouldn’t row.** They now only move the boat sideways.

A view from behind the boat was suggested, with up to row and left and right to steer. Kristofer chose to keep the side view.

### What the third playtest changed

- **The oars were missing.** They were hidden behind the hull from the start. Now both are pulled together, are held out of the water during the glide, and leave the ring where the blade dips in.

Kristofer also suggested the Wind Down in the Balance app as inspiration. It combines [eye movement and tapping](https://themindcompany.com/blog/bilateral-stimulation) with controlled breathing. Three ways to use it were considered: left and right as one oar each, with every note in that ear, a light that sways from side to side while you rest, and a light that swells and fades like a slow breath. The controls stay as they are, and the breathing waits.

### What the fourth playtest changed

“There is nothing instructing or inviting a first-time user to keep rowing. There is no obvious calm to be had. There is no pull in any direction.”

Measuring the first minute showed why. The best moment came before the first press, with still water, a light and its notes. Every stroke took that away, and resting only gave it back. The light stayed within the same 40 pixels whatever you did, so it could be neither reached nor lost. The shore was three drawings repeated, and the reeds only slowed you down.

The rule was meant to make you choose not to row, but it punished rowing before rowing had felt good. So the lake is now a one-minute prototype of the opposite:

- **Rowing gives something.** The water is dark. Each stroke lights it up and leaves a swirl, like sea sparkle. Strokes one and a half to five seconds apart build a rhythm, which keeps the water glowing between them and adds a deep note and then a high one.
- **The light invites you.** Until you press something, it comes close, turns back and waits. After nine seconds the oars take one stroke by themselves.
- **There are places to reach.** The light waits by a pond and then by a dark house. When you rest for two seconds there, the water lilies open one by one, or the windows light up. Then it goes on ahead.
- **Nothing is punished.** The reeds are gone. Hurrying still moves you less, but you can only miss things. If you pass a place, the light comes after you.

If this doesn’t draw anyone in either, throw it away.

### What the fifth playtest changed

“The rhythm still doesn’t feel natural. But the lake looks amazing.” The point is “meditation and mindfulness, creating a rhythm and pace, drifting into focus”.

The tempo had been changed twice, but the movement was the problem. The boat reached full speed in one frame, before the oars had moved. The oars never swung back, and hung still for 70% of a three-second stroke. A short and a long press gave the same stroke. So the player pressed, everything happened at once, and then there was nothing to do but wait.

- **Hold to pull, let go to swing forward.** The oars follow your hand, and the boat gathers speed while you pull. Two phases, like a breath, give the hands something to follow all the time. If you never let go, the oars wait.
- **The boat leads.** It starts with 2.7 seconds per stroke. Each even stroke makes the next one a little slower, down to four seconds. Short strokes bring the quicker pace back, and long rests don’t count against you.
- **The light breathes with you.** It swells during the pull and ebbs when you let go. In a steady rhythm, the pull has a deep note and the release a soft, high one.

Two other ways were considered. Holding the button to keep rowing leaves nothing to do, and so nothing to return to when the mind wanders. One press per stroke still means waiting.

**Compared with Wind Down,** the breathing is partly there, but nothing alternates between left and right. The pull could sound in one ear and the release in the other. The stroke is as slow as calm everyday breathing, not as a breathing exercise.

**A timeline as in Guitar Hero** would show when to pull, but it also judges you and moves your eyes to a marker. If the oars aren’t enough, the light could send a slow ring that reaches the boat when they are ready, at your own pace.

### What the sixth playtest changed

“This is so much better.” But the movement should go back and forth: left leans left and moves the oars right, right leans right and pulls them left, and it takes the time it takes. There is no point in turning the boat around. And there should be “some payoff to figuring out the pace and keeping it”.

- **Left and right are the two halves of a stroke.** The rower sits facing left, so the button, the body and the picture move the same way. The thumb gets the side-to-side rhythm of Wind Down, and nothing is left to wait for. The oars stay where you leave them.
- **An even pace gives harmony.** A stroke counts if it takes about as long as the last one, whichever pace that is. Uneven strokes give nothing but take nothing away, and only very short ones do. Looking around for up to eight seconds is free, and after that harmony fades slowly.
- **The oars are a music box.** There are four notes along their way. One is heard at first, and the others join as harmony grows, and then a deep note and an octave. The song always keeps the player's pace.
- **Northern lights unfold in the water.** They glow on when you rest, so resting has a beauty of its own.

It takes a little over a minute to cross the lake now, so that there is time to see them.

### What the seventh playtest changed

The light “feels like it is flashing a bit, shifting up and down in intensity across the whole screen. Not the calm feeling we are after.” Measured, the picture's brightness jumped by up to 7% of full white at once, up and down with every stroke. The console has only eight shades of each primary colour, so a light that changes quickly can't be made smooth.

- **The lake follows your pace, not your strokes.** It brightens over about half a minute of even rowing and stays bright when you rest. It fades only if you stay away. A single stroke only lights up the water by the oar, where a swirl stays behind and a ring spreads.
- **One shade of one colour changes at a time,** at least seven frames apart. The largest step is now about 1.5% of full white.
- **The northern lights sway instead of flickering.** Moving is the one thing the console can do smoothly, a pixel at a time.

After that, the sea was taken out and the lake was made round and more than twice as long. A tarn has no way out, so the journey ends where it began, and nobody is told to stop.

There are now four places where something wakes up when you rest: the lilies, the house, fireflies where a deer stands on the shore, and two sleeping swans that swim along for a while. If you pass one, it is there on the next lap. When you have come round and rest at the jetty, the light settles there, and the lake slowly goes dark.

### What the eighth playtest changed

“I’m not sure the northern lights make it more beautiful, with the dithering and color shifts.” They didn’t. Dithering hides between two similar shades, but bright green on dark blue only shows the dots.

- **An even pace brings out stars instead,** those nearest the horizon first, until the Milky Way lies across the water. A star is a single dot, so it needs no dithering.
- **The lake stops at a deep blue.** At full brightness it no longer looked like night, and the stars didn’t show. The night also stays blue, where it used to turn violet.

### What the ninth playtest changed

“The ‘music’ is a bit atonal and experimental.” Nothing clashed, but the notes had been picked from a scale where nothing can be wrong, and so nothing led anywhere: no tune, no home and no chords.

- **The oars play a composed tune.** It has eight bars in D minor and 6/8, one bar per stroke. It climbs to one highest note, walks home and starts over.
- **A deep note comes with every pull,** from the very first, because it's what tells you where a lone note belongs. An even pace adds the rest: the notes in between, an accompaniment, soft chords and an octave.
- **The song waits for you.** After three seconds of still oars it comes home to D minor and rings out into silence. The next stroke starts the tune over.
- **What wakes up plays along.** The lilies, the fireflies and the light take their notes from the chord the oars are on.

The folk song “Vem kan segla förutan vind?” was considered, since it goes on to ask who can row without oars. Kristofer chose a new tune, which nobody can recognise.

### What the tenth playtest changed

“The jetty is in the middle of nowhere. There should be an end to the journey.” The light seemed erratic, and the swans looked like identical twins. Before changing the parts, we went through the whole evening, and measuring it showed what was missing: the game had no wind-down. Light, voices and stars all peaked within a minute, the last event came after 103 seconds, and then nothing changed.

So **the first half gives, and the second half takes away:**

1. **Setting off.** The jetty is attached to the shore you leave. If nobody presses anything, the oars show the movement once.
2. **Finding the pace.** An even pace brings light, voices and stars, and what you pass wakes up. The middle of the lake is the high point.
3. **Winding down.** The strokes get slower, the voices leave one by one and the lake dims, however well you row.
4. **Coming home.** The dark falls while you row the last strokes. When the boat touches the jetty, the tune comes home, and last the window goes out.
5. **The only words.** After a silence: “Now turn off the TV and go to bed.” They fade, and the screen stays black.

- **Nothing leads you.** The light that moved ahead is gone. The lake only goes one way.
- **The pace is the only rule.** What sleeps wakes when you come by at an even pace, or when you rest there. Before, someone who rowed evenly but a little faster got the music and woke nothing.
- **There are four tunes,** and the moment you first press a button picks one for the whole evening. Repetition is what makes a lullaby work, so the variation is between evenings.

Kristofer turned down a current that would carry a tired rower home. If you stop on the way, the boat waits.

### What the eleventh playtest changed

- **The window at home isn't visible from the start any more.** “A yellow pixel was stuck at the far end of the screen.” The lake is seen from the side, so what lies ahead of the boat is outside the picture, and there is no natural place to show it. The cabin now slides into view like everything else.
- **The swans are a family of three.** The tenth playtest left one adult with one young, which says that the other parent is dead, since swans pair for life. It also swam away from its young. Now both parents sleep facing the young one, wait for it when they swim, and go back to sleep when it's tired. They still don't look like twins, because each has its own pace and its own pauses.
- **The oars work until the boat touches the jetty.** The boat used to take over 90 pixels out, and its speed followed the distance left, so the last ten pixels took six seconds. “Everything then slows down incredibly frustratingly.” Now it comes in at the speed you row. If you let go within the last stroke, it drifts in at a steady pace, and if you stop earlier, it waits.

### What the twelfth playtest changed

“The ending seems like it drags on forever. You get to the jetty, and then has to wait an eternity for a slow and rather boring fade to black.” It took 41 seconds from the touch to the words. After ten of them the sound was gone, and no note was played after the touch. All the way across, each lean is answered by a note, a ripple or some light. Then that stopped, and all that was left was waiting.

- **Your rowing brings the dark.** During the last strokes the stars go out, and the lake and the forest dim. The cabin stays lit, so when you land it's what is left.
- **The tune never stops in the middle of a sentence.** Near home, the game counts how many strokes you have left, from how far your latest one took you. If there is no room for the whole tune, it repeats its last bars instead of starting over. When you touch, the bar you're in is played to its end, and then the bars that lead home, slower and slower.
- **The dark arrives with the last chord.** The window goes out three seconds later, and the words come about ten seconds after the touch.

Leaning at the jetty to put out one light at a time was considered. It would keep the rhythm to the very end, but it's a new rule that nobody explains.

### What the thirteenth playtest changed

The new ending worked: “The ending is great now!” So we went back to what the evening is for, wrote [the goals](#goals) anew and held each part against them.

- **The boat can't move sideways any more.** It was for steering between reeds and for finding still water. Both had been gone since the fifth playtest, and nothing on the lake cared how far out you were. All that was left was a choice, in a game that shouldn't ask for any. Buttons that do nothing no longer count as having found out how to row, either.
- **What wakes up is only seen.** “The fireflies add some out of tune notes that I'm not sure belong here.” Their notes were from the right chord, but they came every half second whatever the oars did, rang on into the next bar and went an octave above the tune. The lilies did the same, and the house and the swans each struck a chord in the middle of a stroke. All the music comes from the oars now.
- **Yellow light stays yellow.** “When fading yellow, it should probably not go through red as it looks unnatural.” The colours change one primary at a time, red first and last, so the windows of the house were red for seven seconds when they lit up. The lanterns, the windows and the last words, which came out of the dark in blue, are so small that they can change a whole shade at once.
- **The boat lies alongside the jetties,** in front of the planks. It used to set out from the tip of one and stop at the tip of the other, which isn't how anyone gets into a boat.

### Trying it on people

Build with `npm run build` in `tarn/`, hand over `tarn.html` and say nothing. Watch whether they row on after the first stroke, and whether they stop at the pond or only happen to rest there.

### Still open

- **Who lit the window at home?** And who puts it out?
- **There is no title.** The first screen is the jetty, and the word Tarn is nowhere in the game.
