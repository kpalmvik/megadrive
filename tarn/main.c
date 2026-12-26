#include <genesis.h>

#include "art.h"

// ---- Time ----

// Everything here is timed in 300ths of a second. An American console draws 60 pictures per second and
// a European one 50, so a picture is 5 or 6 of these, and both row equally fast.
#define SECONDS(s) ((u16)((s) * 300))
// The other rower's strokes, and how long a boat then glides.
#define GLIDE SECONDS(7)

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

// At sea: how long the water stays blind after a stroke, and how long it then takes to clear. Together they
// are one calm rest, so that whoever keeps rowing gets only a glimpse.
#define BLIND_SECONDS 1.8
#define CLEARING SECONDS(1.2)
#define MOST_BLIND SECONDS(3.5)

// On the lake: how brightly the water glows. The console only has eight shades of each primary colour, so a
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

#define FULL_CLARITY 8

// The processor's own multiplication, of two 16-bit numbers. The compiler doesn't always see that it can
// use it, and its replacement for longer numbers once took 16% of every frame.
static inline u32 times(u16 a, u16 b) {
    u32 product = a;
    asm("mulu.w %1, %0" : "+d"(product) : "d"(b));
    return product;
}

// ---- The night so far ----

typedef enum { LAKE, SEA } Place;
#define FIRST_PLACE LAKE

// The last scene. Nothing in it can fail, only take longer.
typedef enum { APPROACH, DUET, DEPARTURE, LETTING_GO, DARK } Chapter;
#define FIRST_CHAPTER APPROACH

// How long the morning takes. It only moves when you have stopped, which is to let a whole glide run
// out and still not take the next stroke.
#define STOPPED SECONDS(12)
#define SUN_APPEARS SECONDS(12)
#define TILT_BEGINS SECONDS(7)
#define TILT_ENDS SECONDS(24)
#define FULL_DAY SECONDS(26)
#define LAST_LIGHT SECONDS(38)
#define TILT 112

static Place place;
static Chapter chapter;
static u16 dawn;
static u16 tilt; // how far the view has turned up from the water
static u16 darkness;
#define JOURNEY 32
static u16 awake; // how many places on the lake you have woken
static u16 aurora; // how much of the northern lights has unfolded
#define WHOLE_AURORA 32
static u16 journey; // how far the place has come, from its first colours to its last
#define PITCH_DARK 8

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

// Two notes in three are still ringing when the next one comes, so each rower has three channels.
#define CHANNELS_EACH 3
typedef enum { YOU, OTHER } Player;

#define YOUR_VOLUME 0 // these count downwards from the loudest, in steps of 0.75 dB
#define THEIR_VOLUME 8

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
    const u8 key = player == OTHER ? channel | 4 : channel;

    YM2612_writeReg(0, 0x28, key); // let go of the channel's last note
    for (u16 which = 2; which < OPERATORS; which++)
        setOperator(player, channel, which, 0x40, min(instrument[1][which] + quieter, 127));
    YM2612_writeReg(player, 0xA4 + channel, octave << 3 | pitch >> 8);
    YM2612_writeReg(player, 0xA0 + channel, pitch & 0xFF);
    YM2612_writeReg(0, 0x28, 0xF0 | key);
    probeNotes++;
}

// All the notes come from one scale, D F G A C, so nothing you play can be wrong.
static const u8 yourScale[] = {50, 53, 55, 57, 60, 62, 65};
#define YOUR_NOTES 7

// Your strokes wander around it.
static u16 yourNextNote(void) {
    static const s8 wander[] = {2, -1, 1, 2, -1, -2, 1, -2};
    static s16 place = 1;
    static u16 step;
    place += wander[step++ % 8];
    place = clamp(place, 0, YOUR_NOTES - 1);
    return yourScale[place];
}

static u16 harmony = FIRST_HARMONY;

// On the lake the oars are a music box. There are four notes along their way, two when you pull and two when
// you reach forward, and harmony decides how many of them you hear. So the song always keeps your pace.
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
    playNote(moment < REACH_BEGINS ? YOU : OTHER, note, moment == PULL_BEGINS ? YOUR_VOLUME : THEIR_VOLUME + 2);
    if (moment == PULL_BEGINS && harmony >= DEEP_NOTE_FROM) playNote(YOU, stroke & 1 ? 41 : 38, 6);
    if (moment == REACH_BEGINS && harmony >= OCTAVE_FROM) playNote(OTHER, note + 12, THEIR_VOLUME + 12);
}

// The tune takes two. The other rower only has every second note.
typedef struct {
    u8 theirs;
    u8 yours;
} Phrase;
static const Phrase tune[] = {{74, 72}, {69, 72}, {74, 77}, {72, 69}, {67, 69}, {67, 65}};
#define PHRASES 6

static u16 phrase;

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
    if (chapter == DARK) {
        PSG_setEnvelope(NOISE, SILENCE);
        return;
    }
    splashAge = min(splashAge + 1, 255);
    const u16 rushing = splashAge < 6 ? splashVolume + 6 - splashAge : splashVolume + ((splashAge - 6) >> 3);
    PSG_setEnvelope(NOISE, min(min(lapping, rushing), SILENCE));
}

// ---- The boat ----

// Positions are in 4096ths of a pixel, and speeds in the same per 300th of a second.
#define PIXEL_BITS 12
#define PIXELS(p) ((s32)(p) << PIXEL_BITS)

