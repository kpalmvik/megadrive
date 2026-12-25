// MONDRAVA, annotated.
//
// The console has two processors. This file runs on the main one, a 68000.
// The music plays on the other, a Z80, using a sound program from SGDK.
// The picture is drawn by a separate video chip, the VDP. We never draw pixels
// ourselves: we tell the VDP which 8x8 tiles exist and where to show them.
//
// The comments explain the console. The names explain the game.

#include <genesis.h>
#include "resources.h"
#include "letters.h"

// Pixel positions start in the top left corner, and y grows downwards.
#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 224
#define BLOCK_SIZE 8
#define RIGHTMOST_X (SCREEN_WIDTH - BLOCK_SIZE)
#define PLAYER_START_Y 200
#define PLAYER_HIGHEST_Y (SCREEN_HEIGHT / 2)
#define JUST_ABOVE_SCREEN (-BLOCK_SIZE)

// The game moves once per frame, so speeds are in pixels per frame and times are
// counted in frames. European consoles only show 50 frames per second, and the
// whole game runs slower there.
#define FRAMES_PER_SECOND 60
#define PLAYER_SPEED 2
#define PLAYER_BOOST_SPEED 4
#define PLAYER_CLIMB_SPEED 1
#define FALL_SPEED 2

#define BOOST_SECONDS 1
#define BOOST_REFILL_SECONDS 10
#define BOOST_REFILL_PER_FRAME 1
#define BOOST_FULL (BOOST_REFILL_SECONDS * FRAMES_PER_SECOND * BOOST_REFILL_PER_FRAME)
#define BOOST_DRAIN_PER_FRAME (BOOST_FULL / (BOOST_SECONDS * FRAMES_PER_SECOND))
_Static_assert(BOOST_FULL % BOOST_DRAIN_PER_FRAME == 0, "The boost only ends if it drains to exactly 0");

// The ship climbs one link for each fruit it tows, so the end of the rope stays where
// the ship started. The rope is full when the ship has reached its highest place.
#define ROPE_LINK_LENGTH 11
#define TOWED_MAX ((PLAYER_START_Y - PLAYER_HIGHEST_Y) / ROPE_LINK_LENGTH)

// Backgrounds are grids of tiles, so positions on them count tiles, not pixels.
#define BAR_COLUMN 29
#define BAR_ROW 2
#define BAR_TILES 10
#define BAR_PIXELS (BAR_TILES * BLOCK_SIZE)

// The VDP can scroll a background in 20 columns, each two tiles wide.
#define SCROLL_COLUMNS 20
#define SCROLL_COLUMN_TILES 2
#define BACKGROUND_ROWS 32
#define STARS_PER_COLUMN 3

#define LETTER_SIZE 32
#define LETTER_SIDE_TILES (LETTER_SIZE / BLOCK_SIZE)
#define TILES_PER_LETTER (LETTER_SIDE_TILES * LETTER_SIDE_TILES)

#define TITLE_LENGTH 8
#define TITLE_X ((SCREEN_WIDTH - TITLE_LENGTH * LETTER_SIZE) / 2)
#define TITLE_Y 72
#define PRESS_START_COLUMN 14
#define PRESS_START_ROW 18
#define PRESS_START_BLINK_FRAMES 32

#define SCREEN_COLUMNS (SCREEN_WIDTH / BLOCK_SIZE)
#define SCREEN_ROWS (SCREEN_HEIGHT / BLOCK_SIZE)
#define FLOOR_PLATE_TILES 4
#define DOORSTEP_ROWS 2
#define BAY_SETTLE_FRAMES 32

// The Z80 counts music frames, always 60 per second, so this is right on 50 Hz
// consoles too. It has to match the part before the loop in theme.mml.
#define THEME_INTRO_BARS 4
#define THEME_BEATS_PER_BAR 4
#define THEME_FRAMES_PER_BEAT 24
#define THEME_INTRO_FRAMES (THEME_INTRO_BARS * THEME_BEATS_PER_BAR * THEME_FRAMES_PER_BEAT)

enum { FAR, MIDDLE, NEAR, STAR_DISTANCE_COUNT };

enum { CHERRY, BANANA, ORANGE, GRAPES, STRAWBERRY, FRUIT_COUNT };

// The sound driver can mix three samples, one per channel, with the music. The
// drums use channel 1. A new sample cuts off the last one on the same channel.
#define CATCH_CHANNEL SOUND_PCM_CH2
#define BOOST_CHANNEL SOUND_PCM_CH3

enum
{
    PLAYER_SPRITE,
    FRUIT_SPRITE,
    TOWED_SPRITES,
    ROPE_KNOT_SPRITES = TOWED_SPRITES + TOWED_MAX,
    BAY_LETTER_SPRITES = ROPE_KNOT_SPRITES + TOWED_MAX,
    SPRITE_COUNT = BAY_LETTER_SPRITES + TITLE_LENGTH
};

// Tiles are numbered by their place in the VDP's memory. SGDK's own come first.
#define PLAYER_TILE TILE_USER_INDEX
#define FRUIT_TILES (PLAYER_TILE + 1)
#define BAR_FILL_TILES (FRUIT_TILES + FRUIT_COUNT)
#define BAR_FILL_LEVELS (BLOCK_SIZE + 1)
#define STAR_TILES (BAR_FILL_TILES + BAR_FILL_LEVELS)
#define ROPE_KNOT_TILE (STAR_TILES + STAR_DISTANCE_COUNT)
#define LETTER_TILES (ROPE_KNOT_TILE + 1)

#define FLOOR_TILES (LETTER_TILES + LETTER_COUNT * TILES_PER_LETTER)

// The VDP has four palettes. The game uses the first, and the title the others. When
// the title is over, the loading bay takes two of them.
#define STILL_LETTER_PALETTE PAL1
#define EVEN_LETTER_GLINT_PALETTE PAL2
#define ODD_LETTER_GLINT_PALETTE PAL3
#define PAINT_PALETTE STILL_LETTER_PALETTE
#define FLOOR_PALETTE PAL2

