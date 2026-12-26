#include <genesis.h>

#include "art.h"

// ---- Time ----

// Everything here is timed in 300ths of a second. An American console draws 60 pictures per second and
// a European one 50, so a picture is 5 or 6 of these, and both row equally fast.
#define SECONDS(s) ((u16)((s) * 300))
#define GLIDE SECONDS(7) // how long the boat glides after a stroke

// The rower sits with their back to where the boat is going. Leaning right pulls the oars, and leaning left
// reaches forward for the next stroke. It takes as long as it takes, and both are equally slow.
#define QUICKEST_LEAN SECONDS(1.2)
#define SLOWER_PER_HARMONY SECONDS(0.06)
#define BITE SECONDS(0.15) // before the blade has a proper grip of the water

// Harmony is what you get for keeping an even pace. It makes the leaning slower, so that the boat leads you
// to a calmer pace, adds notes, and unfolds the northern lights.
#define FULL_HARMONY 12
#define FIRST_HARMONY 0
#define SOONEST_BEAT SECONDS(1.5)
#define LATEST_BEAT SECONDS(8) // after this you are looking around, which isn't a mistake
#define FADES_EVERY SECONDS(3)

// How brightly the lake glows. The console only has eight shades of each primary colour, so a
// quick change always shows as flashing. That's why the light never follows a single stroke, only your pace.
#define FULL_GLOW 32
#define FIRST_GLOW 10
#define GLOW_PER_HARMONY 3
#define BRIGHTENS_EVERY SECONDS(0.4)
#define DIMS_EVERY SECONDS(1)
#define AURORA_UNFOLDS_EVERY SECONDS(0.5)

// ---- What the hardware is used for ----

#define PLANE_COLUMNS 64
#define ROWS 28
#define COLUMNS 40
#define LINES 224
#define WATER_ROW (WATERLINE / 8)
#define WATER_LINES (LINES - WATERLINE)
#define BANDS (WATER_LINES / 8)
#define NEAR_BAND (NEAR_ROW - WATER_ROW)
#define HILL_BANDS 6

#define MIST PAL0
#define WATER PAL1
#define THINGS PAL2
#define REFLECTIONS PAL3
#define COLOURS 64

// The processor's own multiplication, of two 16-bit numbers. The compiler doesn't always see that it can
// use it, and its replacement for longer numbers once took 16% of every frame.
static inline u32 times(u16 a, u16 b) {
    u32 product = a;
    asm("mulu.w %1, %0" : "+d"(product) : "d"(b));
    return product;
}

// ---- The night so far ----

static u16 awake; // how many places on the lake you have woken
static u16 aurora; // how much of the northern lights has unfolded
#define WHOLE_AURORA 32
#define NIGHTFALL 32
static u16 nightfall; // from the first colours of the evening to the last of the night

u16 probeNotes;

// ---- Notes ----

// The FM chip makes a tone by letting one wave bend another. Here two such pairs play together: one
// is the body of the note, and the other a brighter one, an octave up, that fades sooner. Each wave is
// an "operator", and the chip wants them in the order 1, 3, 2, 4. The second in each pair is heard.
#define OPERATORS 4
#define REGISTERS 6
#define PAIRED_OPERATORS 4 // the chip's name for this way to connect them

static const u8 instrument[REGISTERS][OPERATORS] = {
    // Bends   Bends   Heard   Heard
    {0x01, 0x04, 0x01, 0x32}, // 0x30: pitch, as a multiple of the note's, and a slight detuning
    {0x26, 0x30, 0x04, 0x18}, // 0x40: how much quieter than full volume
    {0x1F, 0x1F, 0x14, 0x16}, // 0x50: how fast it starts. Softer than a hammer, faster than a bow
    {0x0B, 0x0E, 0x08, 0x0B}, // 0x60: how fast it falls at first
    {0x06, 0x08, 0x08, 0x09}, // 0x70: how fast it then rings out. Slower than this, and the quiet end turns into
                              // a buzz: the chip has too few steps to draw a wave that small
    {0x34, 0x44, 0x26, 0x36}, // 0x80: where the first turns into the second
};

// Two notes in three are still ringing when the next one comes, so you and the light have three channels each.
#define CHANNELS_EACH 3
typedef enum { YOU, LIGHT } Player;

#define YOUR_VOLUME 0 // these count downwards from the loudest, in steps of 0.75 dB
#define SOFTLY 8

// The chip numbers its channels 0, 1, 2 in each of two halves, but 0, 1, 2, 4, 5, 6 when starting notes.
static void setOperator(u16 half, u16 channel, u16 which, u16 reg, u8 value) {
    YM2612_writeReg(half, reg + which * 4 + channel, value);
}

static void tuneInstruments(void) {
    // The FM chip belongs to the sound processor, which has nothing to do here. So we keep its bus.
    Z80_requestBus(TRUE);
    for (u16 half = 0; half < 2; half++)
        for (u16 channel = 0; channel < CHANNELS_EACH; channel++) {
            for (u16 row = 0; row < REGISTERS; row++)
                for (u16 which = 0; which < OPERATORS; which++) setOperator(half, channel, which, 0x30 + row * 0x10, instrument[row][which]);
            YM2612_writeReg(half, 0xB0 + channel, PAIRED_OPERATORS);
            YM2612_writeReg(half, 0xB4 + channel, 0xC0); // both loudspeakers
        }
}

