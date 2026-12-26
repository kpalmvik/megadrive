#include <genesis.h>
#include "resources.h"

// A drawn firework. The map says which tile goes where. For each frame, levels has 16 numbers that
// say how brightly each colour glows, and light says how much the burst lights up the town.
typedef struct {
    const u16 *map;
    const u8 *levels;
    const u8 *light;
    u16 frames;
    u8 width;
    u8 height;
    u8 centreRow;
    bool explodes;
} Shape;

#include "art.h"

typedef struct {
    const u8 *samples;
    u32 length;
    u8 channel;
    u8 priority;
} Sound;

typedef enum { WHISTLE, BOOM_BIG, BOOM_SMALL, CRACKLE, SPARKLER, OOH, CHEER, SOUND_COUNT, SILENT = SOUND_COUNT } SoundName;

// The console mixes three samples. Of two sounds on the same channel, the one with the higher
// priority wins: a boom may cut off a crackle, never the reverse.
static const Sound sounds[SOUND_COUNT] = {
    [WHISTLE] = {(const u8 *)soundWhistle, sizeof(soundWhistle), SOUND_PCM_CH1, 2},
    [BOOM_BIG] = {(const u8 *)soundBoomBig, sizeof(soundBoomBig), SOUND_PCM_CH2, 12},
    [BOOM_SMALL] = {(const u8 *)soundBoomSmall, sizeof(soundBoomSmall), SOUND_PCM_CH3, 10},
    [CRACKLE] = {(const u8 *)soundCrackle, sizeof(soundCrackle), SOUND_PCM_CH3, 4},
    [SPARKLER] = {(const u8 *)soundSparkler, sizeof(soundSparkler), SOUND_PCM_CH3, 5},
    [OOH] = {(const u8 *)soundOoh, sizeof(soundOoh), SOUND_PCM_CH1, 6},
    [CHEER] = {(const u8 *)soundCheer, sizeof(soundCheer), SOUND_PCM_CH1, 8},
};

// One firework. The frame is when it bursts, and its rocket leaves FLIGHT_FRAMES earlier.
// Column and row are the tile it bursts at. A twin is the same burst in another column.
typedef struct {
    u16 frame;
    u8 palette;
    u8 shape;
    u8 scheme;
    u8 column;
    u8 row;
    u8 sound;
    u8 twinColumn;
} Firework;

typedef struct {
    u16 frame;
    u8 sound;
} CrowdSound;

#include "show.h"

// ---- What the hardware is used for ----

_Static_assert(FIRST_TILE == TILE_USER_INDEX, "res/make_art.py must know where our tiles start");
#define PALETTE_SIZE 16
#define PALETTES 4

// Colours in the town's palette that change with the light. The rest are in res/town.py.
enum { SKY = 0, ROOFS_LEFT = 7, ROOFS_RIGHT = 8, WALLS = 9, SHOULDERS = 11, SMOKE = 12 };

#define PLANE_COLUMNS 64
#define ROWS 28
#define COLUMNS 40
#define HORIZON_ROW 17
#define CROWD_ROW 22
#define HORIZON_Y (HORIZON_ROW * 8)
#define CROWD_Y (CROWD_ROW * 8)
#define WATER_LINES (224 - HORIZON_Y)

// A burst in row 3 is mirrored in row 27, and so on. A true mirror would add up to 33, but then
// the crowd would hide most of it.
#define MIRROR_ROWS 29

// 80 sprites fit on the screen, but only 20 on a line, so everything here is counted out.
#define ROCKETS 8
#define EXTRA_ROCKETS 4
#define SPARKS 16
#define PUFFS 2

#define BIG_BURST 14 // tiles across. Big ones leave embers and smoke and make the crowd cheer.

#define RAFT_X 160
#define RAFT_Y 130
#define SHIP_X 166
#define TITLE_X 80
#define TITLE_Y 8

// Putting a burst's tiles in place is the heaviest work there is, so it's done in slices, one per
// frame, while the rocket is on its way.
#define ROWS_PER_SLICE 6
#define FRAMES_TO_PREPARE 12

