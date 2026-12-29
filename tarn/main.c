#include <genesis.h>

#include "art.h"

// ---- Time ----

// Everything here is timed in 300ths of a second. An American console draws 60 pictures per second and
// a European one 50, so a picture is 5 or 6 of these, and both row equally fast.
#define SECONDS(s) ((u16)((s) * 300))
#define GLIDE SECONDS(7) // how long the boat glides after a stroke

// The rower sits with their back to where the boat is going. Leaning right pulls the oars, and leaning left
// reaches forward for the next stroke. It takes as long as it takes, and both are equally slow.

// Harmony is what you get for following the oars all the way, back and forward. It makes the leaning slower, so that
// the boat leads you to a calmer pace, and brings out the stars. When it's full, the song begins.
#define FULL_HARMONY 12
static const u16 leanTimes[FULL_HARMONY + 1] = { // each about an eighth longer than the last, up to a slow breath
    SECONDS(1.2), SECONDS(1.35), SECONDS(1.52), SECONDS(1.71), SECONDS(1.92), SECONDS(2.16), SECONDS(2.43),
    SECONDS(2.73), SECONDS(3.08), SECONDS(3.46), SECONDS(3.89), SECONDS(4.38), SECONDS(4.82),
};
#define FIRST_HARMONY 0
#define LOOKS_AROUND_FOR SECONDS(8) // which isn't a mistake, so harmony stays that long
#define FADES_EVERY SECONDS(3)

// The first half of the lake gives, and the second half takes away. From the middle and on, everything winds down
// little by little, however well you row: the voices leave, and the lake gets darker.
#define GETS_SLEEPY_AT 3800 // pixels
#define IS_SLEEPY_AT 6360
#define ALL_ASLEEP 32
#define SLEEPY_VOICES 1
#define SLEEPY_LIGHT 5

// How brightly the lake glows. The console only has eight shades of each primary colour, so a
// quick change always shows as flashing. That's why the light never follows a single stroke, only your pace.
#define FULL_GLOW 32
#define FIRST_GLOW 10
#define GLOW_PER_HARMONY 3
#define BRIGHTENS_EVERY SECONDS(0.4)
#define DIMS_EVERY SECONDS(1)
#define STARS_COME_OUT_EVERY SECONDS(0.5)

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
static u16 starlight;
static u16 windowLight; // in the house by the water, 0-32
#define ALL_STARS 32
#define NIGHTFALL 32
static u16 nightfall; // from the first colours of the evening to the last of the night

u16 probeNotes;

// ---- Notes ----

// The FM chip makes a tone by letting one wave bend another. Here two such pairs play together: one
// is the body of the note, and the other a brighter one that fades sooner. Each wave is an "operator",
// and the chip wants them in the order 1, 3, 2, 4. The second in each pair is heard.
#define OPERATORS 4
#define REGISTERS 6
#define PAIRED_OPERATORS 4 // the chip's name for this way to connect them

// The rows are the registers:
//   0x30: pitch, as a multiple of the note's
//   0x40: how much quieter than full volume
//   0x50: how fast it starts
//   0x60: how fast it falls at first
//   0x70: how fast it then rings out. Too slow, and the quiet end turns into a buzz: the chip has too few
//         steps to draw a wave that small
//   0x80: where the first turns into the second, and how fast it ends when the note is let go
typedef enum { BELL, BASS, PAD } Instrument;
static const u8 instruments[][REGISTERS][OPERATORS] = {
    // Bends  Bends Heard Heard
    [BELL] = {{0x01, 0x04, 0x01, 0x02}, // softer than a hammer, faster than a bow
              {0x26, 0x30, 0x04, 0x18},
              {0x1F, 0x1F, 0x14, 0x16},
              {0x0B, 0x0E, 0x08, 0x0B},
              {0x06, 0x08, 0x08, 0x09},
              {0x34, 0x44, 0x26, 0x36}},
    [BASS] = {{0x01, 0x01, 0x01, 0x02}, // small loudspeakers can't play the lowest notes, but they can play its octave
              {0x22, 0x32, 0x04, 0x14},
              {0x12, 0x12, 0x10, 0x10},
              {0x09, 0x09, 0x07, 0x07},
              {0x05, 0x05, 0x06, 0x06},
              {0x26, 0x26, 0x26, 0x26}},
    [PAD] = {{0x01, 0x01, 0x01, 0x02}, // swells like a breath
             {0x2D, 0x32, 0x04, 0x16},
             {0x08, 0x08, 0x08, 0x08},
             {0x05, 0x05, 0x05, 0x05},
             {0x07, 0x07, 0x07, 0x07},
             {0x16, 0x16, 0x16, 0x16}},
};

// One for each of the chip's channels. The tune has two, so that a note can fade while the next one begins.
typedef enum { TUNE, TUNE_TOO, DEEP, LOW, HIGH, SPARKLE, VOICES } Voice;
static const u8 instrumentOf[VOICES] = {BELL, BELL, BASS, PAD, PAD, BELL};

// The chip numbers its channels 0, 1, 2 in each of two halves, but 0, 1, 2, 4, 5, 6 when starting notes.
#define HALF(voice) ((voice) > DEEP)
#define CHANNEL(voice) ((voice) > DEEP ? (voice) - 3 : (voice))
#define KEY(voice) ((voice) > DEEP ? (voice) + 1 : (voice))

static void setOperator(Voice voice, u16 which, u16 reg, u8 value) {
    YM2612_writeReg(HALF(voice), reg + which * 4 + CHANNEL(voice), value);
}

static void tuneInstruments(void) {
    // The FM chip belongs to the sound processor, which has nothing to do here. So we keep its bus.
    Z80_requestBus(TRUE);
    for (Voice voice = 0; voice < VOICES; voice++) {
        for (u16 row = 0; row < REGISTERS; row++)
            for (u16 which = 0; which < OPERATORS; which++) setOperator(voice, which, 0x30 + row * 0x10, instruments[instrumentOf[voice]][row][which]);
        YM2612_writeReg(HALF(voice), 0xB0 + CHANNEL(voice), PAIRED_OPERATORS);
        YM2612_writeReg(HALF(voice), 0xB4 + CHANNEL(voice), 0xC0); // both loudspeakers
    }
}

static void letGo(Voice voice) {
    YM2612_writeReg(0, 0x28, KEY(voice));
}