// Notes are numbered in semitones, as in MIDI: 69 is the A at 440 Hz.
static void playNote(Player player, u16 note, u16 quieter) {
    static const u16 pitches[12] = {644, 682, 723, 766, 811, 859, 910, 965, 1022, 1083, 1147, 1215};
    static u8 next[2];
    const u16 channel = next[player];
    next[player] = channel == CHANNELS_EACH - 1 ? 0 : channel + 1;
    const u16 octave = divu(note, 12) - 1, pitch = pitches[modu(note, 12)];
    const u8 key = player == LIGHT ? channel | 4 : channel;

    YM2612_writeReg(0, 0x28, key); // let go of the channel's last note
    for (u16 which = 2; which < OPERATORS; which++)
        setOperator(player, channel, which, 0x40, min(instrument[1][which] + quieter, 127));
    YM2612_writeReg(player, 0xA4 + channel, octave << 3 | pitch >> 8);
    YM2612_writeReg(player, 0xA0 + channel, pitch & 0xFF);
    YM2612_writeReg(0, 0x28, 0xF0 | key);
    probeNotes++;
}

static u16 harmony = FIRST_HARMONY;

// The oars are a music box. There are four notes along their way, two when you pull and two when
// you reach forward, and harmony decides how many of them you hear. So the song always keeps your pace.
// All the notes come from one scale, D F G A C, so nothing you play can be wrong.
#define SONG_STROKES 8
static const u8 song[SONG_STROKES][4] = {
    {62, 57, 65, 69}, {65, 60, 69, 72}, {60, 55, 67, 62}, {57, 60, 65, 60},
    {62, 65, 69, 74}, {65, 69, 72, 69}, {55, 62, 74, 67}, {60, 65, 69, 62},
};
typedef enum { PULL_BEGINS, HALFWAY_BACK, REACH_BEGINS, HALFWAY_FORWARD } Moment;
#define DEEP_NOTE_FROM 7
#define OCTAVE_FROM 10

static void playMusicBox(Moment moment) {
    static const u8 heardFrom[] = {0, 3, 1, 5};
    static u16 stroke = SONG_STROKES - 1;
    if (moment == PULL_BEGINS) stroke = (stroke + 1) & (SONG_STROKES - 1);
    if (harmony < heardFrom[moment]) return;
    const u16 note = song[stroke][moment];
    playNote(moment < REACH_BEGINS ? YOU : LIGHT, note, moment == PULL_BEGINS ? YOUR_VOLUME : SOFTLY + 2);
    if (moment == PULL_BEGINS && harmony >= DEEP_NOTE_FROM) playNote(YOU, stroke & 1 ? 41 : 38, 6);
    if (moment == REACH_BEGINS && harmony >= OCTAVE_FROM) playNote(LIGHT, note + 12, SOFTLY + 12);
}

// The other sound chip makes noise, which is what water sounds like. 15 is silent.
#define NOISE 3
#define SILENCE 15
static u16 splashAge;
static u16 splashVolume;

static void splash(u16 volume) {
    splashAge = 0;
    splashVolume = volume;
}

// The oar's rush through the water, over the lake lapping at the boat in two uneven rhythms.
static void makeWaterSounds(void) {
    static const u8 swells[2][8] = {{2, 1, 1, 0, 0, 1, 1, 2}, {1, 1, 0, 0, 1, 1, 1, 0}};
    static u16 clock;
    clock++;
    const u16 lapping = 13 + swells[0][(clock >> 5) & 7] + swells[1][modu(clock >> 4, 7)];
    splashAge = min(splashAge + 1, 255);
    const u16 rushing = splashAge < 6 ? splashVolume + 6 - splashAge : splashVolume + ((splashAge - 6) >> 3);
    PSG_setEnvelope(NOISE, min(min(lapping, rushing), SILENCE));
}

// ---- The boat ----

// Positions are in 4096ths of a pixel, and speeds in the same per 300th of a second.
#define PIXEL_BITS 12
#define PIXELS(p) ((s32)(p) << PIXEL_BITS)

#define PUSH_BITS 4 // speeds that add up are 16 times finer, or the weakest would be rounded away
// How the boat gathers speed, and how the water slows it down.
#define PULLING_FORCE 14
#define WATER_BITS 10
#define DRIFT 205 // 15 pixels per second, towards the shore you lean to

#define FAR_SHORE 138
#define NEAR_SHORE 198
#define START_X 84
#define START_Y 158
#define YOUR_PLACE 104 // on the screen

typedef struct {
    s32 x;
    s32 y;
    u16 rest; // since the last stroke
    u16 oars; // from 0, reaching forward, to FULL_SWEEP
    bool isPulling;
} Boat;

typedef struct {
    s32 x;
    s32 y;
    u16 sinceItCalled;
} Light;

typedef struct {
    s16 x;
    s16 y;
    u16 age;
    bool visible;
} Swirl;

#define SWEEP_BITS 4
#define FULL_SWEEP (256 << SWEEP_BITS)

#define SWIRLS 2 // a line only has room for 320 pixels of sprites, and the rings around them are wide
#define SWIRL_LIFE SECONDS(5)
#define RIPPLE_LIFE SECONDS(2.4)

static u16 tick;
static Boat you;
static Light light;
static s16 yourDrift;
static u16 yourSpeed;
static u16 glow;
static u16 rippleReach;
static u8 bandLevels[BANDS];
static const s8 *bandWaves[BANDS];
static Swirl swirls[SWIRLS];
static s16 camera;
static s16 firstBankColumn, firstNearColumn; // that are drawn, see Scenery

// Copies for the tests.
u16 probeFrame;
u16 probeX;
u16 probeY;
u16 probeCamera;
u16 probeOars;
u16 probeSpeed;
u16 probeHarmony;
u16 probeAurora;
u16 probeGlow;
u16 probeAwake;
u16 probeLead;
u16 probeLightX;
u16 probeLateFrames;