// ---- Fireworks ----

typedef struct {
    const Shape *shape;
    s16 row;
    s16 columns[2];
    u16 count;
} Placement;

typedef struct {
    Placement placed;
    Placement next;
    u16 slicesDone;
    bool burntOut;
    bool lit;
    bool reserved;
    u16 scheme;
    u16 age;
} Shell;

typedef struct {
    bool flying;
    u16 age;
    s16 fromX;
    s16 toX;
    s16 toY;
    u8 palette;
} Rocket;

// Positions and speeds are in sixteenths of a pixel, so that slow things can move smoothly.
typedef struct {
    u16 life;
    s16 x;
    s16 y;
    s16 speedX;
    s16 speedY;
} Particle;

typedef struct {
    u16 delay;
    u8 sound;
} DelayedSound;

static u16 colours[PALETTES * PALETTE_SIZE];
static u16 burstPlane[ROWS * PLANE_COLUMNS];
static bool burstPlaneChanged;
static Shell shells[PALETTES];
static Rocket rockets[ROCKETS + EXTRA_ROCKETS];
static Particle sparks[SPARKS];
static Particle puffs[PUFFS];
static DelayedSound delayedSounds[8];
static u16 spriteCount;
static u16 popGlow;

// The show's clock, and what in the tables comes next.
static u16 clock;
static u16 nextLaunch;
static u16 nextPrepare;
static u16 nextBurst;
static u16 nextCrowdSound;

// Copies for the tests.
u16 probeClock;
u16 probeLateFrames;
u16 probeCutShort;
u16 probeUnprepared;
u16 probeClippedTiles;
u16 probeExtraBursts;
u16 probeExtraPops;
u16 probeLit;

static void playSound(u16 name) {
    const Sound *sound = &sounds[name];
    XGM2_playPCMEx(sound->samples, sound->length, sound->channel, sound->priority, FALSE, FALSE);
}

static void playSoundLater(u16 name, u16 delay) {
    for (u16 i = 0; i < 8; i++)
        if (!delayedSounds[i].delay) {
            delayedSounds[i].delay = delay;
            delayedSounds[i].sound = name;
            return;
        }
}

static void playDelayedSounds(void) {
    for (u16 i = 0; i < 8; i++)
        if (delayedSounds[i].delay && --delayedSounds[i].delay == 0) playSound(delayedSounds[i].sound);
}

// Light arrives before sound. Smaller bursts are further away, so they take longer.
static void playBurstSound(u16 name) {
    if (name == SILENT) return;
    if (name == SPARKLER) playSound(name);
    else playSoundLater(name, name == BOOM_BIG ? 13 : 24);
}

#define paletteBits(tile) ((tile) & TILE_ATTR_PALETTE_MASK)

// These two loops handle hundreds of tiles in a frame, so they are written for speed.
// The plane is a loop, so what is left of the picture is also far to the right of it.
static void placeTiles(u16 *planeRow, const u16 *tile, u16 width, u16 column, u16 attributes) {
    const u16 own = paletteBits(attributes);
    for (u16 left = width; left; left--, column++) {
        const u16 entry = *tile++;
        if (!entry) continue;
        u16 *place = &planeRow[column & (PLANE_COLUMNS - 1)];
        const u16 owner = paletteBits(*place);
        if (owner && owner != own && !shells[owner >> TILE_ATTR_PALETTE_SFT].burntOut) probeClippedTiles++;
        else *place = (entry + FIRST_TILE) ^ attributes;
    }
}

static void removeTiles(u16 *planeRow, const u16 *tile, u16 width, u16 column, u16 attributes) {
    const u16 own = paletteBits(attributes);
    for (u16 left = width; left; left--, column++) {
        if (!*tile++) continue;
        u16 *place = &planeRow[column & (PLANE_COLUMNS - 1)];
        if (paletteBits(*place) == own) *place = 0;
    }
}

