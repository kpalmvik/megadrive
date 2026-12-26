#include <genesis.h>

typedef struct {
    s16 left, right, top, bottom;
} Reeds;

#include "art.h"

// ---- Time ----

// Everything here is timed in 300ths of a second. An American console draws 60 pictures per second and
// a European one 50, so a picture is 5 or 6 of these, and both row equally fast.
#define SECONDS(s) ((u16)((s) * 300))
#define GLIDE SECONDS(10)

// How long the water stays blind after a stroke, and how long it then takes to clear.
#define BLIND_SECONDS 3
#define CLEARING SECONDS(2.5)
#define MOST_BLIND SECONDS(6)

// A stroke this soon after the last one is only a splash.
#define SPLASH SECONDS(2)
// Two directions pressed within this time are one slanting stroke. Thumbs aren't exact.
#define SAME_STROKE SECONDS(0.15)

#define REEDS_SLOW TRUE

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
}

// All the notes come from one scale, D F G A C, so nothing you play can be wrong.
static const u8 yourScale[] = {50, 53, 55, 57, 60, 62, 65};
#define YOUR_NOTES 7

// Rowing towards a shore goes up or down the scale. Rowing along the lake wanders around it.
static u16 yourNextNote(u16 pad) {
    static const s8 wander[] = {2, -1, 1, 2, -1, -2, 1, -2};
    static s16 place = 1;
    static u16 step;
    if (pad & BUTTON_UP) place++;
    else if (pad & BUTTON_DOWN) place--;
    else place += wander[step++ % 8];
    place = clamp(place, 0, YOUR_NOTES - 1);
    return yourScale[place];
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
    splashAge = min(splashAge + 1, 255);
    const u16 rushing = splashAge < 6 ? splashVolume + 6 - splashAge : splashVolume + ((splashAge - 6) >> 3);
    PSG_setEnvelope(NOISE, min(min(lapping, rushing), SILENCE));
}

// ---- The boat ----

// Positions are in 4096ths of a pixel, and speeds in the same per 300th of a second.
#define PIXEL_BITS 12
#define PIXELS(p) ((s32)(p) << PIXEL_BITS)

// These take a full stroke 160 pixels along the lake, or 40 pixels towards a shore.
#define PUSH_ALONG 687
#define PUSH_ACROSS 172

#define FAR_SHORE 138
#define NEAR_SHORE 198
#define START_X 84
#define START_Y 158
#define YOUR_PLACE 72 // on the screen

// The other rower answers your stroke when the water begins to clear, and makes for a place this far
// ahead of where your glide will end. Shorter strokes than half a one aren't worth the trouble.
#define LEAD 215
#define ANSWER_AFTER SECONDS(3.5)
#define SHORTEST_STROKE 80
#define FULL_STROKE 160
#define OTHER_START_LEAD 60

typedef struct {
    s32 x;
    s32 y;
    s16 pushX;
    s16 pushY;
    u16 rest; // since the last stroke
    bool facesLeft;
} Boat;

typedef struct {
    s16 x;
    s16 y;
    u16 age;
    bool visible;
} Ring;

#define RINGS 4
#define RING_LIFE SECONDS(1.6)

static u16 tick;
static Boat you;
static Boat other;
static s16 glideX, glideY; // what was left of your last glide when you made this stroke
static u16 strokePower;
static u16 unrest; // time until the water is still
static u16 clarity;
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
u16 probeOtherX;
u16 probeOtherY;
u16 probeLateFrames;

static inline s16 pixel(s32 position) {
    return position >> PIXEL_BITS;
}

// The glide slows down evenly to nothing. The square makes it fast at first and long at the end.
static s16 speedAfter(s16 push, u16 rest) {
    const u16 left = (u16)(GLIDE - rest) / (u16)12; // 250 to 0
    return ((s32)push * (s16)((left * left) >> 8)) >> 8;
}