// Notes are numbered in semitones, as in MIDI: 69 is the A at 440 Hz. The volume counts downwards from the
// loudest, in steps of 0.75 dB.
static void playNote(Voice voice, u16 note, u16 quieter) {
    static const u16 pitches[12] = {644, 682, 723, 766, 811, 859, 910, 965, 1022, 1083, 1147, 1215};
    const u16 octave = divu(note, 12) - 1, pitch = pitches[modu(note, 12)];
    letGo(voice);
    for (u16 which = 2; which < OPERATORS; which++)
        setOperator(voice, which, 0x40, min(instruments[instrumentOf[voice]][1][which] + quieter, 127));
    YM2612_writeReg(HALF(voice), 0xA4 + CHANNEL(voice), octave << 3 | pitch >> 8);
    YM2612_writeReg(HALF(voice), 0xA0 + CHANNEL(voice), pitch & 0xFF);
    YM2612_writeReg(0, 0x28, 0xF0 | KEY(voice));
    probeNotes++;
}

static u16 harmony = FIRST_HARMONY;
static u16 sleepiness; // 0 until the middle of the lake, and ALL_ASLEEP near home

// How much is left to hear or see as the lake falls asleep.
static u16 windDown(u16 level, u16 least) {
    return min(level, FULL_HARMONY - ((FULL_HARMONY - least) * sleepiness >> 5));
}

// The oars are a music box, and each stroke is a bar of 6/8, the old rhythm of rowing songs: long, short,
// long, short. The whole tune is there from the start of the song, and the other voices join as it goes on.
#define FILL 0x80 // accompaniment, while the tune holds its note
#define SILENT 0
typedef struct {
    u8 deep;
    u8 chord[2];
    u8 notes[4]; // when you pull, on the way, when you reach forward, and on the way
} Bar;
#define BARS 8
#define TUNES 4
// They all come home to D minor, but by different roads.
static const Bar songs[TUNES][BARS] = {
    { // climbs early, and takes its time coming down
        {41, {53, 57}, {69, 70, 72, 69}},               // F
        {45, {53, 57}, {72, 65 | FILL, 72, 65 | FILL}}, // F, over its third
        {46, {53, 62}, {74, 76, 77, 74}},               // B flat, and the highest note
        {48, {52, 64}, {72, 67 | FILL, 72, 70}},        // C
        {41, {53, 60}, {69, 69, 72, 69}},               // F
        {46, {50, 58}, {67, 58 | FILL, 62, 58 | FILL}}, // G minor, over its third
        {45, {52, 61}, {64, 64, 57, 61}},               // A, which wants to go home
        {38, {53, 57}, {62, 57 | FILL, 62, SILENT}},    // D minor, which is home
    },
    { // sinks first, and sighs once from the top
        {38, {57, 65}, {69, 65 | FILL, 69, 67}},        // D minor
        {48, {55, 64}, {67, 64 | FILL, 67, 65}},        // C
        {46, {53, 62}, {65, 62 | FILL, 65, 67}},        // B flat
        {45, {53, 60}, {69, 65 | FILL, 72, 65 | FILL}}, // F, over its third
        {43, {58, 62}, {74, 67 | FILL, 72, 70}},        // G minor, and the highest note
        {41, {57, 62}, {69, 65 | FILL, 69, 67}},        // D minor, over its third
        {45, {52, 61}, {64, 65, 64, 61}},               // A
        {38, {53, 57}, {62, 57 | FILL, 62, SILENT}},    // D minor
    },
    { // begins at home and rocks its way up
        {38, {53, 57}, {62, 57 | FILL, 65, 64}},        // D minor
        {41, {57, 62}, {62, 57 | FILL, 65, 67}},        // D minor, over its third
        {43, {58, 62}, {67, 62 | FILL, 70, 69}},        // G minor
        {41, {53, 60}, {69, 65 | FILL, 72, 70}},        // F
        {46, {53, 62}, {70, 72, 74, 70}},               // B flat, and the highest note
        {45, {53, 60}, {69, 65 | FILL, 69, 67}},        // F, over its third
        {45, {52, 61}, {64, 61 | FILL, 67, 64}},        // A
        {38, {53, 57}, {62, 57 | FILL, 62, SILENT}},    // D minor
    },
    { // looks out over the lake before it turns home
        {41, {53, 60}, {72, 65 | FILL, 69, 67}},        // F
        {48, {52, 60}, {67, 64 | FILL, 64, 65}},        // C
        {38, {57, 62}, {65, 57 | FILL, 69, 70}},        // D minor
        {46, {53, 62}, {70, 65 | FILL, 74, 72}},        // B flat
        {45, {53, 60}, {72, 74, 77, 74}},               // F, over its third, and the highest note
        {43, {55, 62}, {70, 62 | FILL, 70, 69}},        // G minor
        {45, {52, 61}, {69, 64 | FILL, 64, 61}},        // A
        {38, {53, 57}, {62, 57 | FILL, 62, SILENT}},    // D minor
    },
};
// Until you have found the pace, each whole stroke climbs one step towards the song. The melody goes in thirds: a note
// when you pull, and the one above it when you reach forward.
static const Bar climb[FULL_HARMONY] = {
    {.deep = 38, .notes = {50, SILENT, 53, SILENT}}, // D minor, which is home
    {.deep = 36, .notes = {52, SILENT, 55, SILENT}}, // C
    {.deep = 41, .notes = {53, SILENT, 57, SILENT}}, // F
    {.deep = 43, .notes = {55, SILENT, 58, SILENT}}, // G minor
    {.deep = 41, .notes = {57, SILENT, 60, SILENT}}, // F
    {.deep = 46, .notes = {58, SILENT, 62, SILENT}}, // B flat
    {.deep = 48, .notes = {60, SILENT, 64, SILENT}}, // C
    {.deep = 45, .notes = {61, SILENT, 64, SILENT}}, // A, which wants to go home
    {.deep = 38, .notes = {62, SILENT, 65, SILENT}}, // D minor, an octave up
    {.deep = 48, .notes = {64, SILENT, 67, SILENT}}, // C
    {.deep = 41, .notes = {65, SILENT, 69, SILENT}}, // F
    {.deep = 43, .notes = {67, SILENT, 70, SILENT}}, // G minor, just below where most of the songs begin
};
static const Bar *song = songs[0];
#define HOME (&song[BARS - 1])
static const Bar *bar = &songs[0][BARS - 1];
#define ALMOST_HOME (&song[BARS - 2])
static bool isAtRest = TRUE; // the oars have been still, and the music has come home
static bool isSongPlaying; // it waits until you have found the pace, and until then you climb towards it
#define VOICES_IN_THE_CLIMB 1
#define FIRST_VOICES 4
static u16 voices = FIRST_VOICES;
static u16 lastNote;