// One full stroke from standing still.
// A push is 16 times finer than a speed, or the weakest strokes would be rounded away.
#define PUSH_BITS 4
#define FULL_STROKE 64 // pixels
#define FULL_PUSH (((FULL_STROKE << PIXEL_BITS) * 3 / GLIDE) << PUSH_BITS)
// How your boat gathers speed, and how the water slows it down.
#define PULLING_FORCE 14
#define WATER_BITS 10
#define DRIFT 205 // 15 pixels per second, towards the shore you lean to

#define FAR_SHORE 138
#define NEAR_SHORE 198
#define HORIZON (WATERLINE + 8)
#define OUT_OF_SIGHT (WATERLINE + 3)
#define START_X 84
#define START_Y 158
#define YOUR_PLACE 72 // on the screen
#define YOUR_PLACE_ON_THE_LAKE 104
#define SHARED_PLACE 130

#define SEA_LEAD 215

typedef struct {
    s32 x;
    s32 y;
    s16 pushX;
    s16 pushY;
    u16 rest; // since the last stroke
    u16 oars; // from 0, reaching forward, to FULL_SWEEP
    bool isPulling;
} Boat;

typedef struct {
    s16 x;
    s16 y;
    u16 age;
    bool visible;
} Ring;

#define SWEEP_BITS 4
#define FULL_SWEEP (256 << SWEEP_BITS)

#define SWIRLS 2 // on the lake, where a line only has room for 320 pixels of sprites and the rings are wide
#define RINGS 3 // at sea. One more, and splashing beside the mist would fill a line with sprites
#define RING_LIFE SECONDS(1.6)
#define SWIRL_LIFE SECONDS(5)
#define RIPPLE_LIFE SECONDS(2.4)

static u16 tick;
static Boat you;
static Boat other;
static s16 yourDrift;
static u16 yourSpeed;
static u16 sinceYourStroke;
static u16 unrest; // time until the water is still
static u16 clarity; // of the water at sea
static u16 glow;    // of the lake
static u16 rippleReach;
static u8 bandLevels[BANDS];
static const s8 *bandWaves[BANDS];
static Ring rings[RINGS];
static s16 camera;

// Copies for the tests.
u16 probeFrame;
u16 probeX;
u16 probeY;
u16 probeClarity;
u16 probeCamera;
u16 probeOars;
u16 probeSpeed;
u16 probeHarmony;
u16 probeAurora;
u16 probeGlow;
u16 probeAwake;
u16 probeOtherX;
u16 probeLightX;
u16 probeOtherStrokes;
u16 probePlace;
u16 probeChapter;
u16 probePhrase;
u16 probeDawn;
u16 probeTilt;
u16 probeLateFrames;

static inline s16 pixel(s32 position) {
    return position >> PIXEL_BITS;
}

// The glide slows down evenly to nothing. The square makes it fast at first and long at the end.
// Right after a stroke this must be the whole push. A few percent less, and every stroke is a brake.
static s16 pushLeft(s16 push, u16 rest) {
    const u16 left = divu((u32)(GLIDE - rest) << 8, GLIDE); // 256 to 0
    return ((s32)push * (s16)(times(left, left) >> 8)) >> 8;
}

static inline s16 speedAfter(s16 push, u16 rest) {
    return pushLeft(push, rest) >> PUSH_BITS;
}

static void moveBoat(Boat *boat, s16 farthest) {
    const s32 stepY = (s32)speedAfter(boat->pushY, boat->rest) * (s16)tick;
    boat->x += (s32)speedAfter(boat->pushX, boat->rest) * (s16)tick;
    boat->y = clamp(boat->y + stepY, PIXELS(farthest), PIXELS(NEAR_SHORE));
    boat->rest = min(boat->rest + tick, GLIDE);
}

// The push that takes a boat this far before the glide runs out.
static s16 pushFor(s16 distance) {
    return (s32)distance * FULL_PUSH / FULL_STROKE;
}

// ---- Strokes ----

static bool fillsTheGap(void);
static void fillTheGap(void);

static void addRing(s16 x, s16 y) {
    static u16 next;
    rings[next] = (Ring){x, y, 0, TRUE};
    next = next + 1 < (place == LAKE ? SWIRLS : RINGS) ? next + 1 : 0;
}

static void addStrokeRing(const Boat *boat) {
    addRing(pixel(boat->x) + 12, pixel(boat->y) + 6);
}

static u16 sinceYouRowed;
static bool isAlone; // nobody has rowed for so long that the lake goes dark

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

static void breakTheWater(void) {
    const u16 blindLeft = unrest > CLEARING ? unrest - CLEARING : 0;
    if (place == LAKE) return;
    unrest = CLEARING + min(SECONDS(BLIND_SECONDS) + blindLeft / 2, MOST_BLIND);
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
    addStrokeRing(&you);
    if (fillsTheGap()) fillTheGap();
    else if (place == LAKE) playMusicBox(PULL_BEGINS);
    else playNote(YOU, yourNextNote(), YOUR_VOLUME + (you.oars >> 8));
    splash(9);
    rippleReach = 0;
    breakTheWater();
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
    if (place == LAKE && passesTheMiddle(before, you.oars)) playMusicBox(HALFWAY_BACK);
    you.rest = sinceYourStroke = sinceYouRowed = 0;
}

static void reachForward(void) {
    const u16 before = you.oars, step = leanStep();
    you.oars = before > step ? before - step : 0;
    if (place != LAKE) return;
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
    if (pressed && chapter == DARK) SYS_hardReset();
    if (pressed) {
        hasRowed = TRUE;
        helping = HELP;
    }
    const bool isHelping = helping < HELP, helpPulls = helping >= HELP_PULLS_FROM && helping < HELP_PULLS_TO;
    helping = min(helping + tick, HELP);
    rowYourBoat(pad & BUTTON_LEFT || (isHelping && !helpPulls), pad & BUTTON_RIGHT || (isHelping && helpPulls));
    lean(pad & BUTTON_UP ? -DRIFT : pad & BUTTON_DOWN ? DRIFT : 0);
}