// Writes or removes some rows of a burst. Below the horizon, the same tiles are upside down.
static void setSlice(const Placement *burst, u16 palette, s16 column, u16 firstRow, bool visible) {
    const u16 width = burst->shape->width;
    const u16 lastRow = min(firstRow + ROWS_PER_SLICE, burst->shape->height);
    const u16 attributes = TILE_ATTR(palette, FALSE, FALSE, FALSE);
    void (*const change)(u16 *, const u16 *, u16, u16, u16) = visible ? placeTiles : removeTiles;
    for (u16 y = firstRow; y < lastRow; y++) {
        const u16 *tiles = &burst->shape->map[y * width];
        const s16 row = burst->row + y;
        const s16 mirrorRow = MIRROR_ROWS - row;
        if (row >= 0 && row < HORIZON_ROW) change(&burstPlane[row * PLANE_COLUMNS], tiles, width, column, attributes);
        if (mirrorRow >= HORIZON_ROW && mirrorRow < ROWS)
            change(&burstPlane[mirrorRow * PLANE_COLUMNS], tiles, width, column, attributes | TILE_ATTR_VFLIP_MASK);
    }
    burstPlaneChanged = TRUE;
}

static void doNextSlice(u16 palette) {
    Shell *shell = &shells[palette];
    const bool removing = shell->burntOut;
    const Placement *burst = removing ? &shell->placed : &shell->next;
    const u16 slices = (burst->shape->height + ROWS_PER_SLICE - 1) / ROWS_PER_SLICE;
    setSlice(burst, palette, burst->columns[shell->slicesDone / slices], shell->slicesDone % slices * ROWS_PER_SLICE, !removing);
    if (++shell->slicesDone < slices * burst->count) return;
    shell->slicesDone = 0;
    if (removing) {
        shell->burntOut = FALSE;
    } else {
        shell->placed = shell->next;
        shell->next.count = 0;
    }
}

// Bursts that are about to go off come first. Otherwise, clear away one that has burnt out.
static void moveTiles(void) {
    for (u16 palette = PAL1; palette <= PAL3; palette++)
        if (shells[palette].next.count) return doNextSlice(palette);
    for (u16 palette = PAL1; palette <= PAL3; palette++)
        if (shells[palette].burntOut) return doNextSlice(palette);
}

static void burnOut(Shell *shell) {
    shell->lit = FALSE;
    shell->burntOut = TRUE;
    shell->slicesDone = 0;
}

static void prepareBurst(const Firework *firework) {
    Shell *shell = &shells[firework->palette];
    if (shell->lit) {
        probeCutShort++;
        burnOut(shell);
    }
    const Shape *shape = &shapes[firework->shape];
    shell->scheme = firework->scheme;
    shell->next.shape = shape;
    shell->next.row = firework->row - shape->centreRow;
    shell->next.columns[0] = firework->column - shape->width / 2;
    shell->next.columns[1] = firework->twinColumn - shape->width / 2;
    shell->next.count = firework->twinColumn ? 2 : 1;
}

static void lightFuse(u16 palette) {
    Shell *shell = &shells[palette];
    if (shell->next.count) probeUnprepared++;
    shell->lit = TRUE;
    shell->reserved = FALSE;
    shell->age = 0;
}

static void launchRocket(Rocket *rocket, s16 fromX, s16 toX, s16 toY) {
    rocket->flying = TRUE;
    rocket->age = 0;
    rocket->fromX = fromX;
    rocket->toX = toX;
    rocket->toY = toY;
    rocket->palette = PAL0;
    playSound(WHISTLE);
}

static Rocket *freeRocket(Rocket *first, u16 count) {
    for (Rocket *rocket = first; rocket < first + count; rocket++)
        if (!rocket->flying) return rocket;
    return NULL;
}

static void launchFromRaft(Rocket *rocket, u16 column, u16 row) {
    const s16 toX = column * 8;
    if (rocket) launchRocket(rocket, RAFT_X + (toX - RAFT_X) / 2, toX, row * 8 + 4);
}