typedef enum { PULL_BEGINS, ON_THE_WAY_BACK, REACH_BEGINS, ON_THE_WAY_FORWARD } Moment;
#define FILLS_FROM 5
#define CHORDS_FROM 7
#define OCTAVE_FROM 10
#define HIGHEST_WITH_OCTAVE 69

#define SOFTLY 8
#define DEEP_VOLUME 12
#define CHORD_VOLUME 24
#define FILL_VOLUME 16
#define OCTAVE_VOLUME 24

static void playTune(u16 note, u16 quieter) {
    static Voice voice;
    letGo(voice);
    voice = voice == TUNE ? TUNE_TOO : TUNE;
    playNote(voice, note, quieter);
    lastNote = note;
}

static void playChord(u16 quieter) {
    playNote(LOW, bar->chord[0], quieter);
    playNote(HIGH, bar->chord[1], quieter);
}

static bool leadsHome(void) {
    return bar == ALMOST_HOME || bar == HOME;
}

static void comeToRest(void) {
    isAtRest = TRUE;
    isSongPlaying = FALSE;
    bar = HOME;
    letGo(SPARKLE);
    playNote(DEEP, bar->deep, DEEP_VOLUME + 4);
    playChord(CHORD_VOLUME);
    playTune(lastNote < 67 ? 62 : 69, SOFTLY);
}

// The console has no clock and remembers nothing from one evening to the next. What differs is how many pictures
// it has shown before someone presses a button, sixty per second, so that decides tonight's tune.
static void pickATune(void) {
    song = songs[modu(vtimer, TUNES)];
    bar = HOME;
    isAtRest = TRUE;
}

// Near home, no sentence begins that there is no time to finish. The last ones are repeated instead.
static const Bar *whereToBegin(u16 strokesLeft) {
    if (strokesLeft >= BARS) return song;
    return &song[BARS - clamp(strokesLeft, 2, BARS / 2)];
}

static bool isClimbing(void) {
    return bar >= climb && bar < climb + FULL_HARMONY;
}

static void nextBar(bool wasWholeStroke, u16 strokesLeft) {
    const bool isPlaying = isSongPlaying;
    isAtRest = FALSE;
    isSongPlaying = harmony == FULL_HARMONY;
    if (!isSongPlaying) {
        bar = &climb[harmony];
    } else if (!isPlaying) {
        bar = whereToBegin(strokesLeft);
    } else if (wasWholeStroke) {
        bar = bar == HOME ? whereToBegin(strokesLeft) : bar + 1;
        voices = min(voices + 1, FULL_HARMONY);
    }
}

#define MOMENTS 4
static u16 nextMoment; // of this bar

static void playMoment(Moment moment, u16 heard) {
    nextMoment = moment + 1;
    static const u8 heardFrom[] = {0, 3, 1, 3}, volumes[] = {0, 8, 4, 8};
    const u16 note = bar->notes[moment] & ~FILL;
    const bool isFill = bar->notes[moment] & FILL;
    if (moment == PULL_BEGINS) {
        letGo(SPARKLE);
        playNote(DEEP, bar->deep, DEEP_VOLUME);
        if (heard >= CHORDS_FROM) playChord(CHORD_VOLUME);
    }
    // A slow stroke outlasts these. Left to ring, they would end as a faint buzz.
    if (moment == ON_THE_WAY_FORWARD)
        for (Voice voice = DEEP; voice <= HIGH; voice++) letGo(voice);
    if (note == SILENT || heard < (isFill ? FILLS_FROM : heardFrom[moment])) return;
    if (isFill) {
        playNote(SPARKLE, note, FILL_VOLUME);
        return;
    }
    playTune(note, volumes[moment]);
    const bool isOnTheBeat = moment == PULL_BEGINS || moment == REACH_BEGINS;
    if (isOnTheBeat && heard >= OCTAVE_FROM && note <= HIGHEST_WITH_OCTAVE) playNote(SPARKLE, note + 12, OCTAVE_VOLUME);
}

static void playMusicBox(Moment moment) {
    playMoment(moment, isSongPlaying ? windDown(voices, SLEEPY_VOICES) : VOICES_IN_THE_CLIMB);
}

// The other sound chip has three plain tones, and noise, which is what water sounds like. 15 is silent.
#define TONES 3
#define NOISE 3
#define SILENCE 15

// The oars knock softly against the boat when they can't go any further, lower at the back than at the front. So you
// can hear when it's time to turn. One plain tone is a beep. But three that don't fit together, with a puff of noise
// and gone at once, sound more like wood.
#define KNOCK_AT_THE_BACK 220 // Hz
#define KNOCK_AT_THE_FRONT 294
#define KNOCK_FRAMES 2
#define PUFF 4 // how much quieter the noise is
static const u8 knockFades[KNOCK_FRAMES + 1] = {6, 12, SILENCE};
static u16 knockAge = KNOCK_FRAMES;

static void knock(u16 pitch) {
    PSG_setFrequency(0, pitch);
    PSG_setFrequency(1, pitch * 25 >> 4);
    PSG_setFrequency(2, pitch * 19 >> 3);
    knockAge = 0;
}

static void playTheKnock(void) {
    for (u16 tone = 0; tone < TONES; tone++) PSG_setEnvelope(tone, min(knockFades[knockAge] + tone, SILENCE));
    knockAge = min(knockAge + 1, KNOCK_FRAMES);
}

static u16 splashAge;
static u16 splashVolume;

static void splash(u16 volume) {
    splashAge = 0;
    splashVolume = volume;
}

// The oar's rush through the water, over the lake lapping at the boat in two uneven rhythms.
static u16 homeFor; // how long ago you came home