// ---- The other boat ----

static void rowOther(s16 along, s16 across) {
    other.pushX = pushFor(along);
    other.pushY = pushFor(across);
    addStrokeRing(&other);
    other.rest = 0;
    probeOtherStrokes++;
    const u16 distance = abs(pixel(other.x) - pixel(you.x)) + (pixel(you.y) - pixel(other.y)) * 2;
    playNote(OTHER, tune[phrase < PHRASES ? phrase : PHRASES - 1].theirs, THEIR_VOLUME + (distance >> 5));
}

#define THEIR_PULL SECONDS(1)
#define THEIR_SWING SECONDS(2)

static void swingTheirOars(void) {
    const u16 swung = other.rest - THEIR_PULL;
    other.isPulling = other.rest < THEIR_PULL;
    if (other.isPulling) other.oars = divu(times(other.rest, 256), THEIR_PULL) << SWEEP_BITS;
    else other.oars = swung < THEIR_SWING ? (256 - divu(times(swung, 256), THEIR_SWING)) << SWEEP_BITS : 0;
}

// ---- The light ----

// It waits at places where something sleeps. When you come and rest your oars there, it wakes up.
static const s16 places[] = {LILY_POND, HOUSE_BY_THE_WATER};
#define PLACES 2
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

static u16 nextPlace;
static u16 waking; // time left
static bool isAwake[PLACES];

// Before the first stroke, it comes up to you, turns back and waits. If that isn't enough, the oars show you.
static s16 invite(void) {
    static u16 waited, step;
    const bool wasClose = step < INVITATION / 2;
    step = step + tick >= INVITATION ? 0 : step + tick;
    const bool isClose = step < INVITATION / 2;
    if (isClose != wasClose) playNote(OTHER, isClose ? 69 : 74, THEIR_VOLUME);
    const bool hadShown = waited >= SHOWS_HOW;
    waited = min(waited + tick, SHOWS_HOW);
    if (waited == SHOWS_HOW && !hadShown) helping = 0;
    return pixel(you.x) + (isClose ? COMES_CLOSE : TURNS_BACK);
}

static void wakeUp(u16 which) {
    // Each lily opens with a note, and the house lights up with a whole chord.
    static const u8 melody[] = {57, 60, 62, 65, 69, 72, 74};
    const u16 before = waking;
    waking = waking > tick ? waking - tick : 0;
    const u16 was = divu(WAKING - before, SECONDS(0.5)), now = divu(WAKING - waking, SECONDS(0.5));
    if (which == 0 && now != was && now && now <= POND_LILIES) playNote(now & 1 ? OTHER : YOU, melody[now - 1], THEIR_VOLUME);
    if (waking) return;
    nextPlace++;
}

static void beginToWake(u16 which) {
    waking = WAKING;
    isAwake[which] = TRUE;
    awake++;
    if (which != 1) return;
    playNote(YOU, 50, 4);
    playNote(OTHER, 65, THEIR_VOLUME);
    playNote(OTHER, 69, THEIR_VOLUME);
    playNote(OTHER, 74, THEIR_VOLUME);
}

static s16 whereTheLightWantsToBe(void) {
    const s16 yourX = pixel(you.x);
    if (!hasRowed) return invite();
    if (nextPlace == PLACES) return yourX + FARTHEST_LEAD;
    const s16 place = places[nextPlace];
    if (waking) {
        wakeUp(nextPlace);
        return max(place, yourX) + 40;
    }
    if (yourX > place + TOO_FAR_PAST) nextPlace++;
    else if (abs(yourX - place) < NEARBY && you.rest > ARRIVED) beginToWake(nextPlace);
    return min(place + 20, yourX + FARTHEST_LEAD);
}

static void moveTheLight(void) {
    static const s8 bob[16] = {0, 1, 2, 3, 3, 3, 2, 1, 0, -1, -2, -3, -3, -3, -2, -1};
    other.x += (PIXELS(whereTheLightWantsToBe()) - other.x) >> 5;
    other.y = PIXELS(LIGHT_Y + bob[(probeFrame >> 3) & 15]);
    const bool isCalling = hasRowed && !waking && nextPlace < PLACES;
    if (!isCalling || other.rest < SECONDS(5)) return;
    other.rest = 0;
    playNote(OTHER, 74, THEIR_VOLUME + 4);
}

static s16 lightX(void) {
    return pixel(other.x) - camera;
}

// ---- The last scene ----

#define BESIDE 90
#define PATIENCE SECONDS(7)
#define SIDE_BY_SIDE_X 42
#define SIDE_BY_SIDE_Y 26
#define SUN_X 200

static bool isYourTurn;
static u16 sinceYourNote;
static s16 anchorX, anchorY;

// The other boat keeps pace with yours. Its rower plays, and then leaves a gap that only you can fill.
static void rowSideBySide(void) {
    sinceYourNote = min(sinceYourNote + tick, GLIDE);
    other.x += (you.x + PIXELS(SIDE_BY_SIDE_X) - other.x) >> 5;
    other.y += (you.y - PIXELS(SIDE_BY_SIDE_Y) - other.y) >> 5;
    if (phrase == PHRASES) {
        if (sinceYourNote < SECONDS(7)) return;
        chapter = DEPARTURE;
        anchorX = pixel(you.x);
        anchorY = pixel(you.y);
        return;
    }
    const bool isTimeToPlay = isYourTurn ? other.rest >= PATIENCE : other.rest >= SECONDS(3) && you.rest >= SECONDS(3);
    if (!isTimeToPlay) return;
    rowOther(0, 0);
    isYourTurn = TRUE;
}

