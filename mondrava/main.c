// CATCH THE FRUIT, annotated.
//
// The console has two processors. This file runs on the main one, a 68000.
// The music plays on the other, a Z80, using a sound program from SGDK.
// The picture is drawn by a separate video chip, the VDP. We never draw pixels
// ourselves: we tell the VDP which 8x8 tiles exist and where to show them.
//
// The comments explain the console. The names explain the game.

#include <genesis.h>
#include "resources.h"

// Pixel positions start in the top left corner, and y grows downwards.
#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 224
#define BLOCK_SIZE 8
#define RIGHTMOST_X (SCREEN_WIDTH - BLOCK_SIZE)
#define PLAYER_Y 200

// The game moves once per frame, so speeds are in pixels per frame and times are
// counted in frames. European consoles only show 50 frames per second, and the
// whole game runs slower there.
#define FRAMES_PER_SECOND 60
#define PLAYER_SPEED 2
#define PLAYER_BOOST_SPEED 4
#define FALL_SPEED 2

#define BOOST_SECONDS 1
#define BOOST_REFILL_SECONDS 10
#define BOOST_REFILL_PER_FRAME 1
#define BOOST_FULL (BOOST_REFILL_SECONDS * FRAMES_PER_SECOND * BOOST_REFILL_PER_FRAME)
#define BOOST_DRAIN_PER_FRAME (BOOST_FULL / (BOOST_SECONDS * FRAMES_PER_SECOND))
_Static_assert(BOOST_FULL % BOOST_DRAIN_PER_FRAME == 0, "The boost only ends if it drains to exactly 0");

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

enum { FAR, MIDDLE, NEAR, STAR_DISTANCE_COUNT };

enum { CHERRY, BANANA, ORANGE, GRAPES, STRAWBERRY, FRUIT_COUNT };

// The sound driver can mix three samples, one per channel, with the music. The
// drums use channel 1. A new sample cuts off the last one on the same channel.
#define CATCH_CHANNEL SOUND_PCM_CH2
#define BOOST_CHANNEL SOUND_PCM_CH3

enum { PLAYER_SPRITE, FRUIT_SPRITE, SPRITE_COUNT };

// Tiles are numbered by their place in the VDP's memory. SGDK's own come first.
#define PLAYER_TILE TILE_USER_INDEX
#define FRUIT_TILES (PLAYER_TILE + 1)
#define BAR_FILL_TILES (FRUIT_TILES + FRUIT_COUNT)
#define BAR_FILL_LEVELS (BLOCK_SIZE + 1)
#define STAR_TILES (BAR_FILL_TILES + BAR_FILL_LEVELS)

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

static void loadBarFillTiles(void)
{
    for (u16 level = 0; level < BAR_FILL_LEVELS; level++)
    {
        u32 tile[8];
        for (u16 row = 0; row < 8; row++) tile[row] = barFillRows[level];
        VDP_loadTileData(tile, BAR_FILL_TILES + level, 1, DMA);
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
static void sendSprites(void)
{
    VDP_setSpriteLink(PLAYER_SPRITE, FRUIT_SPRITE);
    VDP_setSpriteLink(FRUIT_SPRITE, 0);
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

static bool isCaught(const Fruit* fruit, s16 playerX)
{
    bool hasFallenToPlayer = fruit->y >= PLAYER_Y - BLOCK_SIZE;
    bool overlapsSideways = abs(fruit->x - playerX) < BLOCK_SIZE;
    return hasFallenToPlayer && overlapsSideways;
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

// ---- The game ----

static void playGame(Stars* stars)
{
    s16 playerX = 152;
    Fruit fruit = { .x = 240, .y = 0, .kind = CHERRY };
    Boost boost = { .charge = BOOST_FULL, .active = FALSE, .barPixels = BAR_PIXELS };
    u16 score = 0;

    VDP_drawText("CATCH THE FRUIT", 12, 2);
    drawScore(score);
    VDP_drawText("BOOST", BAR_COLUMN, BAR_ROW - 1);
    drawBoostBar(boost.barPixels);

    // The Z80 plays and loops the music with no more help from us.
    XGM2_play(music_theme);

    while (TRUE)
    {
        u16 joy = JOY_readJoypad(JOY_1);

        if (isPressed(joy, BUTTON_B) && canStartBoost(&boost)) startBoost(&boost);
        playerX = movePlayer(playerX, joy, boost.active ? PLAYER_BOOST_SPEED : PLAYER_SPEED);

        fruit.y += FALL_SPEED;
        if (isCaught(&fruit, playerX))
        {
            score++;
            drawScore(score);
            playCatchSound();
            dropNewFruit(&fruit);
        }
        else if (isBelowScreen(&fruit)) returnToTop(&fruit);

        updateBoost(&boost);
        updateBoostBar(&boost);

        moveStars(stars);

        placeSprite(PLAYER_SPRITE, playerX, PLAYER_Y, PLAYER_TILE);
        placeSprite(FRUIT_SPRITE, fruit.x, fruit.y, FRUIT_TILES + fruit.kind);
        sendSprites();

        probePlayerX = playerX;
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
    loadTiles();
    setUpStars();

    probeMagic = PROBE_SETUP_DONE;

    playGame(&stars);
}