static void launchFor(const Firework *firework) {
    if (firework->shape == TITLE_A) {
        launchRocket(rockets, SHIP_X, TITLE_X + PEN_X[0], TITLE_Y + PEN_Y[0]);
        return;
    }
    // Fountains start from the raft, and smoke is just there.
    const bool rises = shapes[firework->shape].explodes && firework->shape != FOUNTAIN;
    if (!rises) return;
    launchFromRaft(freeRocket(rockets, ROCKETS), firework->column, firework->row);
    if (firework->twinColumn) launchFromRaft(freeRocket(rockets, ROCKETS), firework->twinColumn, firework->row);
}

static void followTheShow(void) {
    // The same luck in every lap makes every lap the same, which can be tested.
    if (clock == 0) setRandomSeed(1);
    if (nextLaunch < FIREWORKS && clock + FLIGHT_FRAMES >= show[nextLaunch].frame) launchFor(&show[nextLaunch++]);
    while (nextPrepare < FIREWORKS && clock + FRAMES_TO_PREPARE >= show[nextPrepare].frame) prepareBurst(&show[nextPrepare++]);
    while (nextBurst < FIREWORKS && clock >= show[nextBurst].frame) {
        const Firework *firework = &show[nextBurst++];
        lightFuse(firework->palette);
        playBurstSound(firework->sound);
    }
    if (nextCrowdSound < CROWD_SOUNDS && clock >= crowdSounds[nextCrowdSound].frame) playSound(crowdSounds[nextCrowdSound++].sound);
    if (++clock == SHOW_FRAMES) clock = nextLaunch = nextPrepare = nextBurst = nextCrowdSound = 0;
}

// ---- The extra rocket ----

static void addParticle(Particle *first, u16 count, u16 life, s16 x, s16 y, s16 speedX, s16 speedY) {
    for (Particle *particle = first; particle < first + count; particle++)
        if (!particle->life) {
            *particle = (Particle){life, x << 4, y << 4, speedX, speedY};
            return;
        }
}

// Whether the show can do without this palette for as long as a small burst takes.
static bool isPaletteFree(u16 palette) {
    const u16 until = clock + shapes[POMPOM].frames + 3 * FRAMES_TO_PREPARE;
    if (shells[palette].lit || shells[palette].reserved || shells[palette].next.count || until >= SHOW_FRAMES) return FALSE;
    for (const Firework *firework = &show[nextBurst]; firework < &show[FIREWORKS] && firework->frame < until; firework++)
        if (firework->palette == palette) return FALSE;
    return TRUE;
}

static void prepareExtraBurst(Rocket *rocket) {
    for (u16 palette = PAL1; palette <= PAL3; palette++)
        if (isPaletteFree(palette)) {
            const Firework extra = {.palette = palette, .shape = POMPOM, .scheme = random() % GREY, .column = rocket->toX / 8, .row = rocket->toY / 8};
            prepareBurst(&extra);
            shells[palette].reserved = TRUE;
            rocket->palette = palette;
            return;
        }
}

// When the show needs all the palettes, the rocket still goes off, as a handful of sprites.
static void pop(const Rocket *rocket) {
    static const s8 directions[8][2] = {{26, 0}, {18, -18}, {0, -26}, {-18, -18}, {-26, 0}, {-18, 14}, {0, 20}, {18, 14}};
    for (u16 i = 0; i < 8; i++) addParticle(sparks, SPARKS, 38, rocket->toX, rocket->toY, directions[i][0], directions[i][1]);
    popGlow = 9;
}

static void finishExtraRocket(const Rocket *rocket) {
    playBurstSound(BOOM_SMALL);
    if (rocket->palette) {
        lightFuse(rocket->palette);
        probeExtraBursts++;
    } else {
        pop(rocket);
        probeExtraPops++;
    }
}

static void listenForButton(void) {
    static u16 previous;
    const u16 buttons = JOY_readJoypad(JOY_1) & (BUTTON_ALL ^ BUTTON_DIR);
    const u16 pressed = buttons & ~previous;
    previous = buttons;
    if (pressed) launchFromRaft(freeRocket(&rockets[ROCKETS], EXTRA_ROCKETS), 7 + random() % 26, 5 + random() % 4);
}