static void makeWaterSounds(void) {
    static const u8 swells[2][8] = {{2, 1, 1, 0, 0, 1, 1, 2}, {1, 1, 0, 0, 1, 1, 1, 0}};
    static u16 clock;
    clock++;
    const u16 falling = divu(homeFor, SECONDS(3)); // the lake falls asleep, too
    const u16 lapping = 13 + falling + swells[0][(clock >> 5) & 7] + swells[1][modu(clock >> 4, 7)];
    splashAge = min(splashAge + 1, 255);
    const u16 rushing = splashAge < 6 ? splashVolume + 6 - splashAge : splashVolume + ((splashAge - 6) >> 3);
    PSG_setEnvelope(NOISE, min(min(lapping, rushing), min(knockFades[knockAge] + PUFF, SILENCE)));
}

// ---- The boat ----

// Positions are in 4096ths of a pixel, and speeds in the same per 300th of a second.
#define PIXEL_BITS 12
#define PIXELS(p) ((s32)(p) << PIXEL_BITS)

#define PUSH_BITS 4 // speeds that add up are 16 times finer, or the weakest would be rounded away
// How the boat gathers speed, and how the water slows it down. The blade gets a better grip the further you pull it, so
// a whole stroke carries the boat, and a short one only nudges it. With no grip at all to begin with, the shortest
// strokes would leave it standing still, which looks broken.
#define PULLING_FORCE 24
#define FIRST_GRIP 43
#define FULL_GRIP 256
#define WATER_BITS 10

#define START_X 42
#define START_X_BY_THE_JETTY 42 // how far out along the jetty the boat lies, at both ends
#define YOUR_LINE 158 // on the screen
#define MOORING (SHORE_AT_HOME - START_X_BY_THE_JETTY)
#define YOUR_PLACE 104 // on the screen

typedef struct {
    s32 x;
    u16 rest; // since the last stroke
    u16 oars; // from 0, reaching forward, to FULL_SWEEP
    bool isPulling;
} Boat;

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
u16 probeCamera;
u16 probeOars;
u16 probeSpeed;
u16 probeHarmony;
u16 probeGlow;
u16 probeAwake;
u16 probeTune;
u16 probeHome;
u16 probeBar;
u16 probeLateFrames;

static inline s16 pixel(s32 position) {
    return position >> PIXEL_BITS;
}

// ---- Strokes ----

static u16 newestSwirl;

static void addSwirl(void) {
    newestSwirl = newestSwirl + 1 < SWIRLS ? newestSwirl + 1 : 0;
    swirls[newestSwirl] = (Swirl){pixel(you.x) + 12, YOUR_LINE + 6, 0, TRUE};
}

static u16 sinceYouRowed;
static bool isAlone = TRUE; // nobody has rowed for so long that the lake goes dark

static u16 pullBegan = FULL_SWEEP / 2, pullEnded; // where the oars were

static u16 leanStep(void) {
    return divu(times(FULL_SWEEP, tick), leanTimes[harmony]);
}

static bool passes(u16 mark, u16 from, u16 to) {
    return (from < mark) != (to < mark);
}

// If the rest of them take you as far as the latest one did.
static u16 strokesLeft(void) {
    static s16 beganAt;
    const s16 gained = pixel(you.x) - beganAt;
    beganAt += gained;
    return divu(MOORING - beganAt, max(gained, 4));
}

// The music and the harmony only go on when you have followed the oars. If you turn too early, you hear the same bar
// again, but nothing is taken away.
#define ALMOST_AT_THE_BACK (FULL_SWEEP * 7 / 8)
#define ALMOST_AT_THE_FRONT (FULL_SWEEP / 8)

static void beginStroke(void) {
    static bool hasBegunBefore;
    const bool wasWhole = hasBegunBefore && pullEnded >= ALMOST_AT_THE_BACK && you.oars <= ALMOST_AT_THE_FRONT;
    hasBegunBefore = TRUE;
    pullBegan = you.oars;
    if (wasWhole) harmony = min(harmony + 1, FULL_HARMONY);
    isAlone = FALSE;
    addSwirl();
    nextBar(wasWhole, strokesLeft());
    playMusicBox(PULL_BEGINS);
    splash(9);
    rippleReach = 0;
}

static u16 gripOfTheBlade(void) {
    const u16 pulled = you.oars > pullBegan ? you.oars - pullBegan : 0;
    return FIRST_GRIP + divu(times(pulled, FULL_GRIP - FIRST_GRIP), FULL_SWEEP);
}

static void leanBack(void) {
    // Pressing again halfway through is the same stroke. The next one begins when you have leaned forward.
    if (!you.isPulling && you.oars + FULL_SWEEP / 16 <= pullEnded) beginStroke();
    you.isPulling = TRUE;
    yourSpeed += times((PULLING_FORCE - (sleepiness >> 2)) * tick, gripOfTheBlade()) >> 8;
    const u16 before = you.oars;
    you.oars = pullEnded = min(before + leanStep(), FULL_SWEEP);
    if (passes(FULL_SWEEP * 2 / 3, before, you.oars)) playMusicBox(ON_THE_WAY_BACK);
    if (passes(FULL_SWEEP, before, you.oars)) knock(KNOCK_AT_THE_BACK);
    you.rest = sinceYouRowed = 0;
}

