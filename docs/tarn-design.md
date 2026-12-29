# Tarn: design document

Dec 29, 2026 · @Kristofer Palmvik

Tarn is a quiet journey by rowing boat for the Mega Drive. You lean left and right to row across a forest lake at night. The lake wakes up as you find your pace, and falls asleep again as you come home. Then the game asks you to turn off the TV and go to bed.

![The first screen: a jetty, a rowing boat, and the forest upside down in the water](../tarn/title.png)

## Goals

Tarn is an evening that takes you from restless to sleepy. Rowing gives your hands and your attention one simple, even thing to follow. The lake answers that rhythm and asks for nothing else. Then it takes itself away, little by little, until all that is left to do is to turn off the TV and go to bed.

**The test for every part: does it follow your rhythm, or does it interrupt it?** Something that calls for attention, asks for a choice or makes you wait works against the goal, however beautiful it is.

- **There is only one thing to do,** so you never have to wonder what comes next.
- **The pace is yours to find.** No words explain the left and right of it, or how fast. Working that out is part of the experience.
- **It isn’t a game to hurry through.** You can, and you get home, but you miss most of what is there.
- **What you do is answered at once,** by a note, a ring on the water or some light.
- **Nothing is demanded or judged.** There is no score, no failure and no praise. You can stop, hurry or miss things.
- **It ends.** The last thing it does is to let you go.

Tarn makes no health claims. It promises an experience, not a treatment.

## The evening

The first half gives, and the second half takes away.

1. **Setting off.** The boat lies alongside a jetty, on a dark lake. If nobody touches left or right for five seconds, the oars show the movement once.
2. **Finding the pace.** Each stroke is a little slower than the last, until it’s as slow as a slow breath. That takes twelve strokes, about a minute. Until then, each whole stroke climbs one step towards the song. The lake gets brighter, stars come out in the water, lilies open, the windows of a house light up and fireflies rise around a deer.
3. **The song.** It begins when you have found the pace, and gets another voice now and then. A family of swans wakes up and swims along for a while.
4. **Winding down.** From the middle of the lake, the voices leave one by one and the lake dims, however well you row. The last lilies close as you pass.
5. **Coming home.** During the last strokes the stars go out, and the lake and the forest go dark. Only the cabin stays lit. When the boat touches the jetty, the tune comes home, and three seconds later the window goes out.
6. **The only words.** “Now turn off the TV and go to bed.” They fade, and the screen stays black.

It takes a little over five minutes if you follow the oars all the way. Nothing new wakes up after the swans, a minute and a half in.

## The rules

The numbers are in `main.c`, and the tests in `tarn/test/` check most of the rules.

### Rowing

- **Left leans forward, right pulls.** The rower sits facing left, so the button, the body and the picture move the same way. No other buttons do anything.
- **The oars take the time they take.** At first, each half of a stroke takes 1.2 seconds. The oars stay where you leave them.
- **The oars knock softly, wood against wood,** when they can’t go any further, lower at the back than at the front. So you can hear when it’s time to turn.
- **The further you pull, the better the oars grip.** A whole stroke carries the boat, and a short one only nudges it.
- **Only pulling moves the boat,** and you have to lean forward before you can pull again. If you stop, the boat glides for a while and then waits for you.
- **The oars lead you to a slower pace.** A whole stroke takes 2.4 seconds at first and about ten when you have found the pace. Each one is about an eighth longer than the last, so no step is large. Both halves are always equally long.

### The pace

Harmony is the game’s word for how well you have found your pace. It goes from 0 to 12 and is never shown as a number. It decides how slow the oars are, and how much light and how many stars you get. When it’s full, the song begins.

- **The oars keep the pace.** A stroke counts when they have gone almost all the way, back and forward. So there is a right pace, and you find it by listening for the knocks.
- **Turning too early gives nothing, but takes nothing away.** You hear the same step or bar again.
- **Looking around is free** for eight seconds. After that, harmony fades slowly, and the oars get a little quicker again. A few strokes bring both back.
- **What sleeps wakes up** when you pass with a little harmony, or when you rest beside it.

### Hurrying

Hurrying works, only worse. This is on purpose.

- If you hurry from the start, the lake stays dark, nothing wakes up, and the boat moves at about half the speed. Even the most frantic strokes keep about a quarter of it, because a boat that stands still looks broken.
- The song never begins, because it waits for the pace. You hear the same step again until you follow the oars all the way. If you hurry later on, the same bar repeats.