static void moveBoat(Boat *boat, bool isSlowed) {
    s32 stepX = (s32)speedAfter(boat->pushX, boat->rest) * (s16)tick;
    s32 stepY = (s32)speedAfter(boat->pushY, boat->rest) * (s16)tick;
    if (isSlowed) {
        stepX >>= 2;
        stepY >>= 2;
    }
    boat->x += stepX;
    boat->y = clamp(boat->y + stepY, PIXELS(FAR_SHORE), PIXELS(NEAR_SHORE));
    boat->rest = min(boat->rest + tick, GLIDE);
}

// The push that takes a boat this far before the glide runs out.
static s16 pushFor(s16 distance, u16 fullPush, u16 fullDistance) {
    return (s32)distance * fullPush / fullDistance;
}

static s16 whereTheGlideEnds(const Boat *boat) {
    const u16 left = (u16)(GLIDE - boat->rest) / (u16)12;
    return pixel(boat->x + (s32)speedAfter(boat->pushX, boat->rest) * (s16)(left * 4));
}

static bool isInReeds(const Boat *boat) {
    const s16 x = pixel(boat->x), y = pixel(boat->y);
    for (const Reeds *bed = reeds; bed < &reeds[REED_BEDS]; bed++)
        if (x > bed->left - 8 && x < bed->right + 8 && y > bed->top && y < bed->bottom) return TRUE;
    return FALSE;
}

// ---- Strokes ----

static void addRing(s16 x, s16 y) {
    static u16 next;
    rings[next] = (Ring){x, y, 0, TRUE};
    next = (next + 1) % RINGS;
}

static void addStrokeRing(const Boat *boat) {
    addRing(pixel(boat->x) - (boat->facesLeft ? -12 : 12), pixel(boat->y) + 3);
}

static void aim(u16 pad) {
    const bool slanting = (pad & (BUTTON_LEFT | BUTTON_RIGHT)) && (pad & (BUTTON_UP | BUTTON_DOWN));
    if (pad & BUTTON_LEFT) you.facesLeft = TRUE;
    if (pad & BUTTON_RIGHT) you.facesLeft = FALSE;
    s16 along = pad & BUTTON_LEFT ? -PUSH_ALONG : pad & BUTTON_RIGHT ? PUSH_ALONG : 0;
    s16 across = pad & BUTTON_UP ? -PUSH_ACROSS : pad & BUTTON_DOWN ? PUSH_ACROSS : 0;
    if (!(pad & BUTTON_DIR)) along = you.facesLeft ? -PUSH_ALONG : PUSH_ALONG;
    if (slanting) {
        along -= along >> 2;
        across -= across >> 2;
    }
    you.pushX = glideX + (((s32)along * strokePower) >> 8);
    you.pushY = glideY + (((s32)across * strokePower) >> 8);
}

static void breakTheWater(void) {
    const u16 blindLeft = unrest > CLEARING ? unrest - CLEARING : 0;
    unrest = CLEARING + min(SECONDS(BLIND_SECONDS) + blindLeft / 2, MOST_BLIND);
    rippleReach = 0;
}

// The longer you have rested, the stronger the stroke: a half glide gives a quarter of the push.
// Together with what's left of the glide, that makes waiting for the end the fastest way to travel.
static void takeStroke(u16 pad) {
    const u16 rested = min(you.rest / (u16)11, 256);
    strokePower = (rested * rested) >> 8;
    glideX = speedAfter(you.pushX, you.rest);
    glideY = speedAfter(you.pushY, you.rest);
    if (you.rest < SPLASH) {
        glideX /= 2;
        glideY /= 2;
        addRing(pixel(you.x) + 12, pixel(you.y) + 2);
    }
    aim(pad);
    addStrokeRing(&you);
    // Rested strokes ring out, and hurried ones are weak.
    playNote(YOU, yourNextNote(pad), YOUR_VOLUME + ((256 - strokePower) >> 4) + (you.rest < SPLASH ? 8 : 0));
    splash(you.rest < SPLASH ? 5 : 9);
    you.rest = 0;
    breakTheWater();
}