static inline s16 pixel(s32 position) {
    return position >> PIXEL_BITS;
}

// ---- Strokes ----

static void addSwirl(void) {
    static u16 next;
    swirls[next] = (Swirl){pixel(you.x) + 12, pixel(you.y) + 6, 0, TRUE};
    next = next + 1 < SWIRLS ? next + 1 : 0;
}

static u16 sinceYouRowed;
static bool isAlone = TRUE; // nobody has rowed for so long that the lake goes dark

// An even pace is one stroke that takes about as long as the last one. It doesn't matter which pace it is.
static void listenForAnEvenPace(u16 time, bool wasFull) {
    static u16 lastTime;
    if (!wasFull) {
        harmony = harmony > 2 ? harmony - 2 : 0;
        lastTime = 0;
        return;
    }
    if (time < SOONEST_BEAT || time > LATEST_BEAT) return;
    if (!lastTime) harmony = max(harmony, 1);
    else if (abs((s16)(time - lastTime)) < time / 5) harmony = min(harmony + 1, FULL_HARMONY);
    lastTime = time;
}

static u16 pullTime;
static u16 pullBegan, pullEnded; // where the oars were

static u16 leanStep(void) {
    return divu(times(FULL_SWEEP, tick), QUICKEST_LEAN + harmony * SLOWER_PER_HARMONY);
}

static bool passesTheMiddle(u16 from, u16 to) {
    return (from < FULL_SWEEP / 2) != (to < FULL_SWEEP / 2);
}

static void beginStroke(void) {
    static u16 lastBegan;
    static u16 strokes;
    const u16 now = vtimer;
    const bool wasFull = pullEnded > pullBegan + FULL_SWEEP / 2;
    if (strokes) listenForAnEvenPace(min(now - lastBegan, 1000) * tick, wasFull || strokes == 1);
    strokes = min(strokes + 1, 2);
    lastBegan = now;
    pullBegan = you.oars;
    isAlone = FALSE;
    addSwirl();
    playMusicBox(PULL_BEGINS);
    splash(9);
    rippleReach = 0;
}

static void leanBack(void) {
    // Pressing again halfway through is the same stroke. The next one begins when you have leaned forward.
    if (!you.isPulling) {
        pullTime = 0;
        if (you.oars + FULL_SWEEP / 16 <= pullEnded) beginStroke();
    }
    you.isPulling = TRUE;
    const u16 grip = pullTime >= BITE ? 256 : divu((u32)pullTime << 8, BITE);
    yourSpeed += times(PULLING_FORCE * tick, grip) >> 8;
    pullTime += tick;
    const u16 before = you.oars;
    you.oars = pullEnded = min(before + leanStep(), FULL_SWEEP);
    if (passesTheMiddle(before, you.oars)) playMusicBox(HALFWAY_BACK);
    you.rest = sinceYouRowed = 0;
}

static void reachForward(void) {
    const u16 before = you.oars, step = leanStep();
    you.oars = before > step ? before - step : 0;
    if (before == pullEnded && before > FULL_SWEEP / 2) playMusicBox(REACH_BEGINS);
    if (passesTheMiddle(before, you.oars)) playMusicBox(HALFWAY_FORWARD);
}

static void rowYourBoat(bool leansLeft, bool leansRight) {
    if (leansRight && !leansLeft && you.oars < FULL_SWEEP) {
        leanBack();
        return;
    }
    you.isPulling = FALSE;
    you.rest = min(you.rest + tick, GLIDE);
    if (leansLeft && !leansRight && you.oars) reachForward();
}

static void glide(void) {
    yourSpeed -= min((u16)(times(yourSpeed, tick) >> WATER_BITS) + tick, yourSpeed);
    you.x += times(yourSpeed >> PUSH_BITS, tick);
}

// Up and down don't row. They let the boat drift sideways, which leaves the water still.
static void lean(s16 wanted) {
    const s16 change = clamp(wanted - yourDrift, -DRIFT / 12, DRIFT / 12);
    yourDrift += change;
    you.y = clamp(you.y + (s32)yourDrift * (s16)tick, PIXELS(FAR_SHORE), PIXELS(NEAR_SHORE));
}

static bool hasRowed;

// The stroke that shows you how: forward, back and forward again.
#define HELP SECONDS(3.2)
#define HELP_PULLS_FROM SECONDS(0.7)
#define HELP_PULLS_TO SECONDS(1.95)
static u16 helping = HELP;

static void listenToThePad(void) {
    static u16 previous;
    const u16 pad = JOY_readJoypad(JOY_1);
    const u16 pressed = pad & ~previous;
    previous = pad;
    if (pressed) {
        hasRowed = TRUE;
        helping = HELP;
    }
    const bool isHelping = helping < HELP, helpPulls = helping >= HELP_PULLS_FROM && helping < HELP_PULLS_TO;
    helping = min(helping + tick, HELP);
    rowYourBoat(pad & BUTTON_LEFT || (isHelping && !helpPulls), pad & BUTTON_RIGHT || (isHelping && helpPulls));
    lean(pad & BUTTON_UP ? -DRIFT : pad & BUTTON_DOWN ? DRIFT : 0);
}

// ---- Round the lake ----

// The lake is round, so the shore you row along is a loop. The layers of the picture move at different
// speeds, and a lap this long takes each of them a whole number of turns.
#define LAP (NEAR_WATER_COLUMNS * 8)

static bool hasComeRound;

static void comeRound(void) {
    if (you.x < PIXELS(LAP)) return;
    hasComeRound = TRUE;
    you.x -= PIXELS(LAP);
    light.x -= PIXELS(LAP);
    for (u16 i = 0; i < SWIRLS; i++) swirls[i].x -= LAP;
    firstNearColumn -= LAP / 8;
    firstBankColumn -= LAP / 16;
}