### Music

- **All the music comes from the oars.** Each stroke is one bar of 6/8, so the tune always keeps your pace. What wakes up is only seen.
- **The way to the song is a climb.** It begins on the note that is home. Each whole stroke takes one step up, twelve in all, and ends just below where most of the songs begin.
- **There are four tunes,** eight bars each, that come home to D minor by different roads. The moment you first press left or right picks one for the whole evening. Repetition is what makes a lullaby work, so the variation is between evenings.
- **A deep note comes with every pull,** from the very first, because it’s what tells you where a lone note belongs. The song begins with the whole tune, and as it goes on, an accompaniment, soft chords and an octave join in.
- **The tune waits for you.** After three seconds of still oars it comes home and rings out. When you row again, it starts over, as soon as you have the pace.
- **It never stops in the middle of a sentence.** Near home, the game counts how many strokes you have left. If there is no room for the whole tune, it repeats its last bars instead of starting over.

### Picture

- **The water is the picture.** The mist hides the world, but the water shows it, upside down. Only what is close to you is the right way up.
- **The lake follows your pace, not your strokes.** A single stroke only leaves a swirl and a ring by the oar.
- **Nothing flashes.** One shade of one colour changes at a time. The exception is what shines, which is so small that it can change a whole shade at once. Yellow would turn red on the way otherwise.
- **Movement is smoother than light.** The console can move things one pixel at a time, but has only eight shades of each primary colour.

### Made for 1994

Everything belongs to a standard Mega Drive with a three-button pad and a CRT television. The journey fits in one sitting, so the cartridge needs no battery for saving. Time is counted in seconds, not frames, because European consoles run a sixth slower.

The heaviest frames take about 90% of the time available, so there is little room for more at once. A longer lake costs almost nothing, as long as it reuses the same tiles.

## Why it looks like this

Kristofer has played it fourteen times. This is what those playtests taught us.

### Rowing has to feel good first

- **A rule that takes something away gives nobody a reason to row.** At first, each stroke broke up the reflection you were steering by, and resting gave it back. The best moment came before the first press. Now rowing gives something.
- **Hurrying must not look broken.** Quick strokes used to brake the boat until it hardly moved. Someone who gets nowhere doesn’t conclude that they should row less.
- **The boat and the music have to say the same thing.** For one version, the music only answered whole strokes, but the boat went almost as fast whatever you did. “I still move, which is counterintuitive.”
- **The hands need something to follow all the time.** When one press gave a whole stroke, everything happened at once, and then there was nothing to do but wait. Two phases, like a breath, solved it.
- **Nobody waits ten seconds between strokes.** That number came from breathing exercises, not from rowing. The strokes take ten seconds again, but only after a minute of slowing down, and now the oars move the whole time. Whether that is enough remains to be played.
- **A boat that slows down on its way in never seems to arrive.** So the oars work until it touches the jetty.

### Nothing should interrupt

- **Light that follows each stroke flashes.** The picture’s brightness jumped by up to 7% of full white. Now the largest step is about 1.5%.
- **The pace needs something to hold on to.** For a while any even pace counted, and nothing told anyone when to turn. You could row very fast and still hear the whole tune, up to six times too quickly.
- **The way to the pace has to be heard.** For one version, only a single note repeated until the song began. All Kristofer heard was a beep, and nothing told them that they were getting anywhere. The knock was a plain tone then, too.
- **Notes that don’t come from the oars sound out of tune,** even when they are in the right chord.
- **Notes that can’t clash aren’t a tune.** The first music picked its notes from one scale where nothing could be wrong, so nothing led anywhere. “A bit atonal and experimental.”
- **Moving sideways was a choice without a purpose,** so it’s gone.

### An evening has to end

- **Without a wind-down, there is no evening.** Everything once peaked within a minute, and then nothing changed.
- **Don’t make anyone wait at the end.** It once took 41 seconds from the touch to the words, and “drags on forever”. Now your own rowing brings the dark, and the words come after about ten seconds.
- **A journey needs somewhere to arrive.** The lake was a loop for a while, with a jetty “in the middle of nowhere”.

### What looks wrong breaks the calm

- **A lone lit pixel looks stuck.** The window at home was once visible from the start. The lake is seen from the side, so there is no natural place to show what lies ahead.
- **Mist with a wind of its own hides which way you’re going.** It has to pass with the shore.
- **Bright green on dark blue shows the dithering,** so stars replaced the northern lights. A star is a single dot.
- **Two swans with a young one, not one.** Swans pair for life, so a single parent says that the other one is dead.