// A palette has 16 colours, and a pixel is a number from 0 to F that picks one of
// them. In sprites, 0 means transparent.
enum
{
    COLOR_DARK_BLUE = 0x1,
    COLOR_LIGHT_BLUE = 0x2,
    COLOR_YELLOW = 0x3,
    COLOR_WHITE = 0x4,
    COLOR_RED = 0x5,
    COLOR_GREEN = 0x6,
    COLOR_ORANGE = 0x7,
    COLOR_PURPLE = 0x8,
    COLOR_LIGHT_PURPLE = 0x9,
    COLOR_BROWN = 0xA,
    COLOR_DARK_GREY = 0xB,
    COLOR_GREY = 0xC,
    COLOR_SGDK_FONT = 0xF
};

// Copies of the game state for automated tests, which read them straight from the
// emulated console's memory. The game itself never uses them. "volatile" stops the
// compiler from removing these seemingly pointless writes.
#define PROBE_SETUP_DONE 0x4D444F4B   // "MDOK" in ASCII
volatile u32 probeMagic;
volatile s16 probePlayerX;
volatile s16 probePlayerY;
volatile s16 probeFruitX;
volatile s16 probeFruitY;
volatile u16 probeTowedCount;
volatile s16 probeRopeEndX;
volatile u16 probeScore;
volatile u16 probeBoost;
volatile u32 probeFrame;

// ---- Graphics ----

// A tile is 8x8 pixels. Each number is one row and each hex digit is one pixel, so
// you can see the shapes in the digits.
static const u32 playerTile[8] = {
    0x11111111,
    0x12222221,
    0x12222221,
    0x12222221,
    0x12222221,
    0x12222221,
    0x12222221,
    0x11111111
};

static const u32 fruitTiles[FRUIT_COUNT][8] = {
    [CHERRY] = {
        0x00000660,
        0x00006060,
        0x00060060,
        0x00600600,
        0x05500550,
        0x54555455,
        0x55555555,
        0x05500550
    },
    [BANANA] = {
        0x000000A0,
        0x00000330,
        0x00000330,
        0x00003330,
        0x00033330,
        0xA0333300,
        0x33333000,
        0x03330000
    },
    [ORANGE] = {
        0x00006600,
        0x00066000,
        0x00777700,
        0x07477770,
        0x74777777,
        0x77777777,
        0x07777770,
        0x00777700
    },
    [GRAPES] = {
        0x00006000,
        0x00666600,
        0x08808800,
        0x89889880,
        0x08808800,
        0x00898800,
        0x00088000,
        0x00080000
    },
    [STRAWBERRY] = {
        0x00066000,
        0x06666660,
        0x55566555,
        0x54555545,
        0x55545555,
        0x05555450,
        0x00545500,
        0x00055000
    }
};

static const u32 ropeKnotTile[8] = {
    0x00000000,
    0x00000000,
    0x00000000,
    0x000CC000,
    0x000CC000,
    0x00000000,
    0x00000000,
    0x00000000
};

// A tile can't be half drawn. To make the boost bar grow one pixel at a time, we
// have a tile for each amount of fill, made by repeating one of these rows.
static const u32 barFillRows[BAR_FILL_LEVELS] = {
    0xBBBBBBBB,
    0x3BBBBBBB,
    0x33BBBBBB,
    0x333BBBBB,
    0x3333BBBB,
    0x33333BBB,
    0x333333BB,
    0x3333333B,
    0x33333333
};

static const u32 starTiles[STAR_DISTANCE_COUNT][8] = {
    [FAR] = {
        0x00000000,
        0x00000000,
        0x0B000000,
        0x00000000,
        0x00000000,
        0x00000000,
        0x00000000,
        0x00000000
    },
    [MIDDLE] = {
        0x00000000,
        0x00C00000,
        0x00000000,
        0x00000000,
        0x00000000,
        0x00000000,
        0x00000000,
        0x00000000
    },
    [NEAR] = {
        0x00000000,
        0x00000000,
        0x000B0000,
        0x00B4B000,
        0x000B0000,
        0x00000000,
        0x00000000,
        0x00000000
    }
};

enum { FLOOR_PLAIN, FLOOR_CORNER, FLOOR_TOP, FLOOR_LEFT, FLOOR_SCRATCH, FLOOR_RUST, FLOOR_STRIPES, FLOOR_TILE_COUNT };

// These use the floor's own palette: 1 is a gap, 2 metal, 3 shiny metal, 4 and 5 the
// warning stripes and 6 rust.
static const u32 floorTiles[FLOOR_TILE_COUNT][8] = {
    [FLOOR_PLAIN] = {
        0x22222222,
        0x22222222,
        0x22222222,
        0x22222222,
        0x22222222,
        0x22222222,
        0x22222222,
        0x22222222
    },
    [FLOOR_CORNER] = {
        0x11111111,
        0x13333333,
        0x13222222,
        0x13222222,
        0x13223122,
        0x13221122,
        0x13222222,
        0x13222222
    },
    [FLOOR_TOP] = {
        0x11111111,
        0x33333333,
        0x22222222,
        0x22222222,
        0x22222222,
        0x22222222,
        0x22222222,
        0x22222222
    },
    [FLOOR_LEFT] = {
        0x13222222,
        0x13222222,
        0x13222222,
        0x13222222,
        0x13222222,
        0x13222222,
        0x13222222,
        0x13222222
    },
    [FLOOR_SCRATCH] = {
        0x22222222,
        0x22222232,
        0x22222322,
        0x22123222,
        0x21232222,
        0x22322222,
        0x23222222,
        0x22222222
    },
    [FLOOR_RUST] = {
        0x22222222,
        0x22266222,
        0x22666622,
        0x26616662,
        0x26666662,
        0x22661622,
        0x22266222,
        0x22222222
    },
    [FLOOR_STRIPES] = {
        0x44445555,
        0x44455554,
        0x44555544,
        0x45555444,
        0x55554444,
        0x55544445,
        0x55444455,
        0x54444555
    }
};