static void flyRockets(void) {
    for (u16 i = 0; i < ROCKETS + EXTRA_ROCKETS; i++) {
        Rocket *rocket = &rockets[i];
        if (!rocket->flying) continue;
        const bool isExtra = i >= ROCKETS;
        rocket->age++;
        if (isExtra && rocket->age == FLIGHT_FRAMES - FRAMES_TO_PREPARE) prepareExtraBurst(rocket);
        if (rocket->age == FLIGHT_FRAMES) {
            rocket->flying = FALSE;
            if (isExtra) finishExtraRocket(rocket);
        }
    }
}

// ---- Light ----

// The whole trick. Nothing moves and no pixel is redrawn. Every pixel's colour number says when a
// spark passes it, so giving 15 colours new values makes thousands of pixels fly outwards.
// Pixels that aren't lit must have exactly the sky's colour, or the burst's tiles show.
static void lightShells(void) {
    const u16 sky = colours[SKY];
    for (u16 palette = PAL1; palette <= PAL3; palette++) {
        Shell *shell = &shells[palette];
        u16 *colour = &colours[palette * PALETTE_SIZE];
        if (shell->lit) {
            const u8 *level = &shell->placed.shape->levels[shell->age * PALETTE_SIZE];
            const u16 *glow = glowColours[shell->scheme];
            for (u16 i = 0; i < PALETTE_SIZE; i++, level++) *colour++ = *level ? glow[*level] : sky;
            if (++shell->age == shell->placed.shape->frames) burnOut(shell);
        } else {
            for (u16 i = 0; i < PALETTE_SIZE; i++) *colour++ = sky;
        }
    }
}

typedef struct {
    u16 level;
    u16 scheme;
} Light;

static inline void keepStrongest(Light *light, s16 level, u16 scheme) {
    if (level > (s16)light->level) {
        light->level = level;
        light->scheme = scheme;
    }
}

// The brightest burst decides the colour of everything it shines on. Each side of the harbour
// gets less of the light from the other side.
static void lightTown(void) {
    Light overall = {0, 0}, left = {0, 0}, right = {0, 0};
    for (const Shell *shell = &shells[PAL1]; shell <= &shells[PAL3]; shell++) {
        if (!shell->lit) continue;
        const s16 level = shell->placed.shape->light[shell->age];
        const s16 offCentre = shell->placed.count > 1 ? 0 : (shell->placed.columns[0] + shell->placed.shape->width / 2 - COLUMNS / 2) / 3;
        keepStrongest(&overall, level, shell->scheme);
        keepStrongest(&left, offCentre > 0 ? level - offCentre : level, shell->scheme);
        keepStrongest(&right, offCentre < 0 ? level + offCentre : level, shell->scheme);
    }
    if (popGlow) keepStrongest(&overall, --popGlow, GOLD);
    colours[SKY] = skyGlowLight[overall.scheme][overall.level];
    colours[ROOFS_LEFT] = roofsLight[left.scheme][left.level];
    colours[ROOFS_RIGHT] = roofsLight[right.scheme][right.level];
    colours[WALLS] = wallsLight[overall.scheme][overall.level];
    colours[SHOULDERS] = shouldersLight[overall.scheme][overall.level];
    colours[SMOKE] = smokeLight[overall.scheme][overall.level];
}

// ---- Water ----

// The console can push every line of the picture sideways by its own distance. The ripple is
// drawn up in advance, so a frame of it is only a copy straight from the cartridge.
static void rippleWater(void) {
    static u16 phase;
    phase = (phase + 1) % (RIPPLE_PHASES * 2);
    const u16 *shifts = &RIPPLE[(phase / 2) * WATER_LINES * 2];
    DMA_queueDma(DMA_VRAM, (void *)shifts, VDP_HSCROLL_TABLE + HORIZON_Y * 4, WATER_LINES * 2, 2);
}

// The other sound chip, the PSG, makes noise without using a sample channel. Volume is 0-15, where
// 15 is silent. Two cycles of different length keep the waves from sounding like a machine.
static void lapWater(void) {
    static const u8 swells[2][8] = {{3, 2, 1, 0, 0, 1, 2, 3}, {2, 1, 0, 0, 1, 1, 2, 2}};
    static u16 frame;
    if (++frame % 8) return;
    const u16 volume = 10 + swells[0][(frame >> 4) % 8] + swells[1][(frame >> 3) % 7];
    PSG_setEnvelope(3, volume > 15 ? 15 : volume);
}