static s16 onScreen(s16 x) {
    const s16 distance = x - camera;
    return distance < -LAP / 2 ? distance + LAP : distance;
}

// ---- The light ----

// It waits at places where something sleeps. When you come and rest your oars there, it wakes up.
typedef enum { LILIES, HOUSE, FIREFLIES, SWANS, PLACES } Place;
static const s16 places[] = {LILY_POND, HOUSE_BY_THE_WATER, DEER_BY_THE_WATER, SWANS_ON_THE_LAKE};
#define ONE_BY_ONE SECONDS(0.5)
#define IN_A_GROUP 7
#define NEARBY 45
#define TOO_FAR_PAST 80
#define ARRIVED SECONDS(1.3)
#define WAKING SECONDS(5)
#define FARTHEST_LEAD 150 // or it would leave the picture
#define LIGHT_START_LEAD 60
#define LIGHT_Y 142

#define COMES_CLOSE 36
#define TURNS_BACK 112
#define INVITATION SECONDS(7)
#define SHOWS_HOW SECONDS(9)

static u16 waking; // time left
static u16 wakingPlace;
static bool isAwake[PLACES];

// Before the first stroke, it comes up to you, turns back and waits. If that isn't enough, the oars show you.
static s16 invite(void) {
    static u16 waited, step;
    const bool wasClose = step < INVITATION / 2;
    step = step + tick >= INVITATION ? 0 : step + tick;
    const bool isClose = step < INVITATION / 2;
    if (isClose != wasClose) playNote(LIGHT, isClose ? 69 : 74, SOFTLY);
    const bool hadShown = waited >= SHOWS_HOW;
    waited = min(waited + tick, SHOWS_HOW);
    if (waited == SHOWS_HOW && !hadShown) helping = 0;
    return isClose ? COMES_CLOSE : TURNS_BACK;
}

static void wakeUp(u16 which) {
    // Each lily and each firefly has a note.
    static const u8 rising[IN_A_GROUP] = {57, 60, 62, 65, 69, 72, 74}, dancing[IN_A_GROUP] = {74, 69, 72, 65, 69, 62, 65};
    const u16 before = waking;
    waking = waking > tick ? waking - tick : 0;
    const u16 was = divu(WAKING - before, ONE_BY_ONE), now = divu(WAKING - waking, ONE_BY_ONE);
    if ((which != LILIES && which != FIREFLIES) || now == was || !now || now > IN_A_GROUP) return;
    playNote(now & 1 ? LIGHT : YOU, (which == LILIES ? rising : dancing)[now - 1], SOFTLY);
}

static void beginToWake(u16 which) {
    waking = WAKING;
    wakingPlace = which;
    isAwake[which] = TRUE;
    awake++;
    if (which != HOUSE && which != SWANS) return;
    // The house and the swans have a whole chord.
    playNote(YOU, which == HOUSE ? 50 : 53, 4);
    playNote(LIGHT, 65, SOFTLY);
    playNote(LIGHT, 69, SOFTLY);
    playNote(LIGHT, 74, SOFTLY);
}

// A place you have rowed past is a whole lap away.
static s16 distanceTo(s16 place) {
    const s16 distance = place - pixel(you.x);
    return distance < -TOO_FAR_PAST ? distance + LAP : distance;
}

static u16 nextPlace(void) {
    u16 nearest = PLACES;
    for (u16 i = 0; i < PLACES; i++)
        if (!isAwake[i] && (nearest == PLACES || distanceTo(places[i]) < distanceTo(places[nearest]))) nearest = i;
    return nearest;
}

#define ON_THE_JETTY 30

static bool isHome(void) {
    return hasComeRound && you.rest > ARRIVED && abs(pixel(you.x) - ON_THE_JETTY) < 110;
}

static s16 howFarAheadTheLightWantsToBe(void) {
    if (!hasRowed) return invite();
    if (isHome()) return ON_THE_JETTY - pixel(you.x);
    if (waking) {
        wakeUp(wakingPlace);
        return max(distanceTo(places[wakingPlace]), 0) + 40;
    }
    const u16 next = nextPlace();
    if (next == PLACES) return FARTHEST_LEAD;
    const s16 distance = distanceTo(places[next]);
    if (abs(distance) < NEARBY && you.rest > ARRIVED) beginToWake(next);
    return min(distance + 20, FARTHEST_LEAD);
}

static void moveTheLight(void) {
    static const s8 bob[16] = {0, 1, 2, 3, 3, 3, 2, 1, 0, -1, -2, -3, -3, -3, -2, -1};
    light.x += (you.x + PIXELS(howFarAheadTheLightWantsToBe()) - light.x) >> 5;
    light.y = PIXELS(LIGHT_Y + bob[(probeFrame >> 3) & 15]);
    light.sinceItCalled = min(light.sinceItCalled + tick, SECONDS(5));
    const bool isCalling = hasRowed && !waking && nextPlace() < PLACES;
    if (!isCalling || light.sinceItCalled < SECONDS(5)) return;
    light.sinceItCalled = 0;
    playNote(LIGHT, 74, SOFTLY + 4);
}

static s16 lightX(void) {
    return pixel(light.x) - camera;
}

// ---- Water ----

#define GENTLE 2 // how restless the water is behind the oars

static void approach(u16 *level, u16 wanted) {
    if (*level < wanted) ++*level;
    else if (*level > wanted) --*level;
}