// The console only has 8 levels each of red, green and blue, so these ordinary RGB
// values are rounded to the nearest colour it can show.
static void loadColors(void)
{
    PAL_setColor(COLOR_DARK_BLUE, RGB24_TO_VDPCOLOR(0x2040A0));
    PAL_setColor(COLOR_LIGHT_BLUE, RGB24_TO_VDPCOLOR(0x40C0FF));
    PAL_setColor(COLOR_YELLOW, RGB24_TO_VDPCOLOR(0xFFC020));
    PAL_setColor(COLOR_WHITE, RGB24_TO_VDPCOLOR(0xFFFFFF));
    PAL_setColor(COLOR_RED, RGB24_TO_VDPCOLOR(0xE02020));
    PAL_setColor(COLOR_GREEN, RGB24_TO_VDPCOLOR(0x40C040));
    PAL_setColor(COLOR_ORANGE, RGB24_TO_VDPCOLOR(0xFF8000));
    PAL_setColor(COLOR_PURPLE, RGB24_TO_VDPCOLOR(0x9040C0));
    PAL_setColor(COLOR_LIGHT_PURPLE, RGB24_TO_VDPCOLOR(0xD090FF));
    PAL_setColor(COLOR_BROWN, RGB24_TO_VDPCOLOR(0xA06020));
    PAL_setColor(COLOR_DARK_GREY, RGB24_TO_VDPCOLOR(0x404040));
    PAL_setColor(COLOR_GREY, RGB24_TO_VDPCOLOR(0x808080));
    PAL_setColor(COLOR_SGDK_FONT, RGB24_TO_VDPCOLOR(0xFFFFFF));
}

static const u16 letterStripeColors[LETTER_STRIPES] = {
    RGB24_TO_VDPCOLOR(0x6D24B6),
    RGB24_TO_VDPCOLOR(0x9224B6),
    RGB24_TO_VDPCOLOR(0xB624B6),
    RGB24_TO_VDPCOLOR(0xDB2492),
    RGB24_TO_VDPCOLOR(0xFF246D),
    RGB24_TO_VDPCOLOR(0xFF2449),
    RGB24_TO_VDPCOLOR(0xFF4924),
    RGB24_TO_VDPCOLOR(0xFF6D00),
    RGB24_TO_VDPCOLOR(0xFF9200),
    RGB24_TO_VDPCOLOR(0xFFB600),
    RGB24_TO_VDPCOLOR(0xFFDB24),
    RGB24_TO_VDPCOLOR(0xFFFF6D)
};

// The letters' worn paint and then the floor, as two whole palettes in a row.
static const u16 bayColors[32] = {
    [LETTER_OUTLINE_COLOR] = RGB24_TO_VDPCOLOR(0x6D4924),
    [LETTER_FIRST_STRIPE_COLOR ... LETTER_FIRST_STRIPE_COLOR + LETTER_STRIPES - 1] = RGB24_TO_VDPCOLOR(0xB69249),
    [16 + 1] = RGB24_TO_VDPCOLOR(0x242424),
    [16 + 2] = RGB24_TO_VDPCOLOR(0x49496D),
    [16 + 3] = RGB24_TO_VDPCOLOR(0x6D6D92),
    [16 + 4] = RGB24_TO_VDPCOLOR(0xB69200),
    [16 + 5] = RGB24_TO_VDPCOLOR(0x242424),
    [16 + 6] = RGB24_TO_VDPCOLOR(0x6D4924)
};

static u16 paletteColor(u16 palette, u16 color)
{
    return palette * 16 + color;
}

static void loadLetterColors(void)
{
    for (u16 palette = PAL1; palette <= PAL3; palette++)
    {
        PAL_setColor(paletteColor(palette, LETTER_OUTLINE_COLOR), RGB24_TO_VDPCOLOR(0xDBDBFF));
        PAL_setColors(paletteColor(palette, LETTER_FIRST_STRIPE_COLOR), letterStripeColors, LETTER_STRIPES, CPU);
    }
}

static void loadBarFillTiles(void)
{
    for (u16 level = 0; level < BAR_FILL_LEVELS; level++)
    {
        u32 tile[8];
        for (u16 row = 0; row < 8; row++) tile[row] = barFillRows[level];
        VDP_loadTileData(tile, BAR_FILL_TILES + level, 1, DMA);
    }
}

// A sprite can be up to 4x4 tiles, but the VDP takes them column by column, not row by
// row like the pictures in letters.h.
static void loadLetterTiles(void)
{
    for (u16 letter = 0; letter < LETTER_COUNT; letter++)
    {
        u32 tiles[LETTER_SIDE_TILES][LETTER_SIDE_TILES][8];
        for (u16 y = 0; y < LETTER_SIZE; y++)
            for (u16 column = 0; column < LETTER_SIDE_TILES; column++)
                tiles[column][y / 8][y % 8] = letterPictures[letter][y][column];
        VDP_loadTileData(tiles[0][0], LETTER_TILES + letter * TILES_PER_LETTER, TILES_PER_LETTER, DMA);
    }
}

// The VDP can only show tiles that are in its own memory. DMA is a fast hardware
// copy that puts them there.
static void loadTiles(void)
{
    VDP_loadTileData(playerTile, PLAYER_TILE, 1, DMA);
    VDP_loadTileData(fruitTiles[0], FRUIT_TILES, FRUIT_COUNT, DMA);
    loadBarFillTiles();
    VDP_loadTileData(starTiles[0], STAR_TILES, STAR_DISTANCE_COUNT, DMA);
    VDP_loadTileData(ropeKnotTile, ROPE_KNOT_TILE, 1, DMA);
    loadLetterTiles();
    VDP_loadTileData(floorTiles[0], FLOOR_TILES, FLOOR_TILE_COUNT, DMA);
}