static bool fillsTheGap(void) {
    return place == SEA && chapter == DUET && isYourTurn;
}

static void fillTheGap(void) {
    playNote(YOU, tune[phrase].yours, YOUR_VOLUME);
    phrase++;
    isYourTurn = FALSE;
    sinceYourNote = 0;
}

// Each stroke takes the other boat closer to the horizon, where strokes look shorter.
static void rowOutToSea(void) {
    if (other.rest < SECONDS(7)) return;
    const s16 left = pixel(other.y) - HORIZON;
    if (left < 3) {
        chapter = LETTING_GO;
        return;
    }
    phrase = phrase >= PHRASES - 1 ? 0 : phrase + 1;
    rowOther((camera + SUN_X - pixel(other.x)) / 3, -max(left / 3, 6));
}

// You can try to follow, but the swell brings you gently back.
static void bringYouBack(void) {
    if (you.rest < SECONDS(1)) return;
    you.x += (PIXELS(anchorX) - you.x) >> 7;
    you.y += (PIXELS(anchorY) - you.y) >> 7;
}

static u16 easeInOut(u16 time, u16 from, u16 to, u16 distance) {
    if (time <= from) return 0;
    if (time >= to) return distance;
    const u16 part = divu((u32)(time - from) << 8, to - from);
    const u16 eased = part < 128 ? (part * part) >> 7 : 256 - (((256 - part) * (256 - part)) >> 7);
    return times(eased, distance) >> 8;
}

// All night, not rowing has been how you found the other boat. Now it's how you let it go.
static void letTheMorningCome(void) {
    if (sinceYourStroke < STOPPED) return;
    dawn += tick;
    other.y = PIXELS(HORIZON + 2 - easeInOut(dawn, 0, LAST_LIGHT, HORIZON + 2 - OUT_OF_SIGHT));
    tilt = easeInOut(dawn, TILT_BEGINS, TILT_ENDS, TILT);
    journey = min(divu(times(dawn, JOURNEY), FULL_DAY), JOURNEY);
    if (dawn < LAST_LIGHT) return;
    darkness = min((dawn - LAST_LIGHT) / (u16)SECONDS(0.7), PITCH_DARK);
    if (dawn >= LAST_LIGHT + SECONDS(8)) chapter = DARK;
}

static void playTheLastScene(void) {
    sinceYourStroke = min(sinceYourStroke + tick, STOPPED);
    if (chapter == APPROACH && abs(pixel(other.x) - pixel(you.x)) < BESIDE) {
        chapter = DUET;
        phrase = 0;
        isYourTurn = FALSE;
    }
    if (chapter == DUET) rowSideBySide();
    if (chapter == DEPARTURE) rowOutToSea();
    if (chapter == LETTING_GO) letTheMorningCome();
    if (chapter >= DEPARTURE) bringYouBack();
}

// ---- Water ----

#define SWELL 1 // the sea is never quite still
#define GENTLE 2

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

static void calmTheWater(void) {
    unrest = unrest > tick ? unrest - tick : 0;
    const u16 calm = unrest >= CLEARING ? 0 : FULL_CLARITY - divu(unrest * FULL_CLARITY + CLEARING - 1, CLEARING);
    if (clarity > calm) {
        if (probeFrame & 1) clarity--;
    } else {
        clarity = calm;
    }
    if (probeFrame % 3) return;

    spreadRipples(max(divu(min(unrest, CLEARING) * (WAVE_LEVELS - 1), CLEARING), SWELL));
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
    return place == LAKE ? sway[((probeFrame >> 5) - band) & 31] : 0;
}

// The console can push every line of the picture sideways by its own distance. That gives both the
// ripples and the depth: the mist, the bank, the hills and the near water pass at different speeds.
static void scrollEverything(void) {
    static s16 shifts[LINES][2];
    s16 *line = shifts[0];
    const u16 horizon = WATERLINE + tilt;
    const s16 bank = -(camera >> 1), hills = place == LAKE ? -(camera >> 3) : 0;
    const s16 aboveWater = place == LAKE ? bank : 0;
    // A faint wind. Any stronger, and it would hide which way you are going.
    const s16 drift = bank - (probeFrame >> 6);
    for (u16 i = horizon; i; i--) {
        *line++ = aboveWater;
        *line++ = drift;
    }
    for (u16 band = 0, start = horizon; start < LINES; band++, start += 8) {
        const s8 *wave = bandWaves[band];
        const s16 front = band < NEAR_BAND ? bank : -camera;
        const s16 back = band < HILL_BANDS ? hills : swayOf(band);
        for (u16 i = min(8, LINES - start); i; i--) {
            const s16 shift = *wave++;
            *line++ = front + shift;
            *line++ = back + shift;
        }
    }
    DMA_queueDma(DMA_VRAM, shifts, VDP_HSCROLL_TABLE, LINES * 2, 2);
}

// ---- Colours ----

typedef struct {
    const u8 *before; // dark, or broken by a stroke
    const u8 *after;  // glowing, or still
} Colours;