// A stroke's ripples start at the boat and spread. The water is restless where they have been.
static void spreadRipples(u16 restless) {
    rippleReach++;
    const s16 boatBand = (pixel(you.y) - WATERLINE) / 8;
    for (s16 band = 0; band < BANDS; band++) {
        const bool reached = abs(band - boatBand) <= rippleReach;
        if (bandLevels[band] > restless) bandLevels[band]--;
        else if (reached && bandLevels[band] < restless) bandLevels[band]++;
    }
}

static void loseThePace(void) {
    sinceYouRowed += tick;
    if (sinceYouRowed <= LATEST_BEAT) return;
    sinceYouRowed -= FADES_EVERY;
    if (harmony) harmony--;
    else isAlone = TRUE;
}

static void approachSlowly(u16 *level, u16 wanted, u16 *waited, u16 every) {
    *waited += tick;
    if (*waited < every) return;
    *waited = 0;
    approach(level, wanted);
}

static void lightTheLake(void) {
    static u16 glowWaited, auroraWaited;
    loseThePace();
    const u16 wanted = isAlone ? 0 : min(FIRST_GLOW + harmony * GLOW_PER_HARMONY, FULL_GLOW);
    approachSlowly(&glow, wanted, &glowWaited, glow < wanted ? BRIGHTENS_EVERY : DIMS_EVERY);
    approachSlowly(&aurora, min(harmony > 1 ? (harmony - 1) * 4 : 0, WHOLE_AURORA), &auroraWaited, AURORA_UNFOLDS_EVERY);
    if (probeFrame % 3 == 0) spreadRipples(you.rest < SECONDS(2.5) ? GENTLE : 0);
}

// Finding a band's waves takes a multiplication, so it's done once per frame. The numbers are kept to
// 16 bits because the processor can't multiply longer ones by itself, and the detour is slow.
static void makeWaves(void) {
    const u16 phase = (probeFrame >> 1) & (WAVE_PHASES - 1);
    for (u16 band = 0; band < BANDS; band++) {
        const u16 row = bandLevels[band] * WAVE_PHASES + phase;
        bandWaves[band] = &WAVES[times(row, WATER_LINES) + band * 8];
    }
}

// The northern lights hang like a curtain in a draught: each row of the water follows the one above it.
static s16 swayOf(u16 band) {
    static const s8 sway[32] = {0, 1, 2, 3, 4, 4, 5, 5, 5, 5, 5, 4, 4, 3, 2, 1, 0, -1, -2, -3, -4, -4, -5, -5, -5, -5, -5, -4, -4, -3, -2, -1};
    return sway[((probeFrame >> 5) - band) & 31];
}

// The console can push every line of the picture sideways by its own distance. That gives both the
// ripples and the depth: the mist, the bank, the hills and the near water pass at different speeds.
static void scrollEverything(void) {
    static s16 shifts[LINES][2];
    s16 *line = shifts[0];
    const s16 bank = -(camera >> 1), hills = -(camera >> 3);
    // A faint wind. Any stronger, and it would hide which way you are going.
    const s16 drift = bank - (probeFrame >> 6);
    for (u16 i = WATERLINE; i; i--) {
        *line++ = bank;
        *line++ = drift;
    }
    for (u16 band = 0; band < BANDS; band++) {
        const s8 *wave = bandWaves[band];
        const s16 front = band < NEAR_BAND ? bank : -camera;
        const s16 back = band < HILL_BANDS ? hills : swayOf(band);
        for (u16 i = 8; i; i--) {
            const s16 shift = *wave++;
            *line++ = front + shift;
            *line++ = back + shift;
        }
    }
    DMA_queueDma(DMA_VRAM, shifts, VDP_HSCROLL_TABLE, LINES * 2, 2);
}

// ---- Colours ----

#define THIRD_SKY_COLOUR 3 // the ones before it are where the sky is brightest

static u16 colours[COLOURS];

static inline u16 mix(u16 from, u16 to, u16 part, u16 bits) {
    return (u16)(times(from, (1 << bits) - part) + times(to, part)) >> bits;
}

// The windows have a colour of their own, so the house can sleep in the colour of its walls.
static bool isAWindowAsleep(u16 number) {
    return !isAwake[HOUSE] && (number == WINDOW_COLOUR || number == 16 + WINDOW_COLOUR);
}

// Which of the northern lights' colours a colour turns into.
#define NOT_LIT 5
static u16 lightsIn(u16 number) {
    switch (number) {
        case 0: return 0;
        case 2: return 1;
        case 16 + LIT_COLOUR_0: return 2;
        case 16 + LIT_COLOUR_1: return 3;
        case 16 + LIT_COLOUR_2: return 4;
        default: return NOT_LIT;
    }
}

static u16 mixColour(u16 number) {
    const u16 which = aurora ? lightsIn(number) : NOT_LIT;
    const u16 at = (isAWindowAsleep(number) ? number + DARK_COLOUR - WINDOW_COLOUR : number) * 3;
    u16 parts[3];
    for (u16 i = 0; i < 3; i++) {
        const u16 dusk = mix(LAKE_DUSK_DARK[at + i], LAKE_DUSK_GLOWING[at + i], glow, 5);
        const u16 night = mix(LAKE_NIGHT_DARK[at + i], LAKE_NIGHT_GLOWING[at + i], glow, 5);
        u16 part = mix(dusk, night, nightfall, 5);
        if (which != NOT_LIT) part = mix(part, NORTHERN_LIGHTS[which * 3 + i], aurora, 5);
        parts[i] = (part + 16) >> 5;
    }
    return RGB3_3_3_TO_VDPCOLOR(parts[0], parts[1], parts[2]);
}