static void listenToThePad(void) {
    static u16 previous;
    const u16 pad = JOY_readJoypad(JOY_1);
    const u16 pressed = pad & ~previous;
    previous = pad;
    if (!pressed) return;
    if ((pressed & BUTTON_DIR) && you.rest < SAME_STROKE) aim(pad);
    else takeStroke(pad);
}

// ---- The other boat ----

static void rowOther(s16 along, s16 across) {
    other.pushX = pushFor(along, PUSH_ALONG, FULL_STROKE);
    other.pushY = pushFor(across, PUSH_ACROSS, 40);
    addStrokeRing(&other);
    other.rest = 0;
    playNote(OTHER, tune[phrase].theirs, THEIR_VOLUME + (abs(pixel(other.x) - pixel(you.x)) >> 5));
    phrase = phrase == PHRASES - 1 ? 0 : phrase + 1;
}

static s16 courseAt(s16 x) {
    const u16 *point = WAY_THROUGH;
    while (x > point[0]) point += 2;
    return point[1];
}

// It waits when you fall behind. Following it also takes you around the reeds.
static void leadTheWay(void) {
    const s16 x = pixel(other.x);
    const s16 distance = min(whereTheGlideEnds(&you) + LEAD - x, FULL_STROKE);
    if (other.rest == GLIDE && you.rest >= ANSWER_AFTER && distance >= SHORTEST_STROKE) rowOther(distance, courseAt(x) - pixel(other.y));
}

// ---- Water ----