// How each place begins and ends.
static const Colours beginnings[] = {[LAKE] = {LAKE_DUSK_DARK, LAKE_DUSK_GLOWING}, [SEA] = {SEA_FIRST_LIGHT_BROKEN, SEA_FIRST_LIGHT_STILL}};
static const Colours ends[] = {[LAKE] = {LAKE_NIGHT_DARK, LAKE_NIGHT_GLOWING}, [SEA] = {SEA_SUNRISE_BROKEN, SEA_SUNRISE_STILL}};

#define THIRD_SKY_COLOUR 3 // the ones before it are where the sky is brightest

static u16 colours[COLOURS];

static inline u16 mix(u16 from, u16 to, u16 part, u16 bits) {
    return (u16)(times(from, (1 << bits) - part) + times(to, part)) >> bits;
}

// The windows have a colour of their own, so the house can sleep in the colour of its walls.
static bool isAWindowAsleep(u16 number) {
    return place == LAKE && !isAwake[1] && (number == WINDOW_COLOUR || number == 16 + WINDOW_COLOUR);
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
    const u16 which = place == LAKE && aurora ? lightsIn(number) : NOT_LIT;
    const u16 at = (isAWindowAsleep(number) ? number + DARK_COLOUR - WINDOW_COLOUR : number) * 3;
    const Colours *beginning = &beginnings[place], *end = &ends[place];
    const u16 light = place == LAKE ? glow : clarity * (32 / FULL_CLARITY);
    u16 parts[3];
    for (u16 i = 0; i < 3; i++) {
        const u16 before = mix(beginning->before[at + i], beginning->after[at + i], light, 5);
        const u16 after = mix(end->before[at + i], end->after[at + i], light, 5);
        u16 part = mix(before, after, journey, 5);
        if (which != NOT_LIT) part = mix(part, NORTHERN_LIGHTS[which * 3 + i], aurora, 5);
        parts[i] = (mix(part, 0, darkness, 3) + 16) >> 5;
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
// So the lake changes one shade of one colour at a time.
#define FRAMES_PER_SHADE 7

static void mixAllColours(void) {
    for (u16 i = 0; i < COLOURS; i++) colours[i] = mixColour(i);
}

static void mixSomeColours(u16 count) {
    static u16 next, sinceAShade;
    const bool isGentle = place == LAKE && !darkness;
    sinceAShade++;
    while (count--) {
        const u16 wanted = mixColour(next);
        if (isGentle && colours[next] != wanted) {
            if (sinceAShade < FRAMES_PER_SHADE) break;
            sinceAShade = 0;
            colours[next] = oneShadeCloser(colours[next], wanted);
        } else {
            colours[next] = wanted;
        }
        next = (next + 1) % COLOURS;
    }
    if (isGentle && !aurora) hideTheNorthernLights();
    PAL_setColors(0, colours, COLOURS, DMA_QUEUE);
}

// ---- Scenery ----

// A stretch of scenery that is longer than the plane. The plane is a loop, so each column is drawn
// just before it slides into view, over one that has left on the other side.
#define MARGIN 12
static s16 firstBankColumn, firstNearColumn;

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

// Side by side, you both move to the middle of the picture. When the other boat leaves, the picture stays.
static void followYou(void) {
    static u16 yourPlace = YOUR_PLACE;
    if (place == SEA) {
        if (chapter == DUET && yourPlace < SHARED_PLACE && !(probeFrame & 7)) yourPlace++;
        if (chapter < DEPARTURE) camera = pixel(you.x) - yourPlace;
        return;
    }
    camera = clamp(pixel(you.x) - YOUR_PLACE_ON_THE_LAKE, 0, NEAR_WATER_COLUMNS * 8 - COLUMNS * 8);
    drawColumnsUpTo(&firstNearColumn, (camera >> 3) - MARGIN, drawNearColumn);
    drawColumnsUpTo(&firstBankColumn, (camera >> 4) - MARGIN, drawBankColumn);
}

static void drawRow(VDPPlane plane, u16 row, const u16 *tiles, u16 attributes) {
    for (u16 column = 0; column < PLANE_COLUMNS; column++) VDP_setTileMapXY(plane, attributes ^ (tiles[column] + TILE_USER_INDEX), column, row);
}

static void drawMist(void) {
    for (u16 row = 0; row < WATER_ROW; row++) drawRow(BG_B, row, &MIST_MAP[row * PLANE_COLUMNS], TILE_ATTR(MIST, TRUE, FALSE, FALSE));
}

static void drawLake(void) {
    drawMist();
    for (u16 row = WATER_ROW; row < ROWS; row++) drawRow(BG_B, row, &LAKE_SKY[(row - WATER_ROW) * PLANE_COLUMNS], TILE_ATTR(WATER, FALSE, FALSE, FALSE));
    firstBankColumn = firstNearColumn = -MARGIN - PLANE_COLUMNS;
}

// The plane is a loop up and down too. Row -1 is the same as row 31, which is below the picture.
#define PLANE_ROWS 32
static u16 skyRowsDrawn;

static void drawSkyRow(u16 height) {
    const u16 row = (WATER_ROW - 1 - height) & (PLANE_ROWS - 1);
    drawRow(BG_A, row, &SEA_SKY[height * PLANE_COLUMNS], TILE_ATTR(MIST, FALSE, TRUE, FALSE));
    if (height >= WATER_ROW) VDP_clearTileMapRect(BG_B, 0, row, PLANE_COLUMNS, 1);
}

// The water has priority, so that the sun can be a sprite that rises from behind it.
static void drawSea(void) {
    drawMist();
    for (u16 row = WATER_ROW; row < ROWS; row++) {
        const u16 start = (row - WATER_ROW) * PLANE_COLUMNS;
        drawRow(BG_B, row, &SEA_SKY[start], TILE_ATTR(WATER, TRUE, FALSE, FALSE));
        drawRow(BG_A, row, &GLINTS[start], TILE_ATTR(WATER, TRUE, FALSE, FALSE));
    }
    for (skyRowsDrawn = 0; skyRowsDrawn < WATER_ROW + 2; skyRowsDrawn++) drawSkyRow(skyRowsDrawn);
}

// The view tilts up by scrolling. New sky is drawn over water that has just left at the bottom.
static void lookUp(void) {
    if (place != SEA) return;
    if (skyRowsDrawn < WATER_ROW + 2 + tilt / 8) drawSkyRow(skyRowsDrawn++);
    // The mist lifts from the top, a row at a time.
    static u16 rowsLifted;
    if (rowsLifted < WATER_ROW && dawn > SECONDS(5) + rowsLifted * (u16)SECONDS(2)) VDP_clearTileMapRect(BG_B, 0, rowsLifted++, PLANE_COLUMNS, 1);
    VDP_setVerticalScroll(BG_A, -tilt);
    VDP_setVerticalScroll(BG_B, -tilt);
}

// ---- Sprites ----

static u16 spriteCount;
static u16 inFrontOfTheWater;

static void addSprite(s16 x, s16 y, u8 size, u16 attributes) {
    y += tilt;
    if (x <= -32 || x >= COLUMNS * 8 || y >= LINES) return;
    VDPSprite *sprite = &vdpSpriteCache[spriteCount++];
    sprite->x = x + 0x80;
    sprite->y = y + 0x80;
    sprite->size = size;
    sprite->link = spriteCount;
    sprite->attribut = (attributes | inFrontOfTheWater) + TILE_USER_INDEX;
}

static void addStrip(s16 x, s16 y, u16 tile, u16 attributes) {
    addSprite(x, y, SPRITE_SIZE(4, 1), attributes + tile);
    addSprite(x + 32, y, SPRITE_SIZE(2, 1), attributes + tile + 4);
}

static void drawHull(s16 x, s16 y, u16 tile) {
    for (u16 strip = 0; strip < 4; strip++)
        addStrip(x - 24, y - 30 + strip * 8, tile + strip * 6, TILE_ATTR(THINGS, FALSE, FALSE, FALSE));
}

static u16 oarPosition(const Boat *boat) {
    return min(times(boat->oars >> SWEEP_BITS, OAR_POSITIONS) >> 8, OAR_POSITIONS - 1);
}

// The rower leans back in three steps, while the oars take six.
static u16 rowerTile(const Boat *boat, u16 firstTile) {
    return firstTile + (oarPosition(boat) >> 1) * BOAT_TILES;
}

#define LIFTED 4 // pixels, when the blades are out of the water

static void drawBoat(const Boat *boat, s16 x, s16 y, u16 firstTile) {
    const u16 position = oarPosition(boat), lift = boat->isPulling ? 0 : LIFTED;
    const u16 attributes = TILE_ATTR(THINGS, FALSE, FALSE, FALSE);
    addSprite(x - 16, y - 14 - lift, SPRITE_SIZE(4, 3), attributes + NEAR_OAR_TILE + position * 12);
    drawHull(x, y, rowerTile(boat, firstTile));
    addSprite(x - 16, y - 18 - lift, SPRITE_SIZE(4, 1), attributes + FAR_OAR_TILE + position * 4);
}

static s16 waveAt(s16 y) {
    const s16 line = y - WATERLINE;
    return line < 0 || line >= WATER_LINES ? 0 : bandWaves[line >> 3][line & 7];
}

static void drawReflection(const Boat *boat, s16 x, s16 y, u16 firstTile) {
    const u16 attributes = TILE_ATTR(REFLECTIONS, FALSE, TRUE, FALSE);
    // The oar meets its reflection where the blade touches the water, which is closer to you than the keel is.
    const s16 blade = y + (boat->isPulling ? 4 : 4 + LIFTED);
    addSprite(x - 16 + waveAt(blade + 12), blade, SPRITE_SIZE(4, 3), attributes + NEAR_OAR_TILE + oarPosition(boat) * 12);
    for (u16 strip = 0; strip < 4; strip++) {
        const s16 top = y + 2 + strip * 8;
        addStrip(x - 24 + waveAt(top), top, rowerTile(boat, firstTile) + (3 - strip) * 6, attributes);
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

static void drawRings(void) {
    static const u16 tiles[] = {RING_0_TILE, RING_1_TILE, RING_2_TILE, RING_3_TILE};
    static const u16 swirls[] = {SWIRL_0_TILE, SWIRL_1_TILE, SWIRL_2_TILE, SWIRL_3_TILE};
    for (Ring *ring = rings; ring < &rings[RINGS]; ring++) {
        if (!ring->visible) continue;
        const u16 life = place == LAKE ? SWIRL_LIFE : RING_LIFE;
        const u16 picture = divu(ring->age, life / 4);
        const u16 swirl = ring->age < SECONDS(0.2) ? 0 : ring->age < SECONDS(0.7) ? 1 : ring->age < SECONDS(2.2) ? 2 : 3;
        if (place == LAKE) {
            addSprite(ring->x - camera - 16, ring->y - 8, SPRITE_SIZE(4, 2), TILE_ATTR(THINGS, FALSE, FALSE, FALSE) + swirls[swirl]);
            drawRipple(ring->x - camera, ring->y, ring->age);
        } else addSprite(ring->x - camera - 16, ring->y - 4, SPRITE_SIZE(4, 1), TILE_ATTR(THINGS, FALSE, FALSE, FALSE) + tiles[picture]);
        ring->age += tick;
        if (ring->age >= life) ring->visible = FALSE;
    }
}

#define OUT_OF_THE_MIST 110
#define FURTHER_AWAY 108
#define FAR_AWAY 84

// Two layers of the same mist, in front of the hull, drifting slowly back and forth past each other.
static void drawMistAround(s16 x, s16 y) {
    static const s8 sway[16] = {0, 2, 4, 5, 6, 5, 4, 2, 0, -2, -4, -5, -6, -5, -4, -2};
    const s16 drift = sway[(probeFrame >> 5) & 15];
    for (u16 half = 0; half < 2; half++) {
        addSprite(x - 36 + drift + half * 32, y - 11, SPRITE_SIZE(4, 2), TILE_ATTR(THINGS, FALSE, FALSE, FALSE) + MIST_PATCH_TILE + half * 8);
        addSprite(x + 4 - drift - half * 32, y - 18, SPRITE_SIZE(4, 2), TILE_ATTR(THINGS, FALSE, FALSE, TRUE) + MIST_PATCH_TILE + half * 8);
    }
}

static void drawOther(void) {
    const s16 x = pixel(other.x) - camera, y = pixel(other.y);
    if (y < FAR_AWAY) {
        addSprite(x - 8, y - 6, SPRITE_SIZE(2, 1), TILE_ATTR(THINGS, FALSE, FALSE, FALSE) + FAR_AWAY_TILE);
    } else if (y < FURTHER_AWAY) {
        addSprite(x - 12, y - 7, SPRITE_SIZE(3, 1), TILE_ATTR(THINGS, FALSE, FALSE, FALSE) + FURTHER_AWAY_TILE);
    } else {
        const bool isNear = chapter > APPROACH || abs(pixel(other.x) - pixel(you.x)) < OUT_OF_THE_MIST;
        if (!isNear) drawMistAround(x, y);
        // In the mist, the other boat is a smudge.
        if (isNear) drawBoat(&other, x, y, OLD_ROWING_TILE);
        else drawHull(x, y, SMUDGE_TILE);
    }
}

static void drawOtherReflection(void) {
    static const u16 streaks[] = {STREAK_2_TILE, STREAK_2_TILE, STREAK_1_TILE, STREAK_1_TILE, STREAK_0_TILE};
    if (clarity < FULL_CLARITY / 2) return;
    const s16 x = pixel(other.x) - camera, y = pixel(other.y);
    if (y < FAR_AWAY) {
        addSprite(x - 8, y + 1, SPRITE_SIZE(2, 1), TILE_ATTR(REFLECTIONS, FALSE, TRUE, FALSE) + FAR_AWAY_TILE);
    } else if (y < FURTHER_AWAY) {
        addSprite(x - 12, y + 1, SPRITE_SIZE(3, 1), TILE_ATTR(REFLECTIONS, FALSE, TRUE, FALSE) + FURTHER_AWAY_TILE);
    } else {
        const s16 top = y + 13;
        const s16 lantern = x + 17;
        addSprite(lantern - 8 + waveAt(top + 8), top, SPRITE_SIZE(2, 4), TILE_ATTR(REFLECTIONS, FALSE, FALSE, FALSE) + streaks[clarity - FULL_CLARITY / 2]);
        drawReflection(&other, x, y, OLD_ROWING_TILE);
    }
}

#define SUN_RISES 26

// Behind the water, so only what is above the horizon shows. Its glitter is in front.
static void drawSun(void) {
    const u16 height = easeInOut(dawn, SUN_APPEARS, LAST_LIGHT, SUN_RISES);
    if (!height) return;
    for (u16 i = 0; i < 2; i++)
        addSprite(SUN_X - 8 + waveAt(WATERLINE + 8 + i * 24) * 2, WATERLINE + 2 + i * 26, SPRITE_SIZE(2, min(1 + height / 5, 4)), TILE_ATTR(THINGS, FALSE, FALSE, FALSE) + STREAK_2_TILE);
    inFrontOfTheWater = FALSE;
    addSprite(SUN_X - 16, WATERLINE + 2 - height, SPRITE_SIZE(4, 4), TILE_ATTR(THINGS, FALSE, FALSE, FALSE) + SUN_TILE);
}

static void drawTheLight(void) {
    static const u16 streaks[] = {STREAK_0_TILE, STREAK_1_TILE};
    const s16 x = lightX() - 8, y = pixel(other.y);
    const u16 flicker = (probeFrame >> 4) & 1;
    addSprite(x, y - 8, SPRITE_SIZE(2, 2), TILE_ATTR(THINGS, FALSE, FALSE, FALSE) + (flicker || waking ? WISP_1_TILE : WISP_0_TILE));
    addSprite(x, LIGHT_Y + 12, SPRITE_SIZE(2, 4), TILE_ATTR(REFLECTIONS, FALSE, FALSE, FALSE) + streaks[flicker]);
}

// They open one after the other, from the middle of the pond and outwards.
static void drawLilies(void) {
    static const u16 pictures[] = {LILY_0_TILE, LILY_1_TILE, LILY_2_TILE};
    const bool isOpening = waking && nextPlace == 0;
    for (u16 i = 0; i < POND_LILIES; i++) {
        u16 opened = isAwake[0] ? 2 : 0;
        if (isOpening) {
            const u16 time = WAKING - waking, begins = (i + 1) * SECONDS(0.5);
            opened = time < begins ? 0 : time < begins + SECONDS(0.4) ? 1 : 2;
        }
        addSprite(LILY_POND + pond[i][0] - camera - 8, pond[i][1] - 5, SPRITE_SIZE(2, 1), TILE_ATTR(THINGS, FALSE, FALSE, FALSE) + pictures[opened]);
    }
}

static void drawJetty(void) {
    for (u16 part = 0; part < 2; part++)
        addSprite(part * 32 - camera, 128, SPRITE_SIZE(4, 3), TILE_ATTR(THINGS, FALSE, FALSE, FALSE) + JETTY_TILE + part * 12);
}

// The first sprites are in front.
static void drawSprites(void) {
    spriteCount = 0;
    inFrontOfTheWater = place == SEA ? TILE_ATTR_PRIORITY_MASK : 0;
    const s16 x = pixel(you.x) - camera, y = pixel(you.y);
    if (place == LAKE) drawTheLight();
    if (place == SEA && y < pixel(other.y)) drawOther();
    drawBoat(&you, x, y, ROWING_TILE);
    if (place == SEA && y >= pixel(other.y)) drawOther();
    if (place == LAKE) {
        drawJetty();
        drawLilies();
    }
    drawRings();
    if (place == SEA) drawOtherReflection();
    drawReflection(&you, x, y, ROWING_TILE);
    if (place == SEA) drawSun();
    vdpSpriteCache[spriteCount - 1].link = 0;
    VDP_updateSprites(spriteCount, DMA_QUEUE);
}

// ---- Putting it together ----

// Happens with the screen off, while it's dark.
static void arriveAt(Place next) {
    place = next;
    VDP_setEnable(FALSE);
    you = (Boat){PIXELS(START_X), PIXELS(START_Y), 0, 0, GLIDE, FULL_SWEEP / 2, FALSE};
    yourSpeed = 0;
    pullEnded = FULL_SWEEP;
    other = you;
    other.x += PIXELS(place == LAKE ? LIGHT_START_LEAD : SEA_LEAD);
    other.y -= PIXELS(8);
    phrase = 0;
    journey = 0;
    unrest = 0;
    clarity = FULL_CLARITY;
    glow = 0;
    isAlone = TRUE;
    if (place == LAKE) {
        VDP_loadTileData(lakeTiles, TILE_USER_INDEX + FIRST_TILE_OF_A_PLACE, LAKE_TILES, DMA);
        drawLake();
        mixAllColours();
    } else {
        VDP_loadTileData(seaTiles, TILE_USER_INDEX + FIRST_TILE_OF_A_PLACE, SEA_TILES, DMA);
        drawSea();
        chapter = FIRST_CHAPTER;
        anchorX = START_X;
        anchorY = START_Y;
    }
    followYou();
    mixSomeColours(COLOURS);
    VDP_setEnable(TRUE);
}

static void setUp(void) {
    VDP_setEnable(FALSE);
    VDP_setScrollingMode(HSCROLL_LINE, VSCROLL_PLANE);
    VDP_loadTileData(sharedTiles, TILE_USER_INDEX, SHARED_TILES, DMA);
    tick = IS_PAL_SYSTEM ? 6 : 5;
    splashVolume = SILENCE;
    PSG_setNoise(PSG_NOISE_TYPE_WHITE, PSG_NOISE_FREQ_CLOCK8);
    tuneInstruments();
    arriveAt(FIRST_PLACE);
}

// The lake ends in the dark, and the sea begins there.
static bool hasLeftTheLake(void) {
    const bool isLeaving = pixel(you.x) >= LAKE_END;
    if (probeFrame % 16 == 0) {
        if (isLeaving && darkness < PITCH_DARK) darkness++;
        if (!isLeaving && darkness) darkness--;
    }
    return darkness == PITCH_DARK && probeFrame % 16 == 15;
}

static void crossTheLake(void) {
    moveTheLight();
    journey = clamp((pixel(you.x) - START_X) / ((LAKE_END - START_X) / JOURNEY), 0, JOURNEY);
}

int main(bool hard) {
    setUp();
    SYS_doVBlankProcess();
    u32 lastFrame = vtimer;
    while (TRUE) {
        listenToThePad();
        glide();
        moveBoat(&other, OUT_OF_SIGHT);
        swingTheirOars();
        if (place == LAKE) crossTheLake();
        else playTheLastScene();
        followYou();
        lookUp();
        if (place == LAKE) lightTheLake();
        else calmTheWater();
        makeWaterSounds();
        makeWaves();
        scrollEverything();
        mixSomeColours(place == LAKE ? 5 : 4); // the sunrise has more to draw
        drawSprites();
        SYS_doVBlankProcess();

        probeFrame++;
        probeX = pixel(you.x);
        probeY = pixel(you.y);
        probeClarity = clarity;
        probeCamera = camera;
        probeOars = you.oars >> SWEEP_BITS;
        probeSpeed = yourSpeed;
        probeHarmony = harmony;
        probeAurora = aurora;
        probeGlow = glow;
        probeAwake = awake;
        probeOtherX = pixel(other.x);
        probeLightX = lightX();
        probePlace = place;
        probeChapter = chapter;
        probePhrase = phrase;
        probeDawn = dawn;
        probeTilt = tilt;
        probeLateFrames += vtimer - lastFrame - 1;
        if (place == LAKE && hasLeftTheLake()) {
            arriveAt(SEA);
            SYS_doVBlankProcess(); // loading takes most of a frame, so begin with a whole one
        } else if (place == SEA && chapter < LETTING_GO && darkness && probeFrame % 16 == 0) darkness--;
        lastFrame = vtimer;
    }
}