// Turning a number into text is slow here, because every digit takes a division.
// The VDP keeps showing the same tiles until we replace them, so call this only
// when the score has changed, not every frame.
static void drawScore(u16 score)
{
    char text[16];
    sprintf(text, "SCORE %u  ", score);
    VDP_drawText(text, 1, 1);
}

static void drawBoostBar(u16 filledPixels)
{
    for (u16 i = 0; i < BAR_TILES; i++)
    {
        u16 filledInTile = min(filledPixels, BLOCK_SIZE);
        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, BAR_FILL_TILES + filledInTile), BAR_COLUMN + i, BAR_ROW);
        filledPixels -= filledInTile;
    }
}

// Sprites are small images that can be at any pixel position. This only updates a
// list in our own memory, so nothing changes on screen yet.
static void placeSprite(u16 sprite, s16 x, s16 y, u16 tile)
{
    bool inFrontOfBackground = TRUE;
    VDP_setSprite(sprite, x, y, SPRITE_SIZE(1, 1), TILE_ATTR_FULL(PAL0, inFrontOfBackground, FALSE, FALSE, tile));
}

// The VDP finds sprites by following links from one to the next, starting at
// sprite 0. A link back to 0 ends the list. It's sent to the VDP at the next
// vertical blank.
static void linkSprites(void)
{
    for (u16 sprite = 0; sprite < SPRITE_COUNT; sprite++)
        VDP_setSpriteLink(sprite, sprite + 1 < SPRITE_COUNT ? sprite + 1 : 0);
}

static void sendSprites(void)
{
    VDP_updateSprites(SPRITE_COUNT, DMA_QUEUE);
}

// ---- Sound ----

static void playCatchSound(void)
{
    XGM2_playPCM((const u8*) sfx_catch, sizeof(sfx_catch), CATCH_CHANNEL);
}

static void playBoostSound(void)
{
    XGM2_playPCM((const u8*) sfx_boost, sizeof(sfx_boost), BOOST_CHANNEL);
}

static bool isThemeIntroOver(void)
{
    return XGM2_getElapsed() >= THEME_INTRO_FRAMES;
}

// XGM2_play only leaves a message for the Z80. Until the Z80 has read it, its clock
// still shows how long the title music has played, which can be longer than the intro.
static void startTheme(void)
{
    XGM2_play(music_theme);
    while (isThemeIntroOver()) SYS_doVBlankProcess();
}

// ---- Player ----

// The controller arrives as one number, with a bit for each button.
static bool isPressed(u16 joy, u16 button)
{
    return (joy & button) != 0;
}

static s16 movePlayer(s16 x, u16 joy, s16 speed)
{
    if (isPressed(joy, BUTTON_LEFT)) x -= speed;
    if (isPressed(joy, BUTTON_RIGHT)) x += speed;
    return clamp(x, 0, RIGHTMOST_X);
}

// ---- Boost ----

typedef struct
{
    u16 charge;
    bool active;
    u16 barPixels;
} Boost;

static bool canStartBoost(const Boost* boost)
{
    return boost->charge == BOOST_FULL;
}

static void startBoost(Boost* boost)
{
    boost->active = TRUE;
    playBoostSound();
}

static void updateBoost(Boost* boost)
{
    if (boost->active)
    {
        boost->charge -= BOOST_DRAIN_PER_FRAME;
        if (boost->charge == 0) boost->active = FALSE;
    }
    else if (boost->charge < BOOST_FULL) boost->charge += BOOST_REFILL_PER_FRAME;
}

// The bar has fewer pixels than the boost has charge, so most frames while refilling
// there is nothing to redraw. divu is a fast division for results that fit in 16
// bits.
static void updateBoostBar(Boost* boost)
{
    u16 barPixels = divu(boost->charge * BAR_PIXELS, BOOST_FULL);
    if (barPixels == boost->barPixels) return;
    boost->barPixels = barPixels;
    drawBoostBar(barPixels);
}

static u16 randomBelow(u16 limit)
{
    return random() % limit;
}

// ---- Fruit ----

typedef struct
{
    s16 x, y;
    u16 kind;
} Fruit;

static bool isCaught(const Fruit* fruit, s16 playerX, s16 playerY)
{
    bool overlapsVertically = abs(fruit->y - playerY) <= BLOCK_SIZE;
    bool overlapsSideways = abs(fruit->x - playerX) < BLOCK_SIZE;
    return overlapsVertically && overlapsSideways;
}

static bool isBelowScreen(const Fruit* fruit)
{
    return fruit->y > SCREEN_HEIGHT;
}

static void returnToTop(Fruit* fruit)
{
    fruit->y = 0;
}

static void dropNewFruit(Fruit* fruit)
{
    returnToTop(fruit);
    fruit->x = randomBelow(RIGHTMOST_X);
    fruit->kind = randomBelow(FRUIT_COUNT);
}

// ---- Rope ----

// Swinging needs smaller steps than whole pixels. A fix32 counts in 1/1024 pixels, so
// adding is as fast as for any other 32-bit number, and shifting right divides.
typedef struct
{
    fix32 x, y;
    fix32 speedX, speedY;
    u16 kind;
} TowedFruit;

typedef struct
{
    TowedFruit fruits[TOWED_MAX];
    u16 count;
    fix32 shipX, shipY;
} Rope;

// The ship's engine always pushes forwards, so its cargo is left behind a little more
// each frame. That is what stretches the rope out behind the ship. A stronger push
// makes the rope straighten sooner and swing faster.
#define ENGINE_PUSH FIX32(0.086)
// A higher number makes the rope looser and wavier.
#define ROPE_LOOSENESS_SHIFT 2
// Nothing slows cargo down in space, but swinging forever is no fun, so it loses this
// many 128ths of its speed each frame. A lower number makes the swinging last longer.
#define CARGO_DRAG 2
#define CARGO_DRAG_SHIFT 7