// A colour is three numbers from 0 to 7 in one word: 0000 BBB0 GGG0 RRR0.
static u16 oneShadeCloser(u16 colour, u16 wanted) {
    for (u16 one = 0x002; one <= 0x200; one <<= 4) {
        const u16 primary = one * 7;
        if ((colour ^ wanted) & primary) return (colour & primary) < (wanted & primary) ? colour + one : colour - one;
    }
    return colour;
}

// Until they appear, the northern lights must have exactly the colours of the sky around them.
static void hideTheNorthernLights(void) {
    static const u8 lights[] = {LIT_COLOUR_0, LIT_COLOUR_1, LIT_COLOUR_2};
    for (u16 i = 0; i < 3; i++) colours[16 + lights[i]] = colours[16 + THIRD_SKY_COLOUR + i];
}

// One shade is a big step when it colours a fifth of the picture, and several at once look like a flash.
// So only one shade of one colour changes at a time.
#define FRAMES_PER_SHADE 7

static void mixAllColours(void) {
    for (u16 i = 0; i < COLOURS; i++) colours[i] = mixColour(i);
}

static void mixSomeColours(u16 count) {
    static u16 next, sinceAShade;
    sinceAShade++;
    while (count--) {
        const u16 wanted = mixColour(next);
        if (colours[next] != wanted) {
            if (sinceAShade < FRAMES_PER_SHADE) break;
            sinceAShade = 0;
            colours[next] = oneShadeCloser(colours[next], wanted);
        }
        next = (next + 1) % COLOURS;
    }
    if (!aurora) hideTheNorthernLights();
    PAL_setColors(0, colours, COLOURS, DMA_QUEUE);
}

// ---- Scenery ----

// A stretch of scenery that is longer than the plane. The plane is a loop, so each column is drawn
// just before it slides into view, over one that has left on the other side.
#define MARGIN 12
static u16 onMap(s16 column, u16 columns) {
    return column < 0 ? column + columns : column >= columns ? column - columns : column;
}

// The same tiles twice: upright and pale in the mist, and upside down in the water.
static void drawBankColumn(s16 column) {
    const u16 *tile = &BANK[(BANK_ROWS - 1) * BANK_COLUMNS + onMap(column, BANK_COLUMNS)];
    const u16 x = column & (PLANE_COLUMNS - 1);
    for (u16 height = 0; height < BANK_ROWS; height++, tile -= BANK_COLUMNS) {
        if (height < WATER_ROW)
            VDP_setTileMapXY(BG_A, *tile + TILE_ATTR_FULL(MIST, FALSE, FALSE, FALSE, TILE_USER_INDEX), x, WATER_ROW - 1 - height);
        VDP_setTileMapXY(BG_A, (*tile ^ TILE_ATTR_VFLIP_MASK) + TILE_ATTR_FULL(WATER, FALSE, FALSE, FALSE, TILE_USER_INDEX), x, WATER_ROW + height);
    }
}

static void drawNearColumn(s16 column) {
    const u16 *tile = &NEAR_WATER[onMap(column, NEAR_WATER_COLUMNS)];
    for (u16 row = NEAR_ROW; row < ROWS; row++, tile += NEAR_WATER_COLUMNS)
        VDP_setTileMapXY(BG_A, *tile + TILE_ATTR_FULL(WATER, FALSE, FALSE, FALSE, TILE_USER_INDEX), column & (PLANE_COLUMNS - 1), row);
}

static void drawColumnsUpTo(s16 *first, s16 wanted, void (*draw)(s16)) {
    for (; *first < wanted; ++*first) draw(*first + PLANE_COLUMNS);
    while (*first > wanted) draw(--*first);
}

static void followYou(void) {
    camera = pixel(you.x) - YOUR_PLACE;
    drawColumnsUpTo(&firstNearColumn, (camera >> 3) - MARGIN, drawNearColumn);
    drawColumnsUpTo(&firstBankColumn, (camera >> 4) - MARGIN, drawBankColumn);
}

static void drawRow(VDPPlane plane, u16 row, const u16 *tiles, u16 attributes) {
    for (u16 column = 0; column < PLANE_COLUMNS; column++) VDP_setTileMapXY(plane, attributes ^ (tiles[column] + TILE_USER_INDEX), column, row);
}

static void drawLake(void) {
    for (u16 row = 0; row < WATER_ROW; row++) drawRow(BG_B, row, &MIST_MAP[row * PLANE_COLUMNS], TILE_ATTR(MIST, TRUE, FALSE, FALSE));
    for (u16 row = WATER_ROW; row < ROWS; row++) drawRow(BG_B, row, &LAKE_SKY[(row - WATER_ROW) * PLANE_COLUMNS], TILE_ATTR(WATER, FALSE, FALSE, FALSE));
    camera = START_X - YOUR_PLACE;
    firstNearColumn = (camera >> 3) - MARGIN - PLANE_COLUMNS;
    firstBankColumn = (camera >> 4) - MARGIN - PLANE_COLUMNS;
}

// ---- Sprites ----

static u16 spriteCount;

static void addSprite(s16 x, s16 y, u8 size, u16 attributes) {
    if (x <= -32 || x >= COLUMNS * 8 || y >= LINES) return;
    VDPSprite *sprite = &vdpSpriteCache[spriteCount++];
    sprite->x = x + 0x80;
    sprite->y = y + 0x80;
    sprite->size = size;
    sprite->link = spriteCount;
    sprite->attribut = attributes + TILE_USER_INDEX;
}

static void addStrip(s16 x, s16 y, u16 tile, u16 attributes) {
    addSprite(x, y, SPRITE_SIZE(4, 1), attributes + tile);
    addSprite(x + 32, y, SPRITE_SIZE(2, 1), attributes + tile + 4);
}