static void reachForward(void) {
    sinceYouRowed = 0;
    const u16 before = you.oars, step = leanStep();
    you.oars = before > step ? before - step : 0;
    if (before == pullEnded && before > FULL_SWEEP / 2) playMusicBox(REACH_BEGINS);
    if (passes(FULL_SWEEP / 3, before, you.oars)) playMusicBox(ON_THE_WAY_FORWARD);
    if (passes(1, before, you.oars)) knock(KNOCK_AT_THE_FRONT);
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

// When the boat has come home, the bar you were in is played to its end. Then comes the bar that leads home,
// slower and slower, and the last chord.
#define ONLY_THE_TUNE 3 // no chords and no accompaniment
static u16 tuneWaits;
static u16 tuneHomeFor; // how long ago the last chord began

static void beginTheEndOfTheTune(void) {
    tuneWaits = SECONDS(0.7);
    if (!isAtRest) return;
    isAtRest = FALSE;
    bar = ALMOST_HOME;
    nextMoment = 0;
}

static void bringTheTuneHome(void) {
    static const u16 slower[MOMENTS] = {SECONDS(0.9), SECONDS(1), SECONDS(1.1), SECONDS(1.4)};
    if (tuneHomeFor) {
        tuneHomeFor = min(tuneHomeFor + tick, SECONDS(200));
        return;
    }
    tuneWaits -= min(tuneWaits, tick);
    if (tuneWaits) return;
    if (nextMoment == MOMENTS && leadsHome()) {
        comeToRest();
        tuneHomeFor = tick;
        return;
    }
    if (nextMoment == MOMENTS) {
        bar = ALMOST_HOME;
        nextMoment = 0;
    }
    tuneWaits = leadsHome() ? slower[nextMoment] : SECONDS(0.7);
    playMoment(nextMoment, ONLY_THE_TUNE);
}

// The song waits for you. But if the oars stay still, it doesn't leave you hanging on a chord that wants to move.
#define WAITS_FOR SECONDS(3)
#define RINGS_FOR SECONDS(6) // before the notes get so weak that the chip draws them as a faint buzz

static u16 stillFor;

static void listenForAPause(void) {
    static u16 oarsBefore;
    if (homeFor && !tuneHomeFor) return;
    const u16 before = stillFor;
    stillFor = you.oars == oarsBefore ? min(stillFor + tick, WAITS_FOR + RINGS_FOR) : 0;
    oarsBefore = you.oars;
    if (stillFor >= WAITS_FOR && !isAtRest) comeToRest();
    if (stillFor == WAITS_FOR + RINGS_FOR && before < stillFor)
        for (Voice voice = TUNE; voice < SPARKLE; voice++) letGo(voice);
}

// The boat bumps softly into the jetty.
static void moor(void) {
    splash(11);
    beginTheEndOfTheTune();
}

// You row until the boat touches the jetty. If you let go within the last stroke, it drifts in by itself. It
// must not slow down on the way: a boat that gets slower the closer it comes feels as if it never arrives.
#define DRIFTS_IN_FROM 48 // pixels
#define DRIFTING_IN (9 * 218) // 9 pixels per second
#define SPEED_CHANGE 60

static bool isNearerHomeThan(u16 pixels) {
    return you.x >= PIXELS(MOORING - pixels);
}

static void slowDownInTheWater(void) {
    yourSpeed -= min((u16)(times(yourSpeed, tick) >> WATER_BITS) + tick, yourSpeed);
}

static void lieByTheJetty(void) {
    if (!homeFor) moor();
    homeFor = min(homeFor + tick, SECONDS(200));
    bringTheTuneHome();
    yourSpeed = 0;
    you.x = PIXELS(MOORING);
}

static void glide(void) {
    if (isNearerHomeThan(DRIFTS_IN_FROM) && yourSpeed < DRIFTING_IN) yourSpeed = min(yourSpeed + SPEED_CHANGE, DRIFTING_IN);
    else slowDownInTheWater();
    you.x += times(yourSpeed >> PUSH_BITS, tick);
    if (isNearerHomeThan(0)) lieByTheJetty();
}

static bool hasRowed;

// The stroke that shows you how: forward, back and forward again.
#define HELP SECONDS(3.2)
#define HELP_PULLS_FROM SECONDS(0.7)
#define HELP_PULLS_TO SECONDS(1.95)
static u16 helping = HELP;
#define SHOWS_HOW SECONDS(5)

static void helpWhoeverOnlyWaits(void) {
    static u16 waited;
    if (hasRowed || waited >= SHOWS_HOW) return;
    waited += tick;
    if (waited >= SHOWS_HOW) helping = 0;
}

#define LAYS_DOWN 32 // how far the oars move in a frame

static void layDownTheOars(void) {
    you.isPulling = FALSE;
    you.oars += clamp(FULL_SWEEP / 2 - (s16)you.oars, -LAYS_DOWN, LAYS_DOWN);
}

static void listenToThePad(void) {
    static u16 previous;
    if (homeFor) {
        layDownTheOars();
        return;
    }
    const u16 pad = JOY_readJoypad(JOY_1) & (BUTTON_LEFT | BUTTON_RIGHT);
    const u16 pressed = pad & ~previous;
    previous = pad;
    if (pressed) {
        if (!hasRowed) pickATune();
        hasRowed = TRUE;
        helping = HELP;
    }
    const bool isHelping = helping < HELP, helpPulls = helping >= HELP_PULLS_FROM && helping < HELP_PULLS_TO;
    helping = min(helping + tick, HELP);
    rowYourBoat(pad & BUTTON_LEFT || (isHelping && !helpPulls), pad & BUTTON_RIGHT || (isHelping && helpPulls));
}

// ---- What sleeps by the lake ----

// When you come near at an even pace, or rest your oars there, it wakes up. If you hurry, it sleeps on. It never
// makes a sound: all the music comes from your oars.
typedef enum { LILIES, HOUSE, FIREFLIES, SWANS, PLACES } Place;
static const s16 places[] = {LILY_POND, HOUSE_BY_THE_WATER, DEER_BY_THE_WATER, SWANS_ON_THE_LAKE};
#define ONE_BY_ONE SECONDS(0.5)
#define IN_A_GROUP 7
#define NEARBY 45
#define ARRIVED SECONDS(1.3)
#define IS_CALM 2 // harmony
#define WAKING SECONDS(5)

static u16 waking; // time left
static u16 wakingPlace;
static bool isAwake[PLACES];

static void beginToWake(u16 which) {
    waking = WAKING;
    wakingPlace = which;
    isAwake[which] = TRUE;
    awake++;
}

static bool isNear(s16 place) {
    return abs(place - pixel(you.x)) < NEARBY;
}

static bool areYouCalm(void) {
    return harmony >= IS_CALM || you.rest > ARRIVED;
}

static void wakeWhatIsNear(void) {
    waking -= min(waking, tick);
    if (waking) return;
    for (u16 which = 0; which < PLACES; which++)
        if (!isAwake[which] && isNear(places[which]) && areYouCalm()) beginToWake(which);
}

// ---- Good night ----

// The dark falls while you row the last strokes: first the stars go out, then the lake and the forest dim. Only
// the cabin stays lit. The rest goes out as the tune comes home, and the window last of all.
#define LAST_STRETCH 160 // pixels
#define HALF_DARK 16
#define WINDOW_GOES_OUT SECONDS(3) // after the last chord
#define WORDS_COME SECONDS(5.5)
#define WORDS_GO SECONDS(17)

#define GOES_OUT_EVERY SECONDS(0.15)

// How far you have come on the last stretch, 0-32.
static u16 darkness(void) {
    return clamp((pixel(you.x) - (MOORING - LAST_STRETCH)) / (LAST_STRETCH / 32), 0, 32);
}

static bool isItTimeTo(u16 moment) {
    return tuneHomeFor > moment;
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
    const s16 boatBand = (YOUR_LINE - WATERLINE) / 8;
    for (s16 band = 0; band < BANDS; band++) {
        const bool reached = abs(band - boatBand) <= rippleReach;
        if (bandLevels[band] > restless) bandLevels[band]--;
        else if (reached && bandLevels[band] < restless) bandLevels[band]++;
    }
}

static void loseThePace(void) {
    sinceYouRowed += tick;
    if (sinceYouRowed <= LOOKS_AROUND_FOR) return;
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
    static u16 glowWaited, starsWaited, windowWaited;
    loseThePace();
    const u16 light = windDown(harmony, SLEEPY_LIGHT);
    approachSlowly(&windowLight, isAwake[HOUSE] ? 32 : 0, &windowWaited, SECONDS(0.12));
    const u16 dark = darkness();
    const u16 wanted = isAlone ? 0 : min(FIRST_GLOW + light * GLOW_PER_HARMONY, FULL_GLOW - dark);
    approachSlowly(&glow, wanted, &glowWaited, glow < wanted ? BRIGHTENS_EVERY : dark ? GOES_OUT_EVERY : DIMS_EVERY);
    const u16 wantedStars = light < 2 || dark >= ALL_STARS / 2 ? 0 : min((light - 1) * 4, ALL_STARS - dark * 2);
    approachSlowly(&starlight, wantedStars, &starsWaited, dark ? GOES_OUT_EVERY : STARS_COME_OUT_EVERY);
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

// The sky in the water sways like a curtain in a draught: each row follows the one above it.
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
static bool isAWindow(u16 number) {
    return number == WINDOW_COLOUR || number == 16 + WINDOW_COLOUR;
}


// The stars have three colours, and they come out one colour at a time, those by the horizon first.
#define STAR_COLOURS 3
static const u8 starColours[STAR_COLOURS] = {16 + STAR_COLOUR_0, 16 + STAR_COLOUR_1, 16 + STAR_COLOUR_2};

static u16 starsIn(u16 number) {
    u16 which = 0;
    while (which < STAR_COLOURS && starColours[which] != number) which++;
    return which;
}

static u16 shineOf(u16 which) {
    const s16 shine = starlight * 2 - which * (ALL_STARS / 2);
    return clamp(shine, 0, 32);
}

// Halfway between two greys, red and green round off at different levels, and a reflection would turn violet.
// So reflections are either dark or glowing, and only pass what is in between.
static u16 glowOf(u16 number) {
    if (number < REFLECTIONS * 16) return glow;
    return glow > FULL_GLOW / 2 ? FULL_GLOW : 0;
}

#define WORDS (THINGS * 16 + 15) // the console's own letters are drawn in the last colour of a palette

// How far each part of the night has gone out, 0-32. Fading in proportion keeps a colour's hue to the end.
static u16 blackness, cabinBlackness, windowBlackness;
static u16 wordsLight; // 0-32

static void putOutTheLights(void) {
    static u16 waited, cabinWaited, windowWaited, wordsWaited;
    approachSlowly(&blackness, homeFor ? 32 : darkness() * HALF_DARK >> 5, &waited, SECONDS(0.22));
    approachSlowly(&cabinBlackness, homeFor ? 32 : 0, &cabinWaited, SECONDS(0.12));
    approachSlowly(&windowBlackness, isItTimeTo(WINDOW_GOES_OUT) ? 32 : 0, &windowWaited, SECONDS(0.05));
    approachSlowly(&wordsLight, isItTimeTo(WORDS_COME) && !isItTimeTo(WORDS_GO) ? 32 : 0, &wordsWaited, SECONDS(0.05));
}

static u16 blacknessOf(u16 number) {
    if (number == LIT_WINDOW_COLOUR) return windowBlackness;
    return number == CABIN_WALL_COLOUR || number == CABIN_TRIM_COLOUR ? cabinBlackness : blackness;
}

// A yellow that is almost out would round off to red, because its red is the last to become zero.
static bool isYellow(u16 number) {
    const u16 inTheBoat = number & 15;
    return number == LIT_WINDOW_COLOUR || number == 16 + WINDOW_COLOUR || (number >= THINGS * 16 && (inTheBoat == FLAME_COLOUR || inTheBoat == GLOW_COLOUR));
}

static u16 mixPart(u16 at, u16 shine) {
    const u16 dusk = mix(LAKE_DUSK_DARK[at], LAKE_DUSK_GLOWING[at], shine, 5);
    const u16 night = mix(LAKE_NIGHT_DARK[at], LAKE_NIGHT_GLOWING[at], shine, 5);
    return mix(dusk, night, nightfall, 5);
}

static u16 mixWords(void) {
    const u16 grey = (wordsLight + 4) >> 3;
    return RGB3_3_3_TO_VDPCOLOR(grey, grey, grey ? grey + 1 : 0);
}

static u16 mixColour(u16 number) {
    if (number == WORDS && isItTimeTo(WORDS_COME)) return mixWords();
    const u16 black = blacknessOf(number);
    const u16 shine = glowOf(number);
    const u16 stars = starsIn(number);
    u16 parts[3];
    for (u16 i = 0; i < 3; i++) {
        u16 part = mixPart(number * 3 + i, shine);
        if (isAWindow(number)) part = mix(mixPart((number + DARK_COLOUR - WINDOW_COLOUR) * 3 + i, shine), part, windowLight, 5);
        if (stars < STAR_COLOURS) part = mix(part, STARLIGHT[stars * 3 + i], shineOf(stars), 5);
        parts[i] = (mix(part, 0, black, 5) + 16) >> 5;
    }
    if (parts[0] && isYellow(number)) parts[1] = max(parts[1], 1);
    return RGB3_3_3_TO_VDPCOLOR(parts[0], parts[1], parts[2]);
}

// A colour is three numbers from 0 to 7 in one word: 0000 BBB0 GGG0 RRR0.
// The strongest primary comes first and goes last. Otherwise, a grey-blue would turn violet on the way.
static u16 oneShadeCloser(u16 colour, u16 wanted) {
    static const u16 cool[] = {0x002, 0x020, 0x200}, warm[] = {0x200, 0x020, 0x002};
    const u16 brightest = max(colour, wanted);
    const u16 *weakestFirst = (brightest & 0x00E) > brightest >> 8 ? warm : cool;
    for (u16 i = 0; i < 3; i++) {
        const u16 one = weakestFirst[i];
        if ((colour & (one * 7)) > (wanted & (one * 7))) return colour - one;
    }
    for (u16 i = 3; i; i--) {
        const u16 one = weakestFirst[i - 1];
        if ((colour & (one * 7)) < (wanted & (one * 7))) return colour + one;
    }
    return colour;
}

// Until they come out, the stars must have exactly the colours of the sky around them.
static void hideTheOtherStars(void) {
    for (u16 i = 0; i < STAR_COLOURS; i++)
        if (!shineOf(i)) colours[starColours[i]] = colours[16 + THIRD_SKY_COLOUR + i];
}

// One shade is a big step when it colours a fifth of the picture, and several at once look like a flash.
// So only one shade of one colour changes at a time.
#define FRAMES_PER_SHADE 7
#define FRAMES_PER_SHADE_AT_DUSK 3 // near home, where there are few bright colours left
#define FRAMES_PER_SHADE_AT_HOME 1

static u16 framesPerShade(void) {
    return homeFor ? FRAMES_PER_SHADE_AT_HOME : darkness() ? FRAMES_PER_SHADE_AT_DUSK : FRAMES_PER_SHADE;
}

static void mixAllColours(void) {
    for (u16 i = 0; i < COLOURS; i++) colours[i] = mixColour(i);
}

// What shines is small, so nobody sees a whole shade as a flash. But one primary at a time, a yellow light would
// turn red on the way, and the moon pink.
static bool shines(u16 number) {
    return number == MOON_COLOUR || isYellow(number) || (number == WORDS && isItTimeTo(WORDS_COME));
}

static void mixSomeColours(u16 count) {
    static u16 next, sinceAShade;
    sinceAShade++;
    while (count--) {
        const u16 wanted = mixColour(next);
        if (colours[next] != wanted) {
            if (sinceAShade < framesPerShade()) break;
            sinceAShade = 0;
            colours[next] = shines(next) ? wanted : oneShadeCloser(colours[next], wanted);
        }
        next = (next + 1) % COLOURS;
    }
    hideTheOtherStars();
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

// The cabin at home is made of sprites, but its reflection is part of the near water. There it follows every
// ripple by itself, and doesn't use up any of the 320 pixels of sprites that fit on a line.
#define CABIN_X (SHORE_AT_HOME + 16)
#define CABIN_Y (NEAR_ROW * 8 - 48)
#define CABIN_ROW (NEAR_ROW + LAND_HEIGHT / 8) // where the reflection begins, with the cabin's lowest tiles
#define CABIN_TILES_HIGH 6
#define CABIN_TILES_WIDE 8

static void drawMirroredCabin(s16 column) {
    const s16 inCabin = column - CABIN_X / 8;
    if (inCabin < 0 || inCabin >= CABIN_TILES_WIDE) return;
    const bool isRight = inCabin >= 4;
    const u16 down = inCabin & 3; // a sprite's tiles are numbered downwards, one column after the other
    const u16 low = (isRight ? CABIN_LOW_RIGHT_TILE : CABIN_LOW_TILE) + down * 2, high = (isRight ? CABIN_RIGHT_TILE : CABIN_TILE) + down * 4;
    for (u16 up = 0; up < CABIN_TILES_HIGH; up++) {
        const u16 tile = up < 2 ? low + 1 - up : high + 5 - up;
        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(MIST, FALSE, TRUE, FALSE, TILE_USER_INDEX) + tile, column & (PLANE_COLUMNS - 1), CABIN_ROW + up);
    }
}

static void drawNearColumn(s16 column) {
    const u16 *tile = &NEAR_WATER[onMap(column, NEAR_WATER_COLUMNS)];
    for (u16 row = NEAR_ROW; row < ROWS; row++, tile += NEAR_WATER_COLUMNS)
        VDP_setTileMapXY(BG_A, *tile + TILE_ATTR_FULL(WATER, FALSE, FALSE, FALSE, TILE_USER_INDEX), column & (PLANE_COLUMNS - 1), row);
    drawMirroredCabin(column);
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
        if (swirl == &swirls[newestSwirl]) drawRipple(x, swirl->y, swirl->age);
        swirl->age += tick;
        if (swirl->age >= SWIRL_LIFE) swirl->visible = FALSE;
    }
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
        addSprite(LILY_POND + pond[i][0] - 8 - camera, pond[i][1] - 5, SPRITE_SIZE(2, 1), TILE_ATTR(THINGS, FALSE, FALSE, FALSE) + pictures[opened]);
    }
}