static void calmTheWater(void) {
    unrest = unrest > tick ? unrest - tick : 0;
    const u16 calm = unrest >= CLEARING ? 0 : FULL_CLARITY - divu(unrest * FULL_CLARITY + CLEARING - 1, CLEARING);
    if (clarity > calm) {
        if (probeFrame & 1) clarity--;
    } else {
        clarity = calm;
    }
    if (probeFrame % 3) return;

    // A stroke's ripples start at the boat and spread. The water is restless where they have been.
    rippleReach++;
    const s16 boatBand = (pixel(you.y) - WATERLINE) / 8;
    const u16 restless = divu(min(unrest, CLEARING) * (WAVE_LEVELS - 1), CLEARING);
    for (s16 band = 0; band < BANDS; band++) {
        const bool reached = abs(band - boatBand) <= rippleReach;
        if (bandLevels[band] > restless) bandLevels[band]--;
        else if (reached && bandLevels[band] < restless) bandLevels[band]++;
    }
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

// The console can push every line of the picture sideways by its own distance. That gives both the
// ripples and the depth: the mist, the bank, the hills and the near water pass at different speeds.
static void scrollEverything(void) {
    static s16 shifts[LINES][2];
    s16 *line = shifts[0];
    const s16 bank = -(camera >> 1), hills = -(camera >> 3);
    const s16 drift = -(camera >> 1) - (probeFrame >> 4);
    for (u16 i = WATERLINE; i; i--) {
        *line++ = bank;
        *line++ = drift;
    }
    for (u16 band = 0; band < BANDS; band++) {
        const s8 *wave = bandWaves[band];
        const s16 front = band < NEAR_BAND ? bank : -camera;
        const s16 back = band < HILL_BANDS ? hills : 0;
        for (u16 i = 8; i; i--) {
            const s16 shift = *wave++;
            *line++ = front + shift;
            *line++ = back + shift;
        }
    }
    DMA_queueDma(DMA_VRAM, shifts, VDP_HSCROLL_TABLE, LINES * 2, 2);
}

// ---- Colours ----

typedef struct {
    const u8 *broken;
    const u8 *still;
} Colours;

static const Colours dusk = {LAKE_DUSK_BROKEN, LAKE_DUSK_STILL};
static const Colours night = {LAKE_NIGHT_BROKEN, LAKE_NIGHT_STILL};

#define JOURNEY 32
static u16 journey; // how far the place has come, from its first colours to its last
static u16 colours[COLOURS];

static inline u16 mix(u16 from, u16 to, u16 part, u16 bits) {
    return (u16)(times(from, (1 << bits) - part) + times(to, part)) >> bits;
}

static u16 mixColour(u16 number) {
    const u16 at = number * 3;
    u16 parts[3];
    for (u16 i = 0; i < 3; i++) {
        const u16 before = mix(dusk.broken[at + i], dusk.still[at + i], clarity, 3);
        const u16 after = mix(night.broken[at + i], night.still[at + i], clarity, 3);
        parts[i] = (mix(before, after, journey, 5) + 16) >> 5;
    }
    return RGB3_3_3_TO_VDPCOLOR(parts[0], parts[1], parts[2]);
}

// Colours that are on their way somewhere change a few at a time, so nothing ever flashes.
static void mixSomeColours(u16 count) {
    static u16 next;
    while (count--) {
        colours[next] = mixColour(next);
        next = (next + 1) % COLOURS;
    }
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

static void followYou(void) {
    camera = clamp(pixel(you.x) - YOUR_PLACE, 0, NEAR_WATER_COLUMNS * 8 - COLUMNS * 8);
    drawColumnsUpTo(&firstNearColumn, (camera >> 3) - MARGIN, drawNearColumn);
    drawColumnsUpTo(&firstBankColumn, (camera >> 4) - MARGIN, drawBankColumn);
}

static void drawBackground(void) {
    for (u16 column = 0; column < PLANE_COLUMNS; column++) {
        for (u16 row = 0; row < WATER_ROW; row++)
            VDP_setTileMapXY(BG_B, MIST_MAP[row * PLANE_COLUMNS + column] + TILE_ATTR_FULL(MIST, TRUE, FALSE, FALSE, TILE_USER_INDEX), column, row);
        for (u16 row = WATER_ROW; row < ROWS; row++)
            VDP_setTileMapXY(BG_B, LAKE_SKY[(row - WATER_ROW) * PLANE_COLUMNS + column] + TILE_ATTR_FULL(WATER, FALSE, FALSE, FALSE, TILE_USER_INDEX), column, row);
    }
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
    const bool flipped = (attributes & TILE_ATTR_HFLIP_MASK) != 0;
    addSprite(flipped ? x + 16 : x, y, SPRITE_SIZE(4, 1), attributes + tile);
    addSprite(flipped ? x : x + 32, y, SPRITE_SIZE(2, 1), attributes + tile + 4);
}

static void drawBoat(s16 x, s16 y, u16 tile, bool facesLeft) {
    for (u16 strip = 0; strip < 4; strip++)
        addStrip(x - 24, y - 30 + strip * 8, tile + strip * 6, TILE_ATTR(THINGS, FALSE, FALSE, facesLeft));
}

static s16 waveAt(s16 y) {
    const s16 line = y - WATERLINE;
    return line < 0 || line >= WATER_LINES ? 0 : bandWaves[line >> 3][line & 7];
}

static void drawReflection(s16 x, s16 y, u16 tile, bool facesLeft) {
    for (u16 strip = 0; strip < 4; strip++) {
        const s16 top = y + 2 + strip * 8;
        addStrip(x - 24 + waveAt(top), top, tile + (3 - strip) * 6, TILE_ATTR(REFLECTIONS, FALSE, TRUE, facesLeft));
    }
}

static u16 rowingTile(const Boat *boat) {
    const u16 pose = boat->rest < SECONDS(0.15) ? 0 : boat->rest < SECONDS(0.45) ? 1 : boat->rest < SECONDS(0.9) ? 2 : 3;
    return ROWING_TILE + pose * BOAT_TILES;
}

static void drawRings(void) {
    static const u16 tiles[] = {RING_0_TILE, RING_1_TILE, RING_2_TILE, RING_3_TILE};
    for (Ring *ring = rings; ring < &rings[RINGS]; ring++) {
        if (!ring->visible) continue;
        addSprite(ring->x - camera - 16, ring->y - 4, SPRITE_SIZE(4, 1), TILE_ATTR(THINGS, FALSE, FALSE, FALSE) + tiles[divu(ring->age, RING_LIFE / 4)]);
        ring->age += tick;
        if (ring->age >= RING_LIFE) ring->visible = FALSE;
    }
}

// In the mist, the other boat is a smudge. In still water, you can see it, and its lantern.
static void drawOther(void) {
    const s16 x = pixel(other.x) - camera, y = pixel(other.y);
    drawBoat(x, y, SMUDGE_TILE, other.facesLeft);
}

static void drawOtherReflection(void) {
    static const u16 streaks[] = {STREAK_2_TILE, STREAK_2_TILE, STREAK_1_TILE, STREAK_1_TILE, STREAK_0_TILE};
    if (clarity < FULL_CLARITY / 2) return;
    const s16 x = pixel(other.x) - camera, y = pixel(other.y);
    const s16 top = y + 13;
    const s16 lantern = x + (other.facesLeft ? -17 : 17);
    addSprite(lantern - 8 + waveAt(top + 8), top, SPRITE_SIZE(2, 4), TILE_ATTR(REFLECTIONS, FALSE, FALSE, FALSE) + streaks[clarity - FULL_CLARITY / 2]);
    drawReflection(x, y, rowingTile(&other), other.facesLeft);
}

static void drawJetty(void) {
    for (u16 part = 0; part < 2; part++)
        addSprite(part * 32 - camera, 128, SPRITE_SIZE(4, 3), TILE_ATTR(THINGS, FALSE, FALSE, FALSE) + JETTY_TILE + part * 12);
}

// The first sprites are in front.
static void drawSprites(void) {
    spriteCount = 0;
    const s16 x = pixel(you.x) - camera, y = pixel(you.y);
    if (y < pixel(other.y)) drawOther();
    drawBoat(x, y, rowingTile(&you), you.facesLeft);
    if (y >= pixel(other.y)) drawOther();
    drawJetty();
    drawRings();
    drawOtherReflection();
    drawReflection(x, y, rowingTile(&you), you.facesLeft);
    vdpSpriteCache[spriteCount - 1].link = 0;
    VDP_updateSprites(spriteCount, DMA_QUEUE);
}

// ---- Putting it together ----

static void setUp(void) {
    VDP_setEnable(FALSE);
    VDP_setScrollingMode(HSCROLL_LINE, VSCROLL_PLANE);
    VDP_loadTileData(artTiles, TILE_USER_INDEX, ART_TILE_COUNT, DMA);
    tick = IS_PAL_SYSTEM ? 6 : 5;
    you = (Boat){PIXELS(START_X), PIXELS(START_Y), 0, 0, GLIDE, FALSE};
    other = you;
    other.x += PIXELS(OTHER_START_LEAD);
    other.y -= PIXELS(8);
    clarity = FULL_CLARITY;
    splashVolume = SILENCE;
    PSG_setNoise(PSG_NOISE_TYPE_WHITE, PSG_NOISE_FREQ_CLOCK8);
    tuneInstruments();
    firstBankColumn = firstNearColumn = -MARGIN - PLANE_COLUMNS;
    drawBackground();
    followYou();
    mixSomeColours(COLOURS);
    VDP_setEnable(TRUE);
}

int main(bool hard) {
    setUp();
    SYS_doVBlankProcess();
    u32 lastFrame = vtimer;
    while (TRUE) {
        listenToThePad();
        moveBoat(&you, REEDS_SLOW && isInReeds(&you));
        leadTheWay();
        moveBoat(&other, FALSE);
        followYou();
        journey = clamp((pixel(you.x) - START_X) / ((LAKE_END - START_X) / JOURNEY), 0, JOURNEY);
        calmTheWater();
        makeWaterSounds();
        makeWaves();
        scrollEverything();
        mixSomeColours(5);
        drawSprites();
        SYS_doVBlankProcess();

        probeFrame++;
        probeX = pixel(you.x);
        probeY = pixel(you.y);
        probeClarity = clarity;
        probeCamera = camera;
        probeOtherX = pixel(other.x);
        probeOtherY = pixel(other.y);
        probeLateFrames += vtimer - lastFrame - 1;
        lastFrame = vtimer;
    }
}
