# Tarn: design document

Dec 26, 2026 · @Kristofer Palmvik

## The idea

Tarn is a fifteen-minute journey by rowing boat for the Mega Drive. You follow someone through one night, and you can’t quite see who it is.

Mist hides the world, but still water shows it. Every stroke moves you forward and breaks up the reflection you’re steering by. Then you glide, the water settles, and you can see the way again.

That one exchange is the whole game. Doing takes you onward, and not doing lets you see.

Above the mist line, the other boat is only a smudge. In the water, you can see its lantern. Concept art in the console’s resolution and colours, not yet checked against its palette and tile limits.

## Goals

Tarn succeeds if a player who starts out pressing buttons ends up choosing not to.

- **As a game:** it has somewhere to go, someone to follow and a skill to learn. Most games ask how much you can do. This one asks how little you need to.
- **As art:** the controls, the picture and the story say the same thing. A stroke disturbs the water, and stillness clears it.
- **As an experience:** you finish quieter and more awake than you began, and you notice the room when the screen goes dark.

It isn’t a relaxation tool, a lesson or a screensaver. If nothing would be lost by putting the controller down, the design has failed.

## Mindfulness, played instead of taught

Mindfulness here means paying attention to what is in front of you, on purpose and without judging it. The game never uses the word. Each part of the practice is something you do with the boat.

| Practice | In the game |
| --- | --- |
| Paying attention | The small things, like a child waving, are only visible in still water |
| Drifting off and coming back | You row too much and lose sight. You glide, and it returns, as often as you need |
| Not judging | No score, no failure and no praise |
| Following the breath | Stroke, glide, look: a cycle of about ten seconds that is never pointed out |
| Letting go | The last thing you do is stop rowing |

### What the research supports

The ten seconds are chosen on purpose. Studies of slow breathing often use [about six breaths a minute](https://link.springer.com/article/10.1007/s12671-023-02294-2), one every ten seconds. A review of 31 studies found small to moderate immediate effects on blood pressure and heart rate variability, but only a marginal one on negative emotion. Whether a player’s breath follows the oar is our guess, and it needs testing.

The wider evidence is modest too. A [review of 47 trials](https://pubmed.ncbi.nlm.nih.gov/24395196/) found that mindfulness programmes gave some relief from anxiety and depression, but did no better than other active treatments. Those were training programmes, not fifteen minutes with a game.

The closest precedent is Tenacity, a research game about counting breaths. In a [trial with 95 adolescents](https://pmc.ncbi.nlm.nih.gov/articles/PMC6904443), brain connectivity changed, but the players did not do significantly better on the attention task than those who played Fruit Ninja.

So Tarn makes no health claims. It promises an experience, not a treatment.

## How it plays

Point the D-pad and the boat takes one stroke in that direction. There are no other controls.

A stroke moves you forward, sounds one note and breaks up the reflection. The water starts to clear after about three seconds, and the glide runs out after about ten. Both numbers are starting points for testing.

The same water just after a stroke, and once it has settled.

The best stroke comes just as the glide ends. It carries you furthest and leaves the longest clear view. Pressing faster only makes splashes: the boat slows down and the water stays blind. It’s Track & Field in reverse.

**You can’t lose.** Reeds slow you down and let you push off again. If you fall behind, the other boat waits. What you can do is miss things, and that is the right stake for a game about attention.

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
| Ripples | Each screen line is shifted sideways by its own amount | Tested in an emulator: under 2% of a frame |
| Reflections | The same tiles drawn upside down, at half brightness | Tested in an emulator |
| Dusk to dawn | Colours in the palette change one at a time | Standard technique |
| Depth | Banks scroll at different speeds while the moon stays with you | Standard technique |
| The boats’ notes | Played live on the FM sound chip | Untested |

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
