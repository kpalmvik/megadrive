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
} Shape;

#include "art.h"

typedef struct {
    const u8 *samples;
    u32 length;
    u8 channel;
    u8 priority;
} Sound;

typedef enum { WHISTLE, BOOM_BIG, BOOM_SMALL, CRACKLE, OOH, CHEER, SOUND_COUNT } SoundName;

// The console mixes three samples. Of two sounds on the same channel, the one with the higher
// priority wins: a boom may cut off a crackle, never the reverse.
static const Sound sounds[SOUND_COUNT] = {
    [WHISTLE] = {(const u8 *)soundWhistle, sizeof(soundWhistle), SOUND_PCM_CH1, 2},
    [BOOM_BIG] = {(const u8 *)soundBoomBig, sizeof(soundBoomBig), SOUND_PCM_CH2, 12},
    [BOOM_SMALL] = {(const u8 *)soundBoomSmall, sizeof(soundBoomSmall), SOUND_PCM_CH3, 10},
    [CRACKLE] = {(const u8 *)soundCrackle, sizeof(soundCrackle), SOUND_PCM_CH3, 4},
    [OOH] = {(const u8 *)soundOoh, sizeof(soundOoh), SOUND_PCM_CH1, 6},
    [CHEER] = {(const u8 *)soundCheer, sizeof(soundCheer), SOUND_PCM_CH1, 8},
};

// One firework. The frame is when it bursts, and its rocket leaves FLIGHT_FRAMES earlier.
// Column and row are the tile it bursts at.
typedef struct {
    u16 frame;
    u8 palette;
    u8 shape;
    u8 scheme;
    u8 column;
    u8 row;
    u8 sound;
} Firework;

#include "show.h"

// ---- What the hardware is used for ----

#define FIRST_TILE TILE_USER_INDEX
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

#define ROCKETS 8
#define RAFT_X 160
#define RAFT_Y 130

// Get the tiles in place a few frames early, one burst per frame.
#define FRAMES_TO_PREPARE 5

// ---- Fireworks ----

typedef struct {
    const Shape *shape;
    u8 scheme;
    u8 column;
    u8 row;
    bool lit;
    u16 age;
} Shell;

typedef struct {
    bool flying;
    u16 age;
    s16 fromX;
    s16 toX;
    s16 toY;
} Rocket;

typedef struct {
    u16 delay;
    u8 sound;
} DelayedSound;

static u16 colours[PALETTES * PALETTE_SIZE];
static u16 burstPlane[ROWS * PLANE_COLUMNS];
static bool burstPlaneChanged;
static Shell shells[PALETTES];
static Rocket rockets[ROCKETS];
static DelayedSound delayedSounds[8];
static u16 spriteCount;

// The show's clock, and the next firework to launch, to prepare and to light.
static u16 clock;
static u16 nextLaunch;
static u16 nextPrepare;
static u16 nextBurst;

// Copies for the tests.
u16 probeClock;
u16 probeLateFrames;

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
    playSoundLater(name, name == BOOM_BIG ? 13 : 24);
}

// Writes or removes a burst's tiles. Below the horizon, the same tiles are upside down.
// Tiles that belong to another burst are left alone.
static void setBurstTiles(const Shell *shell, u16 palette, bool visible) {
    const Shape *shape = shell->shape;
    const u16 attributes = TILE_ATTR(palette, FALSE, FALSE, FALSE) + FIRST_TILE;
    const u16 *tile = shape->map;
    for (u16 y = 0; y < shape->height; y++) {
        const u16 row = shell->row + y;
        const u16 mirrorRow = MIRROR_ROWS - row;
        u16 *sky = &burstPlane[row * PLANE_COLUMNS + shell->column];
        u16 *water = &burstPlane[mirrorRow * PLANE_COLUMNS + shell->column];
        const bool inSky = row < HORIZON_ROW;
        const bool inWater = mirrorRow >= HORIZON_ROW && mirrorRow < ROWS;
        for (u16 x = 0; x < shape->width; x++, tile++, sky++, water++) {
            if (!*tile) continue;
            if (visible) {
                if (inSky) *sky = attributes + *tile;
                if (inWater) *water = (attributes + *tile) ^ TILE_ATTR_VFLIP_MASK;
            } else {
                if (inSky && (*sky & TILE_ATTR_PALETTE_MASK) == (attributes & TILE_ATTR_PALETTE_MASK)) *sky = 0;
                if (inWater && (*water & TILE_ATTR_PALETTE_MASK) == (attributes & TILE_ATTR_PALETTE_MASK)) *water = 0;
            }
        }
    }
    burstPlaneChanged = TRUE;
}

static void prepareBurst(const Firework *firework) {
    Shell *shell = &shells[firework->palette];
    if (shell->shape) setBurstTiles(shell, firework->palette, FALSE);
    shell->shape = &shapes[firework->shape];
    shell->scheme = firework->scheme;
    shell->column = firework->column - shell->shape->width / 2;
    shell->row = firework->row - shell->shape->centreRow;
    shell->lit = FALSE;
    setBurstTiles(shell, firework->palette, TRUE);
}

static void launchRocket(s16 toX, s16 toY) {
    for (Rocket *rocket = rockets; rocket < &rockets[ROCKETS]; rocket++)
        if (!rocket->flying) {
            rocket->flying = TRUE;
            rocket->age = 0;
            rocket->fromX = RAFT_X + (toX - RAFT_X) / 4;
            rocket->toX = toX;
            rocket->toY = toY;
            playSound(WHISTLE);
            return;
        }
}