// Link lengths are measured in 1/64 pixels, so that they fit in 16 bits. The CPU can
// only multiply 16-bit numbers.
#define LINK_UNITS_PER_PIXEL 64
#define FIX32_TO_LINK_UNITS_SHIFT 4
#define ROPE_LINK_LENGTH_SQUARED ((u32) (ROPE_LINK_LENGTH * LINK_UNITS_PER_PIXEL) * (ROPE_LINK_LENGTH * LINK_UNITS_PER_PIXEL))

static void tieToEnd(Rope* rope, u16 kind)
{
    if (rope->count == TOWED_MAX) return;
    TowedFruit* fruit = &rope->fruits[rope->count];
    if (rope->count == 0) *fruit = (TowedFruit) { .x = rope->shipX, .y = rope->shipY };
    else *fruit = rope->fruits[rope->count - 1];
    fruit->kind = kind;
    rope->count++;
}

// The rope is a bit stiff, so neighbours even out their speeds. What one gains, the
// other loses. This calms the waves in the rope but not the swinging of all of it.
static void evenOutSpeeds(Rope* rope, fix32 shipSpeedX, fix32 shipSpeedY)
{
    fix32 aboveSpeedX = shipSpeedX;
    fix32 aboveSpeedY = shipSpeedY;
    TowedFruit* above = NULL;
    TowedFruit* fruit = rope->fruits;
    for (u16 i = rope->count; i > 0; i--)
    {
        fix32 gainX = (aboveSpeedX - fruit->speedX) >> ROPE_LOOSENESS_SHIFT;
        fix32 gainY = (aboveSpeedY - fruit->speedY) >> ROPE_LOOSENESS_SHIFT;
        aboveSpeedX = fruit->speedX;
        aboveSpeedY = fruit->speedY;
        fruit->speedX += gainX;
        fruit->speedY += gainY;
        if (above)
        {
            above->speedX -= gainX;
            above->speedY -= gainY;
        }
        above = fruit++;
    }
}

// How much of a link has to go to make it 11 pixels again, in 1/32768ths. The exact
// answer needs a square root, which is slow here. This is almost the same for links that
// are only a little too long, and they never get far in one frame.
static s16 excessShare(u32 lengthSquared)
{
    u32 excess = lengthSquared - ROPE_LINK_LENGTH_SQUARED;
    u32 sum = lengthSquared + ROPE_LINK_LENGTH_SQUARED;
    return divu(excess << 8, sum >> 7);
}

// Everything glides on by itself until its link is tight. Then the link pulls the fruit
// back, and pulls the one above just as hard the other way. Without that second pull,
// the rope would gain energy from nothing and crack like a whip.
static void moveCargo(Rope* rope)
{
    fix32 aboveX = rope->shipX;
    fix32 aboveY = rope->shipY;
    TowedFruit* above = NULL;
    TowedFruit* fruit = rope->fruits;
    for (u16 i = rope->count; i > 0; i--)
    {
        fruit->speedX -= (fruit->speedX * CARGO_DRAG) >> CARGO_DRAG_SHIFT;
        fruit->speedY -= (fruit->speedY * CARGO_DRAG) >> CARGO_DRAG_SHIFT;
        fruit->speedY += ENGINE_PUSH;
        fruit->x += fruit->speedX;
        fruit->y += fruit->speedY;

        s16 linkX = (fruit->x - aboveX) >> FIX32_TO_LINK_UNITS_SHIFT;
        s16 linkY = (fruit->y - aboveY) >> FIX32_TO_LINK_UNITS_SHIFT;
        u32 lengthSquared = muls(linkX, linkX) + muls(linkY, linkY);
        if (lengthSquared > ROPE_LINK_LENGTH_SQUARED)
        {
            s16 share = excessShare(lengthSquared);
            fix32 pullX = muls(linkX, share) >> (15 - FIX32_TO_LINK_UNITS_SHIFT);
            fix32 pullY = muls(linkY, share) >> (15 - FIX32_TO_LINK_UNITS_SHIFT);
            fruit->x -= pullX;
            fruit->y -= pullY;
            fruit->speedX -= pullX;
            fruit->speedY -= pullY;
            if (above)
            {
                above->speedX += pullX;
                above->speedY += pullY;
            }
        }
        aboveX = fruit->x;
        aboveY = fruit->y;
        above = fruit++;
    }
}

static void swingRope(Rope* rope, s16 playerX, s16 playerY)
{
    fix32 shipSpeedX = FIX32(playerX) - rope->shipX;
    fix32 shipSpeedY = FIX32(playerY) - rope->shipY;
    rope->shipX = FIX32(playerX);
    rope->shipY = FIX32(playerY);
    evenOutSpeeds(rope, shipSpeedX, shipSpeedY);
    moveCargo(rope);
}

static void placeRope(const Rope* rope, s16 playerX, s16 playerY)
{
    s16 aboveX = playerX;
    s16 aboveY = playerY;
    for (u16 i = 0; i < rope->count; i++)
    {
        s16 x = F32_toRoundedInt(rope->fruits[i].x);
        s16 y = F32_toRoundedInt(rope->fruits[i].y);
        placeSprite(TOWED_SPRITES + i, x, y, FRUIT_TILES + rope->fruits[i].kind);
        placeSprite(ROPE_KNOT_SPRITES + i, (aboveX + x) / 2, (aboveY + y) / 2, ROPE_KNOT_TILE);
        aboveX = x;
        aboveY = y;
    }
}

static void hideRope(void)
{
    for (u16 i = 0; i < TOWED_MAX; i++)
    {
        placeSprite(TOWED_SPRITES + i, 0, SCREEN_HEIGHT, ROPE_KNOT_TILE);
        placeSprite(ROPE_KNOT_SPRITES + i, 0, SCREEN_HEIGHT, ROPE_KNOT_TILE);
    }
}

static s16 climb(s16 playerY, u16 towedCount)
{
    s16 goalY = PLAYER_START_Y - towedCount * ROPE_LINK_LENGTH;
    return max(playerY - PLAYER_CLIMB_SPEED, goalY);
}

// ---- Stars ----