static u16 oarPosition(void) {
    return min(times(you.oars >> SWEEP_BITS, OAR_POSITIONS) >> 8, OAR_POSITIONS - 1);
}

// The rower leans back in three steps, while the oars take six.
static u16 rowerTile(void) {
    return ROWING_TILE + (oarPosition() >> 1) * BOAT_TILES;
}

#define LIFTED 4 // pixels, when the blades are out of the water

static void drawBoat(s16 x, s16 y) {
    const u16 position = oarPosition(), lift = you.isPulling ? 0 : LIFTED;
    const u16 attributes = TILE_ATTR(THINGS, FALSE, FALSE, FALSE);
    addSprite(x - 16, y - 14 - lift, SPRITE_SIZE(4, 3), attributes + NEAR_OAR_TILE + position * 12);
    for (u16 strip = 0; strip < 4; strip++) addStrip(x - 24, y - 30 + strip * 8, rowerTile() + strip * 6, attributes);
    addSprite(x - 16, y - 18 - lift, SPRITE_SIZE(4, 1), attributes + FAR_OAR_TILE + position * 4);
}

static s16 waveAt(s16 y) {
    const s16 line = y - WATERLINE;
    return line < 0 || line >= WATER_LINES ? 0 : bandWaves[line >> 3][line & 7];
}

static void drawReflection(s16 x, s16 y) {
    const u16 attributes = TILE_ATTR(REFLECTIONS, FALSE, TRUE, FALSE);
    // The oar meets its reflection where the blade touches the water, which is closer to you than the keel is.
    const s16 blade = y + (you.isPulling ? 4 : 4 + LIFTED);
    addSprite(x - 16 + waveAt(blade + 12), blade, SPRITE_SIZE(4, 3), attributes + NEAR_OAR_TILE + oarPosition() * 12);
    for (u16 strip = 0; strip < 4; strip++) {
        const s16 top = y + 2 + strip * 8;
        addStrip(x - 24 + waveAt(top), top, rowerTile() + (3 - strip) * 6, attributes);
    }
}

// A quarter of a ring, mirrored four times. The quarters slide apart until the next, larger picture takes over.
static void drawRipple(s16 x, s16 y, u16 age) {
    static const struct { u16 tile, width, height; } quarters[] = {{RIPPLE_0_TILE, 2, 1}, {RIPPLE_1_TILE, 3, 1}, {RIPPLE_2_TILE, 4, 2}};
    if (age >= RIPPLE_LIFE) return;
    const u16 size = divu(times(age, 3), RIPPLE_LIFE);
    const s16 apart = divu(times(age - size * (RIPPLE_LIFE / 3), 8), RIPPLE_LIFE / 3), down = apart / 3;
    const u16 width = quarters[size].width, height = quarters[size].height;
    const u16 tile = TILE_ATTR(THINGS, FALSE, FALSE, FALSE) + quarters[size].tile;
    const s16 left = x - apart - width * 8, top = y - down - height * 8;
    addSprite(x + apart, y + down, SPRITE_SIZE(width, height), tile);
    addSprite(left, y + down, SPRITE_SIZE(width, height), tile | TILE_ATTR_HFLIP_MASK);
    addSprite(x + apart, top, SPRITE_SIZE(width, height), tile | TILE_ATTR_VFLIP_MASK);
    addSprite(left, top, SPRITE_SIZE(width, height), tile | TILE_ATTR_HFLIP_MASK | TILE_ATTR_VFLIP_MASK);
}

static void drawSwirls(void) {
    static const u16 pictures[] = {SWIRL_0_TILE, SWIRL_1_TILE, SWIRL_2_TILE, SWIRL_3_TILE};
    for (Swirl *swirl = swirls; swirl < &swirls[SWIRLS]; swirl++) {
        if (!swirl->visible) continue;
        const s16 x = swirl->x - camera;
        const u16 picture = swirl->age < SECONDS(0.2) ? 0 : swirl->age < SECONDS(0.7) ? 1 : swirl->age < SECONDS(2.2) ? 2 : 3;
        addSprite(x - 16, swirl->y - 8, SPRITE_SIZE(4, 2), TILE_ATTR(THINGS, FALSE, FALSE, FALSE) + pictures[picture]);
        drawRipple(x, swirl->y, swirl->age);
        swirl->age += tick;
        if (swirl->age >= SWIRL_LIFE) swirl->visible = FALSE;
    }
}

static void drawTheLight(void) {
    static const u16 streaks[] = {STREAK_0_TILE, STREAK_1_TILE};
    const s16 x = lightX() - 8, y = pixel(light.y);
    const u16 flicker = (probeFrame >> 4) & 1;
    addSprite(x, y - 8, SPRITE_SIZE(2, 2), TILE_ATTR(THINGS, FALSE, FALSE, FALSE) + (flicker || waking ? WISP_1_TILE : WISP_0_TILE));
    addSprite(x, LIGHT_Y + 12, SPRITE_SIZE(2, 4), TILE_ATTR(REFLECTIONS, FALSE, FALSE, FALSE) + streaks[flicker]);
}

// They open one after the other, from the middle of the pond and outwards.
static void drawLilies(void) {
    static const u16 pictures[] = {LILY_0_TILE, LILY_1_TILE, LILY_2_TILE};
    const bool isOpening = waking && wakingPlace == LILIES;
    for (u16 i = 0; i < POND_LILIES; i++) {
        u16 opened = isAwake[LILIES] ? 2 : 0;
        if (isOpening) {
            const u16 time = WAKING - waking, begins = (i + 1) * ONE_BY_ONE;
            opened = time < begins ? 0 : time < begins + SECONDS(0.4) ? 1 : 2;
        }
        addSprite(onScreen(LILY_POND + pond[i][0]) - 8, pond[i][1] - 5, SPRITE_SIZE(2, 1), TILE_ATTR(THINGS, FALSE, FALSE, FALSE) + pictures[opened]);
    }
}