// ---- Sprites ----

static void addSprite(s16 x, s16 y, u8 size, u16 attributes) {
    VDPSprite *sprite = &vdpSpriteCache[spriteCount++];
    sprite->x = x + 0x80;
    sprite->y = y + 0x80;
    sprite->size = size;
    sprite->link = spriteCount;
    sprite->attribut = attributes + FIRST_TILE;
}

// In shadow mode, a sprite without priority is dimmed like the water behind it.
static void addReflection(s16 x, s16 y, u16 height, u8 size, u16 attributes) {
    const s16 mirrored = MIRROR_ROWS * 8 + 8 - y - height;
    if (mirrored >= HORIZON_Y && mirrored + height <= CROWD_Y)
        addSprite(x, mirrored, size, (attributes & ~TILE_ATTR_PRIORITY_MASK) | TILE_ATTR_VFLIP_MASK);
}

static void drawShip(void) {
    addSprite(SHIP_X - 10, HORIZON_Y - 15, SPRITE_SIZE(3, 2), TILE_ATTR(PAL0, TRUE, FALSE, FALSE) + SHIP_TILE);
    addSprite(SHIP_X - 10, HORIZON_Y + 1, SPRITE_SIZE(3, 2), TILE_ATTR(PAL0, FALSE, TRUE, FALSE) + SHIP_TILE);
}

static void drawRockets(void) {
    static const u16 trails[] = {TRAIL_A_TILE, TRAIL_B_TILE, TRAIL_C_TILE};
    for (const Rocket *rocket = rockets; rocket < &rockets[ROCKETS + EXTRA_ROCKETS]; rocket++) {
        // The rocket burns out just before it bursts, so there's a moment of darkness.
        if (!rocket->flying || rocket->age >= FLIGHT_FRAMES - 7) continue;
        const s16 climb = CLIMB[rocket->age];
        const s16 x = rocket->fromX + (((rocket->toX - rocket->fromX) * climb) >> 8) - 4;
        const s16 y = RAFT_Y - (((RAFT_Y - rocket->toY) * climb) >> 8) - 4;
        // The trail gets shorter as the rocket slows down.
        const u16 trailTiles = rocket->age < 34 ? 4 : rocket->age < 40 ? 3 : rocket->age < 46 ? 2 : 1;
        addSprite(x, y, SPRITE_SIZE(1, 1), TILE_ATTR(PAL0, FALSE, FALSE, FALSE) + ROCKET_TILE);
        addSprite(x, y + 6, SPRITE_SIZE(1, trailTiles), TILE_ATTR(PAL0, FALSE, FALSE, FALSE) + trails[(rocket->age / 2) % 3]);
        addReflection(x, y, 8, SPRITE_SIZE(1, 1), TILE_ATTR(PAL0, FALSE, FALSE, FALSE) + ROCKET_REFLECTION_TILE);
    }
}

static void drawPen(void) {
    const Shell *title = &shells[PAL1];
    if (!title->lit || title->placed.shape != &shapes[TITLE_A] || title->age >= PEN_FRAMES) return;
    const s16 x = TITLE_X + PEN_X[title->age], y = TITLE_Y + PEN_Y[title->age];
    addSprite(x - 7, y - 7, SPRITE_SIZE(2, 2), TILE_ATTR(PAL0, FALSE, FALSE, title->age & 4) + (title->age & 2 ? SPARKLER_A_TILE : SPARKLER_B_TILE));
    if (title->age % 4 == 0) addParticle(sparks, SPARKS, 34, x, y, (s16)(random() % 24) - 12, (s16)(random() % 16) - 14);
}