// The stars never move on their background, layer B. The VDP moves the background
// instead, and columns that move at different speeds look like they are at
// different distances.
static const u8 columnDistances[SCROLL_COLUMNS] = {
    FAR, MIDDLE, FAR, NEAR, MIDDLE, FAR, FAR, MIDDLE, NEAR, FAR,
    MIDDLE, FAR, NEAR, FAR, MIDDLE, MIDDLE, FAR, NEAR, FAR, MIDDLE
};

// Scrolling only works in whole pixels, and one pixel per frame is too fast for
// stars. So we count in 1/256 pixels and send only the top 8 bits, the whole pixels.
// A background is 256 pixels high and repeats, so when the 16-bit number overflows
// back to 0, the picture is the same and nothing jumps.
#define SUBPIXELS 256
static const u16 driftSpeeds[STAR_DISTANCE_COUNT] = {
    [FAR] = SUBPIXELS / 8,
    [MIDDLE] = SUBPIXELS / 4,
    [NEAR] = SUBPIXELS / 2
};

typedef struct
{
    u16 drift[STAR_DISTANCE_COUNT];
} Stars;

// The VDP can mirror a tile as it draws it. That gives each star four possible places
// inside its tile without any extra graphics.
static void drawStar(u16 scrollColumn)
{
    u16 column = scrollColumn * SCROLL_COLUMN_TILES + randomBelow(SCROLL_COLUMN_TILES);
    u16 row = randomBelow(BACKGROUND_ROWS);
    bool flipV = randomBelow(2);
    bool flipH = randomBelow(2);
    u16 tile = STAR_TILES + columnDistances[scrollColumn];
    VDP_setTileMapXY(BG_B, TILE_ATTR_FULL(PAL0, FALSE, flipV, flipH, tile), column, row);
}

// Layer A gets scroll columns too, but SGDK has set them all to 0 and we never change
// them, so the text stays where it is.
static void setUpStars(void)
{
    VDP_setScrollingMode(HSCROLL_PLANE, VSCROLL_COLUMN);
    for (u16 column = 0; column < SCROLL_COLUMNS; column++)
        for (u16 i = 0; i < STARS_PER_COLUMN; i++) drawStar(column);
}

static void moveStars(Stars* stars)
{
    for (u16 distance = 0; distance < STAR_DISTANCE_COUNT; distance++)
        stars->drift[distance] += driftSpeeds[distance];

    // The scroll value says which line of the background is at the top of the screen,
    // so the stars move down when it gets smaller.
    s16 scroll[SCROLL_COLUMNS];
    for (u16 column = 0; column < SCROLL_COLUMNS; column++)
        scroll[column] = -(stars->drift[columnDistances[column]] / SUBPIXELS);
    // The VDP gets the values at the next vertical blank, when this function has
    // returned and its variables are gone. That's why SGDK has to copy them.
    VDP_setVerticalScrollTile(BG_B, 0, scroll, SCROLL_COLUMNS, DMA_QUEUE_COPY);
}

// ---- Title screen ----

static const u8 titleLetters[TITLE_LENGTH] = {
    LETTER_M, LETTER_O, LETTER_N, LETTER_D, LETTER_R, LETTER_A, LETTER_V, LETTER_A
};

// Letters land one after another, slowing down on the way. The distance left is the
// square of the time left, as for a ball thrown upwards seen in reverse.
#define DROP_FRAMES 32
#define DROP_DELAY_PER_LETTER 6
#define TITLE_LANDED_FRAME (DROP_FRAMES + TITLE_LENGTH * DROP_DELAY_PER_LETTER)

static s16 heightAboveLanding(u16 letter, u32 frame)
{
    u32 landingFrame = DROP_FRAMES + letter * DROP_DELAY_PER_LETTER;
    if (frame >= landingFrame) return 0;
    u16 framesLeft = min(landingFrame - frame, DROP_FRAMES);
    return framesLeft * framesLeft / 8;
}

// The console can't calculate a sine, so SGDK looks it up in a table with one value
// per degree. The answer is between -1 and 1, stored as a whole number of 1/64ths.
#define WAVE_PIXELS 4
#define WAVE_DEGREES_PER_FRAME 3
#define WAVE_DEGREES_PER_LETTER 45

static s16 waveOffset(u16 letter, u32 frame)
{
    u16 degrees = (frame * WAVE_DEGREES_PER_FRAME + letter * WAVE_DEGREES_PER_LETTER) % 360;
    return F16_toRoundedInt(F16_sin(FIX16(degrees)) * WAVE_PIXELS);
}

// The glint is a few white stripes that sweep across the title. No pixel changes, only
// the colours that the stripes stand for.
#define GLINT_STRIPES 3
#define GLINT_INTERVAL_FRAMES 240
#define STRIPES_BETWEEN_LETTERS (LETTER_SIZE / LETTER_STRIPE_WIDTH)

// Letters with the same palette always look the same, so only those the glint is
// passing get a palette that changes. It can pass two at once, one even and one odd.
_Static_assert(LETTER_STRIPES + GLINT_STRIPES <= 2 * STRIPES_BETWEEN_LETTERS, "The glint must never pass two even or two odd letters at once");

static bool isGlintPassing(s16 firstGlintStripe)
{
    return firstGlintStripe > -GLINT_STRIPES && firstGlintStripe < LETTER_STRIPES;
}

static void setGlintColors(u16 palette, s16 firstGlintStripe)
{
    u16 colors[LETTER_STRIPES];
    for (s16 stripe = 0; stripe < LETTER_STRIPES; stripe++)
    {
        bool isLit = stripe >= firstGlintStripe && stripe < firstGlintStripe + GLINT_STRIPES;
        colors[stripe] = isLit ? RGB24_TO_VDPCOLOR(0xFFFFFF) : letterStripeColors[stripe];
    }
    // Changing colours while the screen is being drawn leaves stray dots on it, so they
    // wait for the vertical blank.
    PAL_setColors(paletteColor(palette, LETTER_FIRST_STRIPE_COLOR), colors, LETTER_STRIPES, DMA_QUEUE_COPY);
}