// They come out one after the other, and then each drifts and glimmers in its own time.
static void drawFireflies(void) {
    static const s8 around[16] = {0, 3, 6, 8, 9, 8, 6, 3, 0, -3, -6, -8, -9, -8, -6, -3};
    static const s16 homes[IN_A_GROUP][2] = {{-34, 122}, {52, 106}, {8, 130}, {96, 118}, {-70, 104}, {74, 140}, {28, 98}};
    if (!isAwake[FIREFLIES]) return;
    const u16 out = waking && wakingPlace == FIREFLIES ? divu(WAKING - waking, ONE_BY_ONE) : IN_A_GROUP;
    for (u16 i = 0; i < min(out, IN_A_GROUP); i++) {
        const u16 time = (probeFrame >> 4) + i * 5;
        const s16 x = onScreen(DEER_BY_THE_WATER + homes[i][0]) + around[(time >> 1) & 15], y = homes[i][1] + (around[time & 15] >> 1);
        addSprite(x, y, SPRITE_SIZE(1, 1), TILE_ATTR(THINGS, FALSE, FALSE, FALSE) + (time & 4 ? FIREFLY_1_TILE : FIREFLY_0_TILE));
    }
}

#define SWIMS 220 // pixels, before they rest again

static void drawSwans(void) {
    static const s16 swans[2][2] = {{-26, 116}, {18, 124}};
    static u16 swum;
    const bool areAwake = isAwake[SWANS];
    if (areAwake && !(waking && wakingPlace == SWANS) && swum < SWIMS && probeFrame % 5 == 0) swum++;
    const u16 tile = areAwake ? SWAN_AWAKE_TILE : SWAN_ASLEEP_TILE;
    for (u16 i = 0; i < 2; i++) {
        const s16 x = onScreen(SWANS_ON_THE_LAKE + swans[i][0] + swum), y = swans[i][1];
        addSprite(x, y - 24, SPRITE_SIZE(3, 3), TILE_ATTR(THINGS, FALSE, FALSE, FALSE) + tile);
        addSprite(x + waveAt(y + 8), y, SPRITE_SIZE(3, 3), TILE_ATTR(REFLECTIONS, FALSE, TRUE, FALSE) + tile);
    }
}

static void drawJetty(void) {
    for (u16 part = 0; part < 2; part++)
        addSprite(onScreen(part * 32), 128, SPRITE_SIZE(4, 3), TILE_ATTR(THINGS, FALSE, FALSE, FALSE) + JETTY_TILE + part * 12);
}

// The first sprites are in front.
static void drawSprites(void) {
    spriteCount = 0;
    const s16 x = pixel(you.x) - camera, y = pixel(you.y);
    drawTheLight();
    drawBoat(x, y);
    drawJetty();
    drawLilies();
    drawFireflies();
    drawSwans();
    drawSwirls();
    drawReflection(x, y);
    vdpSpriteCache[spriteCount - 1].link = 0;
    VDP_updateSprites(spriteCount, DMA_QUEUE);
}

// ---- Putting it together ----

static void setUp(void) {
    VDP_setEnable(FALSE);
    VDP_setScrollingMode(HSCROLL_LINE, VSCROLL_PLANE);
    VDP_loadTileData(tiles, TILE_USER_INDEX, TILES, DMA);
    tick = IS_PAL_SYSTEM ? 6 : 5;
    splashVolume = SILENCE;
    PSG_setNoise(PSG_NOISE_TYPE_WHITE, PSG_NOISE_FREQ_CLOCK8);
    tuneInstruments();
    you = (Boat){PIXELS(START_X), PIXELS(START_Y), GLIDE, FULL_SWEEP / 2, FALSE};
    pullEnded = FULL_SWEEP;
    light = (Light){you.x + PIXELS(LIGHT_START_LEAD), PIXELS(LIGHT_Y), 0};
    drawLake();
    followYou();
    mixAllColours();
    mixSomeColours(1);
    VDP_setEnable(TRUE);
}

#define NIGHT_HAS_FALLEN 1900 // pixels from the jetty

static void letTheNightFall(void) {
    if (!hasComeRound) nightfall = clamp((pixel(you.x) - START_X) / ((NIGHT_HAS_FALLEN - START_X) / NIGHTFALL), 0, NIGHTFALL);
}

int main(bool hard) {
    setUp();
    SYS_doVBlankProcess();
    u32 lastFrame = vtimer;
    while (TRUE) {
        listenToThePad();
        glide();
        comeRound();
        moveTheLight();
        letTheNightFall();
        followYou();
        lightTheLake();
        makeWaterSounds();
        makeWaves();
        scrollEverything();
        mixSomeColours(5);
        drawSprites();
        SYS_doVBlankProcess();

        probeFrame++;
        probeX = pixel(you.x);
        probeY = pixel(you.y);
        probeCamera = camera;
        probeOars = you.oars >> SWEEP_BITS;
        probeSpeed = yourSpeed;
        probeHarmony = harmony;
        probeAurora = aurora;
        probeGlow = glow;
        probeAwake = awake;
        probeLead = pixel(light.x) - pixel(you.x);
        probeLightX = lightX();
        probeLateFrames += vtimer - lastFrame - 1;
        lastFrame = vtimer;
    }
}