static void shedEmbersAndSmoke(void) {
    for (const Shell *shell = &shells[PAL1]; shell <= &shells[PAL3]; shell++) {
        const Placement *burst = &shell->placed;
        if (!shell->lit || !burst->shape->explodes || burst->shape->width < BIG_BURST) continue;
        const s16 x = (burst->columns[shell->age & 1 && burst->count > 1] + burst->shape->width / 2) * 8;
        const s16 y = (burst->row + burst->shape->centreRow) * 8;
        const bool cooling = shell->age >= 45 && shell->age < 90;
        if (cooling && shell->age % 9 == 0) addParticle(sparks, SPARKS, 60, x + (s16)(random() % 88) - 44, y + (s16)(random() % 40) - 8, 3, 4);
        if (shell->age == 40 && burst->shape != &shapes[FOUNTAIN]) addParticle(puffs, PUFFS, 230, x, y, 3, -1);
    }
}

static void drawSparks(void) {
    for (Particle *spark = sparks; spark < &sparks[SPARKS]; spark++) {
        if (!spark->life) continue;
        spark->life--;
        spark->x += spark->speedX;
        spark->y += spark->speedY;
        if (spark->life & 1) spark->speedY++;
        const s16 y = spark->y >> 4;
        if (y >= HORIZON_Y - 4) spark->life = 0;
        const u16 tile = spark->life > 26 ? SPARK_HOT_TILE : spark->life > 12 ? SPARK_WARM_TILE : SPARK_COOL_TILE;
        addSprite((spark->x >> 4) - 4, y - 4, SPRITE_SIZE(1, 1), TILE_ATTR(PAL0, FALSE, FALSE, FALSE) + tile);
    }
}

// Smoke hardly shows in the dark. But its colour is one that the bursts light up.
static void drawPuffs(void) {
    for (Particle *puff = puffs; puff < &puffs[PUFFS]; puff++) {
        if (!puff->life) continue;
        puff->life--;
        puff->x += puff->speedX;
        if (puff->life & 1) puff->y += puff->speedY;
        const u16 tile = puff->life > 200 || puff->life < 50 ? FADING_PUFF_TILE : puff->life > 130 ? THICK_PUFF_TILE : THIN_PUFF_TILE;
        const s16 x = puff->x >> 4, y = (puff->y >> 4) - 16;
        addSprite(x - 24, y, SPRITE_SIZE(3, 4), TILE_ATTR(PAL0, FALSE, FALSE, FALSE) + tile);
        addSprite(x, y, SPRITE_SIZE(3, 4), TILE_ATTR(PAL0, FALSE, FALSE, TRUE) + tile);
    }
}

// For a few frames, a new burst dazzles. Colour 14 in the last palette is an order to the video chip:
// brighten what is behind this pixel.
static void drawHalos(void) {
    for (const Shell *shell = &shells[PAL1]; shell <= &shells[PAL3]; shell++) {
        const Placement *burst = &shell->placed;
        if (!shell->lit || !burst->shape->explodes || shell->age >= 7) continue;
        const bool large = shell->age < 4 && burst->shape->width >= BIG_BURST;
        const u16 tile = large ? HALO_TILE : SMALL_HALO_TILE;
        const s16 size = large ? 32 : 24;
        const s16 y = (burst->row + burst->shape->centreRow) * 8 + 2;
        for (u16 i = 0; i < burst->count; i++) {
            const s16 x = (burst->columns[i] + burst->shape->width / 2) * 8;
            for (u16 corner = 0; corner < 4; corner++) {
                const bool right = corner & 1, low = corner >> 1;
                addSprite(right ? x : x - size, low ? y : y - size, SPRITE_SIZE(size / 8, size / 8), TILE_ATTR(PAL3, FALSE, low, right) + tile);
            }
        }
    }
}

// The first sprites are in front, and they are also the last to disappear if a line gets too full.
static void drawSprites(void) {
    spriteCount = 0;
    drawRockets();
    drawPen();
    drawSparks();
    drawShip();
    drawHalos();
    drawPuffs();
    vdpSpriteCache[spriteCount - 1].link = 0;
    VDP_updateSprites(spriteCount, DMA_QUEUE);
}

// ---- The crowd ----