// The last lilies on the way home are open, and close for the night when you come by.
static void drawTheLastLilies(void) {
    for (u16 i = 0; i < LAST_LILIES; i++) {
        const s16 x = lastLilies[i][0], ahead = x - pixel(you.x);
        const u16 tile = ahead > 50 ? LILY_2_TILE : ahead > 20 ? LILY_1_TILE : LILY_0_TILE;
        addSprite(x - 8 - camera, lastLilies[i][1] - 5, SPRITE_SIZE(2, 1), TILE_ATTR(THINGS, FALSE, FALSE, FALSE) + tile);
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
        const s16 x = DEER_BY_THE_WATER + homes[i][0] - camera + around[(time >> 1) & 15], y = homes[i][1] + (around[time & 15] >> 1);
        addSprite(x, y, SPRITE_SIZE(1, 1), TILE_ATTR(THINGS, FALSE, FALSE, FALSE) + (time & 4 ? FIREFLY_1_TILE : FIREFLY_0_TILE));
    }
}

typedef struct {
    s16 x, y; // from the place where they sleep
    u16 size;
    u16 asleep, awake; // tiles
    bool sleepsFacingLeft;
    u16 sleepsOnFor;
    u16 framesPerPixel;
    u16 paddles; // a mask. It rests its feet in between when some bits of the time are zero.
} Swan;