### What the research supports

Wind Down in the Balance app was an inspiration. It combines [eye movement and tapping](https://themindcompany.com/blog/bilateral-stimulation) with controlled breathing. The side-to-side rhythm for the thumb comes from there.

- **Slow breathing** is often studied at [about six breaths a minute](https://doi.org/10.1007/s12671-023-02294-2). A review of 31 studies found small to moderate immediate effects on blood pressure and heart rate variability, but only a marginal one on negative emotion. Our slowest strokes are as slow as that, and whether anyone breathes along is a guess.
- **Length:** in a [review of breathing exercises](https://www.mdpi.com/2076-3425/13/12/1612), sessions under five minutes were more often ineffective, and going beyond five made no clear difference. Rowing isn’t a breathing exercise, so this is only a hint.
- **Music for sleep** is [softer and slower](https://journals.plos.org/plosone/article?id=10.1371/journal.pone.0278813) than other music, and the difference in loudness is the larger one. That shows what people choose, not what makes them fall asleep.
- **Games:** in a [trial of Tenacity](https://pmc.ncbi.nlm.nih.gov/articles/PMC6904443), a research game about counting breaths, the players did not do significantly better on an attention task than those who played Fruit Ninja.

## Ideas we dropped

- **Someone to follow.** First another boat, which felt like playing tag, and then a light that went ahead and waited. Now nothing leads you.
- **Reeds that slow you down.** They only punished.
- **A timeline as in Guitar Hero,** to show when to pull. It judges you and moves your eyes to a marker.
- **Holding a button to keep rowing.** It leaves nothing to do, and so nothing to return to when the mind wanders.
- **A view from behind the boat,** with up to row and left and right to steer.
- **A current that carries a tired rower home.** If you stop on the way, the boat waits.
- **Putting out the lights one by one at the jetty.** It would keep the rhythm to the very end, but it’s a new rule that nobody explains.
- **More help for someone who only presses right.** The boat moves a little and stops. Finding out that left comes next is part of it.
- **Music and light for someone who hurries.** That would reward rushing through.
- **A title screen.** It would be one more thing to get past. The first screen is the jetty.
- **Explaining who lit the window at home,** and who puts it out. The game leaves that to you.
- **“Vem kan segla förutan vind?” as the tune.** It asks who can row without oars, but Kristofer chose tunes that nobody can recognise.

## What is still open

### The length

It was 2 minutes 40 seconds, which was a bit too short. Now it’s a little over five minutes. If that’s too long, take away some of the lake after the swans. If it’s too empty, that may be the point. The boat shouldn’t get slower, because that has been frustrating twice.

### Softer notes on the way home

Fewer voices play near home, but each note is as loud as before. This is a suggestion, not a decision.

### Trying it on people

Only Kristofer has played it so far, and the goals are newer than most of the playtests. Build with `npm run build` in `tarn/` and hand over `tarn.html`. The page says which keys row, so say nothing more.

| Question | How to test it | Good sign |
| --- | --- | --- |
| Does it make you sleepy? | Play the whole journey at bedtime, on a TV | You turn it off and go to bed, instead of playing again |
| Can people find the pace by themselves? | Hand it over and say nothing | They row left and right within a minute, and the lake has begun to glow after two |
| Does someone who hurries slow down? | The same, with someone restless | They slow down on their own, and don’t think it’s broken |
| Do ten-second strokes feel calm, or slow? | Follow the oars from the first stroke | You stop thinking about when to turn |
| Is a minute without the song too long? | Watch what happens before the twelfth stroke | They get slower with the oars, and notice when the song begins |
| Is the way home too empty? | Watch from the swans to the jetty, over three minutes | They keep rowing and don’t look for something else to do |

## Where it came from

The first idea was a fifteen-minute journey through one night, where you followed another boat down a river, past a village and out to sea. The old rower in it went on without you, and the sun rose when you stopped rowing. Mist hid the world, still water showed it, and every stroke broke up the reflection you were steering by. Playtesting showed that this gave nobody a reason to row.

- The original design, and what each playtest changed: `git show 93271c2:docs/tarn-design.md`
- The last scene, with the old rower and the sunrise: `git show c9520ea:tarn/main.c`