static u16 updateLetterPalette(u16 letter, u32 frame)
{
    s16 glintInTitle = frame % GLINT_INTERVAL_FRAMES - GLINT_STRIPES;
    s16 glintInLetter = glintInTitle - letter * STRIPES_BETWEEN_LETTERS;
    if (frame < TITLE_LANDED_FRAME || !isGlintPassing(glintInLetter)) return STILL_LETTER_PALETTE;

    u16 palette = letter % 2 == 0 ? EVEN_LETTER_GLINT_PALETTE : ODD_LETTER_GLINT_PALETTE;
    setGlintColors(palette, glintInLetter);
    return palette;
}

static void updateTitle(u32 frame)
{
    for (u16 letter = 0; letter < TITLE_LENGTH; letter++)
    {
        s16 x = TITLE_X + letter * LETTER_SIZE;
        s16 y = TITLE_Y - heightAboveLanding(letter, frame) + waveOffset(letter, frame);
        u16 tile = LETTER_TILES + titleLetters[letter] * TILES_PER_LETTER;
        u16 palette = updateLetterPalette(letter, frame);
        bool isLast = letter == TITLE_LENGTH - 1;
        VDP_setSpriteFull(letter, x, y, SPRITE_SIZE(LETTER_SIDE_TILES, LETTER_SIDE_TILES), TILE_ATTR_FULL(palette, TRUE, FALSE, FALSE, tile), isLast ? 0 : letter + 1);
    }
    VDP_updateSprites(TITLE_LENGTH, DMA_QUEUE);
}

static void hidePressStart(void)
{
    VDP_clearText(PRESS_START_COLUMN, PRESS_START_ROW, strlen("PRESS START"));
}

static void blinkPressStart(u32 frame)
{
    if (frame < TITLE_LANDED_FRAME) return;
    u16 blinkFrame = (frame - TITLE_LANDED_FRAME) % (2 * PRESS_START_BLINK_FRAMES);
    if (blinkFrame == 0) VDP_drawText("PRESS START", PRESS_START_COLUMN, PRESS_START_ROW);
    if (blinkFrame == PRESS_START_BLINK_FRAMES) hidePressStart();
}

// Returns how many frames it was shown, so that the letters can carry on from there.
static u32 showTitleScreen(Stars* stars)
{
    // The Z80 plays and loops the music with no more help from us.
    XGM2_play(music_title);

    u32 frame = 0;
    for (; !isPressed(JOY_readJoypad(JOY_1), BUTTON_START); frame++)
    {
        updateTitle(frame);
        blinkPressStart(frame);
        moveStars(stars);
        SYS_doVBlankProcess();
    }
    hidePressStart();
    return frame;
}

// ---- The loading bay ----

typedef struct
{
    u32 titleFrame;
    u16 settleFramesLeft;
    u16 slide, slideSpeed;
    u16 floorRows;
} Bay;

// The floor slides in 1/256 pixels, like the stars.
#define SLIDE_ACCELERATION (SUBPIXELS / 2)

static const struct { u8 column, row, tile; } floorDamage[] = {
    { 3, 5, FLOOR_SCRATCH }, { 6, 21, FLOOR_RUST }, { 7, 21, FLOOR_RUST }, { 7, 22, FLOOR_RUST },
    { 10, 15, FLOOR_SCRATCH }, { 11, 14, FLOOR_SCRATCH }, { 14, 25, FLOOR_SCRATCH }, { 17, 6, FLOOR_RUST },
    { 22, 17, FLOOR_SCRATCH }, { 23, 18, FLOOR_RUST }, { 26, 23, FLOOR_SCRATCH }, { 27, 22, FLOOR_SCRATCH },
    { 30, 5, FLOOR_SCRATCH }, { 33, 15, FLOOR_RUST }, { 34, 15, FLOOR_RUST }, { 37, 26, FLOOR_SCRATCH }
};

static void drawFloorTile(u16 column, u16 row, u16 tile)
{
    VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(FLOOR_PALETTE, FALSE, FALSE, FALSE, FLOOR_TILES + tile), column, row);
}

static u16 plateTile(u16 column, u16 row)
{
    bool isLeft = column % FLOOR_PLATE_TILES == 0;
    bool isTop = row % FLOOR_PLATE_TILES == 0;
    if (isLeft && isTop) return FLOOR_CORNER;
    if (isLeft) return FLOOR_LEFT;
    return isTop ? FLOOR_TOP : FLOOR_PLAIN;
}

static void drawFloor(void)
{
    for (u16 row = 0; row < SCREEN_ROWS; row++)
        for (u16 column = 0; column < SCREEN_COLUMNS; column++)
            drawFloorTile(column, row, row < DOORSTEP_ROWS ? FLOOR_STRIPES : plateTile(column, row));
    for (u16 i = 0; i < sizeof(floorDamage) / sizeof(floorDamage[0]); i++)
        drawFloorTile(floorDamage[i].column, floorDamage[i].row, floorDamage[i].tile);
}

// The title's letters settle down and become the paint on the floor. If Start came
// early, some of them are still dropping in.
static void placeBayLetters(const Bay* bay)
{
    for (u16 letter = 0; letter < TITLE_LENGTH; letter++)
    {
        s16 wave = bay->settleFramesLeft == 0 ? 0 : waveOffset(letter, bay->titleFrame) * (s16) bay->settleFramesLeft / BAY_SETTLE_FRAMES;
        s16 x = TITLE_X + letter * LETTER_SIZE;
        s16 y = TITLE_Y - heightAboveLanding(letter, bay->titleFrame) + wave + bay->slide / SUBPIXELS;
        u16 tile = LETTER_TILES + titleLetters[letter] * TILES_PER_LETTER;
        VDP_setSprite(BAY_LETTER_SPRITES + letter, x, y, SPRITE_SIZE(LETTER_SIDE_TILES, LETTER_SIDE_TILES), TILE_ATTR_FULL(PAINT_PALETTE, TRUE, FALSE, FALSE, tile));
    }
}