#define FAMILY 3
#define YOUNG 0
#define SWIMS_ALONG 100 // pixels
#define KEEPS_CLOSE 10 // how far ahead of the young one its parents swim before they wait

static u16 swum[FAMILY];

static u16 asFarAsItGoes(u16 which) {
    return which == YOUNG ? SWIMS_ALONG : min(swum[YOUNG] + KEEPS_CLOSE, SWIMS_ALONG);
}

// The young one sleeps between its parents. They swim at their own pace, but wait for it, and when it's tired
// they all go back to sleep.
static void drawSwans(void) {
    static const Swan family[FAMILY] = {
        {4, 129, 2, CYGNET_ASLEEP_TILE, CYGNET_AWAKE_TILE, FALSE, SECONDS(3), 6, 0x60}, // nearest, so it's drawn in front
        {-34, 118, 3, SWAN_ASLEEP_TILE, SWAN_AWAKE_TILE, FALSE, SECONDS(1.6), 6, 0xC0},
        {34, 113, 3, SWAN_ASLEEP_TILE, SWAN_AWAKE_TILE, TRUE, 0, 5, 0},
    };
    static u16 since;
    if (isAwake[SWANS]) since = min(since + tick, SECONDS(4));
    const bool areTired = swum[YOUNG] == SWIMS_ALONG;
    for (u16 i = 0; i < FAMILY; i++) {
        const Swan *swan = &family[i];
        const bool isUp = isAwake[SWANS] && since >= swan->sleepsOnFor && !areTired;
        const bool isResting = swan->paddles && !(probeFrame & swan->paddles);
        if (isUp && !isResting && swum[i] < asFarAsItGoes(i) && modu(probeFrame, swan->framesPerPixel) == 0) swum[i]++;
        const u16 tile = isUp ? swan->awake : swan->asleep, size = SPRITE_SIZE(swan->size, swan->size);
        const bool facesLeft = !isUp && swan->sleepsFacingLeft;
        const s16 x = SWANS_ON_THE_LAKE + swan->x + swum[i] - camera;
        addSprite(x, swan->y - swan->size * 8, size, TILE_ATTR(THINGS, FALSE, FALSE, facesLeft) + tile);
        addSprite(x + waveAt(swan->y + 8), swan->y, size, TILE_ATTR(REFLECTIONS, FALSE, TRUE, facesLeft) + tile);
    }
}