// The fountains start from the raft, so they need no rocket.
static bool risesByRocket(const Firework *firework) {
    return firework->row < HORIZON_ROW - 2;
}

static void followTheShow(void) {
    if (nextLaunch < FIREWORKS && clock + FLIGHT_FRAMES >= show[nextLaunch].frame) {
        const Firework *firework = &show[nextLaunch++];
        if (risesByRocket(firework)) launchRocket(firework->column * 8, firework->row * 8 + 4);
    }
    if (nextPrepare < FIREWORKS && clock + FRAMES_TO_PREPARE >= show[nextPrepare].frame) prepareBurst(&show[nextPrepare++]);
    while (nextBurst < FIREWORKS && clock >= show[nextBurst].frame) {
        const Firework *firework = &show[nextBurst++];
        shells[firework->palette].lit = TRUE;
        shells[firework->palette].age = 0;
        playBurstSound(firework->sound);
    }
    if (++clock == SHOW_FRAMES) clock = nextLaunch = nextPrepare = nextBurst = 0;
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
            const u8 *level = &shell->shape->levels[shell->age * PALETTE_SIZE];
            const u16 *glow = glowColours[shell->scheme];
            for (u16 i = 0; i < PALETTE_SIZE; i++, level++) *colour++ = *level ? glow[*level] : sky;
            if (++shell->age == shell->shape->frames) shell->lit = FALSE;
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
        const s16 level = shell->shape->light[shell->age];
        const s16 offCentre = (shell->column + shell->shape->width / 2 - COLUMNS / 2) / 3;
        keepStrongest(&overall, level, shell->scheme);
        keepStrongest(&left, offCentre > 0 ? level - offCentre : level, shell->scheme);
        keepStrongest(&right, offCentre < 0 ? level + offCentre : level, shell->scheme);
    }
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
    addSprite(RAFT_X - 4, HORIZON_Y - 15, SPRITE_SIZE(3, 2), TILE_ATTR(PAL0, TRUE, FALSE, FALSE) + SHIP_TILE);
    addSprite(RAFT_X - 4, HORIZON_Y + 1, SPRITE_SIZE(3, 2), TILE_ATTR(PAL0, FALSE, TRUE, FALSE) + SHIP_TILE);
}

static void flyRockets(void) {
    static const u16 trails[] = {TRAIL_A_TILE, TRAIL_B_TILE, TRAIL_C_TILE};
    for (Rocket *rocket = rockets; rocket < &rockets[ROCKETS]; rocket++) {
        if (!rocket->flying) continue;
        const u16 climb = CLIMB[rocket->age];
        const s16 x = rocket->fromX + (((rocket->toX - rocket->fromX) * (s16)climb) >> 8) - 4;
        const s16 y = RAFT_Y - (((RAFT_Y - rocket->toY) * (s16)climb) >> 8) - 4;
        // The rocket burns out just before it bursts, so there's a moment of darkness.
        if (rocket->age < FLIGHT_FRAMES - 7) {
            const u16 trail = trails[(rocket->age / 2) % 3];
            // The trail gets shorter as the rocket slows down.
            const u16 trailTiles = rocket->age < 34 ? 4 : rocket->age < 40 ? 3 : rocket->age < 46 ? 2 : 1;
            addSprite(x, y, SPRITE_SIZE(1, 1), TILE_ATTR(PAL0, FALSE, FALSE, FALSE) + ROCKET_TILE);
            addSprite(x, y + 6, SPRITE_SIZE(1, trailTiles), TILE_ATTR(PAL0, FALSE, FALSE, FALSE) + trail);
            addReflection(x, y, 8, SPRITE_SIZE(1, 1), TILE_ATTR(PAL0, FALSE, FALSE, FALSE) + ROCKET_REFLECTION_TILE);
        }
        if (++rocket->age == FLIGHT_FRAMES) rocket->flying = FALSE;
    }
}

// For a few frames, a new burst dazzles. Colour 14 in the last palette is an order to the video chip:
// brighten what is behind this pixel.
static void drawHalos(void) {
    for (const Shell *shell = &shells[PAL1]; shell <= &shells[PAL3]; shell++) {
        if (!shell->lit || shell->age >= 7) continue;
        const u16 tile = shell->age < 4 ? HALO_TILE : SMALL_HALO_TILE;
        const s16 x = (shell->column + shell->shape->width / 2) * 8;
        const s16 y = (shell->row + shell->shape->centreRow) * 8 + 2;
        for (u16 corner = 0; corner < 4; corner++) {
            const bool right = corner & 1, low = corner >> 1;
            addSprite(right ? x : x - 32, low ? y : y - 32, SPRITE_SIZE(4, 4), TILE_ATTR(PAL3, FALSE, low, right) + tile);
        }
    }
}

static void drawSprites(void) {
    spriteCount = 0;
    drawHalos();
    flyRockets();
    drawShip();
    vdpSpriteCache[spriteCount - 1].link = 0;
    VDP_updateSprites(spriteCount, DMA_QUEUE);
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
    for (u16 row = CROWD_ROW; row < ROWS; row++)
        for (u16 column = 0; column < COLUMNS; column++) {
            const u16 tile = CROWD_MAP[(row - CROWD_ROW) * COLUMNS + column];
            VDP_setTileMapXY(WINDOW, FIRST_TILE + tile, column, row);
        }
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
        followTheShow();
        playDelayedSounds();
        lightTown();
        lightShells();
        rippleWater();
        lapWater();
        drawSprites();
        sendPicture();
        SYS_doVBlankProcess();

        probeClock = clock;
        probeLateFrames += vtimer - lastFrame - 1;
        lastFrame = vtimer;
    }
}