static void showCrowd(const u16 *map, u16 firstColumn, u16 columns) {
    for (u16 row = 0; row < ROWS - CROWD_ROW; row++) {
        const u16 *source = &map[row * COLUMNS + firstColumn];
        const u16 target = VDP_WINDOW + ((CROWD_ROW + row) * PLANE_COLUMNS + firstColumn) * 2;
        DMA_queueDma(DMA_VRAM, (void *)source, target, columns, 2);
    }
}

// The crowd is drawn twice, with arms down and up. Each third of it reacts in its own time.
static void moveCrowd(void) {
    static const u8 thirds[4] = {0, 14, 27, COLUMNS};
    static u8 armsUp[3];
    static u8 delay[3];
    for (const Shell *shell = &shells[PAL1]; shell <= &shells[PAL3]; shell++)
        if (shell->lit && shell->age == 12 && shell->placed.shape->explodes && shell->placed.shape->width >= BIG_BURST)
            for (u16 i = 0; i < 3; i++)
                if (!armsUp[i] && !delay[i]) delay[i] = 1 + random() % 30;

    for (u16 i = 0; i < 3; i++) {
        const u16 columns = thirds[i + 1] - thirds[i];
        if (delay[i] && --delay[i] == 0) {
            armsUp[i] = 40 + random() % 50;
            showCrowd(CHEERING_CROWD_MAP, thirds[i], columns);
        } else if (armsUp[i] && --armsUp[i] == 0) {
            showCrowd(CROWD_MAP, thirds[i], columns);
        }
    }
}

// ---- Putting it together ----

static void paintHarbour(void) {
    // A tile with priority is drawn at full brightness, and so is everything behind it.
    // Where neither plane has priority, the console halves the brightness: the water.
    for (u16 row = 0; row < CROWD_ROW; row++)
        for (u16 column = 0; column < PLANE_COLUMNS; column++) {
            const u16 attributes = TILE_ATTR(PAL0, row < HORIZON_ROW, FALSE, FALSE) + FIRST_TILE;
            VDP_setTileMapXY(BG_A, attributes + TOWN_MAP[row * PLANE_COLUMNS + column], column, row);
        }
    // The window is a part of the picture that doesn't scroll, so the crowd doesn't ripple.
    VDP_setWindowOnBottom(ROWS - CROWD_ROW);
    showCrowd(CROWD_MAP, 0, COLUMNS);
}

static void setUp(void) {
    VDP_setEnable(FALSE);
    VDP_setHilightShadow(TRUE);
    VDP_setScrollingMode(HSCROLL_LINE, VSCROLL_PLANE);
    VDP_loadTileData(artTiles, FIRST_TILE, ART_TILE_COUNT, DMA);
    paintHarbour();
    memcpy(colours, TOWN_COLOURS, sizeof(TOWN_COLOURS));
    // Loading the sound driver takes several frames, so do it before the show.
    XGM2_loadDriver(TRUE);
    PSG_setNoise(PSG_NOISE_TYPE_WHITE, PSG_NOISE_FREQ_CLOCK8);
    VDP_setEnable(TRUE);
}

static void sendPicture(void) {
    PAL_setColors(0, colours, PALETTES * PALETTE_SIZE, DMA_QUEUE);
    if (burstPlaneChanged) DMA_queueDma(DMA_VRAM, burstPlane, VDP_BG_B, ROWS * PLANE_COLUMNS, 2);
    burstPlaneChanged = FALSE;
}

int main(bool hard) {
    setUp();
    u32 lastFrame = vtimer;
    while (TRUE) {
        listenForButton();
        followTheShow();
        flyRockets();
        moveTiles();
        shedEmbersAndSmoke();
        moveCrowd();
        playDelayedSounds();
        lightTown();
        lightShells();
        rippleWater();
        lapWater();
        drawSprites();
        sendPicture();
        SYS_doVBlankProcess();

        probeClock = clock;
        probeLit = shells[PAL1].lit | shells[PAL2].lit << 1 | shells[PAL3].lit << 2;
        probeLateFrames += vtimer - lastFrame - 1;
        lastFrame = vtimer;
    }
}