// The floor is drawn in black first. Then the colours fade in, and the VDP does the
// rest: no tile has to change.
static void openBay(const Bay* bay)
{
    placeBayLetters(bay);
    sendSprites();
    SYS_doVBlankProcess();

    PAL_setPalette(FLOOR_PALETTE, palette_black, CPU);
    drawFloor();
    PAL_fadeTo(paletteColor(PAINT_PALETTE, 0), paletteColor(FLOOR_PALETTE, 15), bayColors, BAY_SETTLE_FRAMES, TRUE);
}

static void scrollFloor(s16 pixelsDown)
{
    s16 scroll[SCROLL_COLUMNS];
    for (u16 column = 0; column < SCROLL_COLUMNS; column++) scroll[column] = -pixelsDown;
    VDP_setVerticalScrollTile(BG_A, 0, scroll, SCROLL_COLUMNS, DMA_QUEUE_COPY);
}

// A background is 32 rows high and the screen 28. A row that leaves at the bottom comes
// back at the top four rows later, so it has to be cleared in between. That works as long
// as the floor never moves more than three rows in a frame.
static void clearHiddenFloorRows(Bay* bay)
{
    u16 pixelsDown = bay->slide / SUBPIXELS;
    while (bay->floorRows > 0 && (bay->floorRows - 1) * BLOCK_SIZE + pixelsDown >= SCREEN_HEIGHT)
    {
        bay->floorRows--;
        VDP_clearTileMapRect(BG_A, 0, bay->floorRows, SCREEN_COLUMNS, 1);
    }
}

static bool isBayGone(const Bay* bay)
{
    return bay->floorRows == 0;
}

static void slideBayAway(Bay* bay)
{
    clearHiddenFloorRows(bay);
    if (!isBayGone(bay))
    {
        bay->slideSpeed += SLIDE_ACCELERATION;
        bay->slide += bay->slideSpeed;
    }
    scrollFloor(isBayGone(bay) ? 0 : bay->slide / SUBPIXELS);
}

static void updateBay(Bay* bay, bool launched)
{
    bay->titleFrame++;
    if (bay->settleFramesLeft > 0) bay->settleFramesLeft--;
    if (launched) slideBayAway(bay);
    placeBayLetters(bay);
}

// ---- The game ----

static void showStatus(u16 score, const Boost* boost)
{
    drawScore(score);
    VDP_drawText("BOOST", BAR_COLUMN, BAR_ROW - 1);
    drawBoostBar(boost->barPixels);
}

static void playGame(Stars* stars, u32 titleFrame)
{
    s16 playerX = 152;
    s16 playerY = PLAYER_START_Y;
    Rope rope = { .count = 0, .shipX = FIX32(playerX), .shipY = FIX32(playerY) };
    Fruit fruit = { .x = 240, .y = JUST_ABOVE_SCREEN, .kind = CHERRY };
    Boost boost = { .charge = BOOST_FULL, .active = FALSE, .barPixels = BAR_PIXELS };
    u16 score = 0;
    Bay bay = { .titleFrame = titleFrame, .settleFramesLeft = BAY_SETTLE_FRAMES, .floorRows = SCREEN_ROWS };
    bool launched = FALSE;

    placeSprite(PLAYER_SPRITE, playerX, playerY, PLAYER_TILE);
    placeSprite(FRUIT_SPRITE, fruit.x, fruit.y, FRUIT_TILES + fruit.kind);
    hideRope();
    linkSprites();
    openBay(&bay);
    startTheme();

    while (TRUE)
    {
        u16 joy = JOY_readJoypad(JOY_1);

        if (isPressed(joy, BUTTON_B) && canStartBoost(&boost)) startBoost(&boost);
        playerX = movePlayer(playerX, joy, boost.active ? PLAYER_BOOST_SPEED : PLAYER_SPEED);
        playerY = climb(playerY, rope.count);

        if (!launched) launched = isThemeIntroOver();
        if (!isBayGone(&bay))
        {
            updateBay(&bay, launched);
            if (isBayGone(&bay)) showStatus(score, &boost);
        }

        if (launched) fruit.y += FALL_SPEED;
        if (isCaught(&fruit, playerX, playerY))
        {
            score++;
            drawScore(score);
            playCatchSound();
            tieToEnd(&rope, fruit.kind);
            dropNewFruit(&fruit);
        }
        else if (isBelowScreen(&fruit)) returnToTop(&fruit);

        swingRope(&rope, playerX, playerY);

        updateBoost(&boost);
        if (isBayGone(&bay)) updateBoostBar(&boost);

        moveStars(stars);

        placeSprite(PLAYER_SPRITE, playerX, playerY, PLAYER_TILE);
        placeSprite(FRUIT_SPRITE, fruit.x, fruit.y, FRUIT_TILES + fruit.kind);
        placeRope(&rope, playerX, playerY);
        sendSprites();

        probePlayerX = playerX;
        probePlayerY = playerY;
        probeFruitX = fruit.x;
        probeFruitY = fruit.y;
        probeTowedCount = rope.count;
        probeRopeEndX = rope.count == 0 ? playerX : F32_toRoundedInt(rope.fruits[rope.count - 1].x);
        probeScore = score;
        probeBoost = boost.charge;
        probeFrame++;

        // Wait until the VDP has finished drawing the current picture. In the short
        // pause before the next one (the "vertical blank"), SGDK sends what we
        // queued and reads the controller. This wait is also what keeps the game at
        // a steady speed.
        SYS_doVBlankProcess();
    }
}

// SGDK sets up the console and then calls main.
int main(bool justSwitchedOn)
{
    Stars stars = { .drift = { 0 } };

    loadColors();
    loadLetterColors();
    loadTiles();
    setUpStars();

    probeMagic = PROBE_SETUP_DONE;

    u32 titleFrame = showTitleScreen(&stars);
    playGame(&stars, titleFrame);
}