// Jetties at both ends of the lake, from the land to where the boat lies. They lie just lower than the cabin,
// because a line doesn't have room for the sprites of both, the boat and its rings.
static void drawJetties(void) {
    static const s16 halves[] = {0, 32, SHORE_AT_HOME - 32, SHORE_AT_HOME - 64};
    for (u16 i = 0; i < 4; i++)
        addSprite(halves[i] - camera, NEAR_ROW * 8, SPRITE_SIZE(4, 3), TILE_ATTR(THINGS, FALSE, FALSE, i > 1) + JETTY_TILE);
}

static void drawCabin(void) {
    const s16 x = CABIN_X - camera, y = CABIN_Y;
    const u16 attributes = TILE_ATTR(MIST, FALSE, FALSE, FALSE);
    addSprite(x, y, SPRITE_SIZE(4, 4), attributes + CABIN_TILE);
    addSprite(x + 32, y, SPRITE_SIZE(4, 4), attributes + CABIN_RIGHT_TILE);
    addSprite(x, y + 32, SPRITE_SIZE(4, 2), attributes + CABIN_LOW_TILE);
    addSprite(x + 32, y + 32, SPRITE_SIZE(4, 2), attributes + CABIN_LOW_RIGHT_TILE);
}

// The first sprites are in front.
static void drawSprites(void) {
    spriteCount = 0;
    const s16 x = pixel(you.x) - camera, y = YOUR_LINE;
    drawBoat(x, y);
    drawJetties();
    drawCabin();
    drawLilies();
    drawTheLastLilies();
    drawFireflies();
    drawSwans();
    drawSwirls();
    drawReflection(x, y);
    vdpSpriteCache[spriteCount - 1].link = 0;
    VDP_updateSprites(spriteCount, DMA_QUEUE);
}

// ---- The only words ----

static void clearThePicture(void) {
    static const s16 straight[LINES][2];
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    VDP_resetSprites();
    VDP_updateSprites(1, DMA_QUEUE);
    DMA_queueDma(DMA_VRAM, (void *)straight, VDP_HSCROLL_TABLE, LINES * 2, 2);
}

// The screen is black by now, so nobody sees that the lake is taken away.
static void sayGoodNight(void) {
    static bool isSaid;
    if (isSaid) return;
    isSaid = TRUE;
    clearThePicture();
    VDP_setTextPalette(THINGS);
    VDP_drawText("Now turn off the TV", 10, 13);
    VDP_drawText("and go to bed.", 13, 15);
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
    you = (Boat){PIXELS(START_X), GLIDE, FULL_SWEEP / 2, FALSE};
    pullEnded = FULL_SWEEP;
    drawLake();
    followYou();
    mixAllColours();
    mixSomeColours(1);
    VDP_setEnable(TRUE);
}

#define NIGHT_HAS_FALLEN 1900 // pixels from the jetty

static void letTheNightFall(void) {
    nightfall = clamp((pixel(you.x) - START_X) / ((NIGHT_HAS_FALLEN - START_X) / NIGHTFALL), 0, NIGHTFALL);
}

static void letTheLakeFallAsleep(void) {
    sleepiness = clamp((pixel(you.x) - GETS_SLEEPY_AT) / ((IS_SLEEPY_AT - GETS_SLEEPY_AT) / ALL_ASLEEP), 0, ALL_ASLEEP);
}

int main(bool hard) {
    setUp();
    SYS_doVBlankProcess();
    u32 lastFrame = vtimer;
    while (TRUE) {
        helpWhoeverOnlyWaits();
        listenToThePad();
        glide();
        listenForAPause();
        wakeWhatIsNear();
        letTheNightFall();
        letTheLakeFallAsleep();
        followYou();
        lightTheLake();
        putOutTheLights();
        makeWaterSounds();
        playTheKnock();
        makeWaves();
        mixSomeColours(5);
        if (isItTimeTo(WORDS_COME)) {
            sayGoodNight();
        } else {
            scrollEverything();
            drawSprites();
        }
        SYS_doVBlankProcess();

        probeFrame++;
        probeX = pixel(you.x);
        probeCamera = camera;
        probeOars = you.oars >> SWEEP_BITS;
        probeSpeed = yourSpeed;
        probeHarmony = harmony;
        probeGlow = glow;
        probeAwake = awake;
        probeTune = divu(song - songs[0], BARS);
        probeHome = homeFor > 0;
        probeBar = isClimbing() ? BARS + (bar - climb) : bar - song;
        probeLateFrames += vtimer - lastFrame - 1;
        lastFrame = vtimer;
    }
}
