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

// SGDK sets up the console and then calls main.
int main(bool justSwitchedOn)
{
    s16 x = 152, fruitX = 240, fruitY = 0;
    u16 fruit = CHERRY;
    u16 score = 0;
    u16 boost = BOOST_FULL;
    bool boosting = FALSE;
    u16 barPixels = BAR_PIXELS;

    loadColors();
    loadTiles();

    VDP_drawText("CATCH THE FRUIT", 12, 2);
    drawScore(score);
    VDP_drawText("BOOST", BAR_COLUMN, BAR_ROW - 1);
    drawBoostBar(barPixels);

    probeMagic = PROBE_SETUP_DONE;

    // The Z80 plays and loops the music with no more help from us.
    XGM2_play(music_theme);

    // ---- The game loop ----
    // Each time round is one frame: 60 per second, or 50 on European consoles,
    // where the whole game therefore runs slower.
    while (TRUE)
    {
        // 1. Read the controller. Each button is one bit in "joy", and "&" picks
        //    out the bit we're asking about.
        u16 joy = JOY_readJoypad(JOY_1);
        // A boost needs a full tank, and once started it runs until it's empty.
        if ((joy & BUTTON_B) && boost == BOOST_FULL)
        {
            boosting = TRUE;
            // The sound lasts as long as the boost at 60 frames per second. It has
            // sample channel 3 to itself, so catching a fruit doesn't cut it off.
            XGM2_playPCM((const u8*) sfx_boost, sizeof(sfx_boost), BOOST_CHANNEL);
        }
        s16 speed = boosting ? PLAYER_BOOST_SPEED : PLAYER_SPEED;
        if (joy & BUTTON_LEFT) x -= speed;
        if (joy & BUTTON_RIGHT) x += speed;
        // Stay on screen. 312 is the 320 pixel wide screen minus the 8 pixel
        // wide block.
        if (x < 0) x = 0;
        if (x > RIGHTMOST_X) x = RIGHTMOST_X;

        // 2. Update the game. The fruit is caught if it has fallen to the
        //    player's height and they are less than 8 pixels apart sideways,
        //    meaning they overlap.
        fruitY += FALL_SPEED;
        if (fruitY >= PLAYER_Y - BLOCK_SIZE && abs(fruitX - x) < BLOCK_SIZE)
        {
            score++;
            drawScore(score);
            // The sound goes on sample channel 2, so it mixes with the music.
            XGM2_playPCM(sfx_catch, sizeof(sfx_catch), CATCH_CHANNEL);
            fruitY = 0;
            // "% 312" keeps the remainder, giving a random spot from 0 to 311.
            fruitX = random() % RIGHTMOST_X;
            fruit = random() % FRUIT_COUNT;
        }
        // Missed: the same fruit falls again in the same place, with no penalty.
        else if (fruitY > SCREEN_HEIGHT) fruitY = 0;

        if (boosting)
        {
            boost -= BOOST_DRAIN_PER_FRAME;
            if (boost == 0) boosting = FALSE;
        }
        else if (boost < BOOST_FULL) boost++;

        // The bar has fewer pixels than the tank has units, so most frames while
        // refilling there is nothing to redraw. divu is a fast division for
        // results that fit in 16 bits.
        u16 newBarPixels = divu(boost * (BAR_PIXELS), BOOST_FULL);
        if (newBarPixels != barPixels)
        {
            barPixels = newBarPixels;
            drawBoostBar(barPixels);
        }

        // 3. Describe the new picture. Sprites are small images that can be at
        //    any pixel position, on top of the backgrounds. This only updates a
        //    list in our own memory, so nothing changes on screen yet.
        //    SPRITE_SIZE counts tiles. The 1 after PAL0 is high priority, which
        //    puts the sprite in front of the background tiles.
        VDP_setSprite(PLAYER_SPRITE, x, PLAYER_Y, SPRITE_SIZE(1, 1), TILE_ATTR_FULL(PAL0, 1, 0, 0, PLAYER_TILE));
        //    Which fruit we see is only a matter of which tile number we ask for.
        VDP_setSprite(FRUIT_SPRITE, fruitX, fruitY, SPRITE_SIZE(1, 1), TILE_ATTR_FULL(PAL0, 1, 0, 0, FRUIT_TILES + fruit));

        // The VDP finds sprites by following links from one to the next, starting
        // at sprite 0. So: 0 leads to 1, and a link to 0 means "end of list".
        VDP_setSpriteLink(PLAYER_SPRITE, FRUIT_SPRITE);
        VDP_setSpriteLink(FRUIT_SPRITE, 0);

        // Ask for the 2 sprites to be sent to the VDP at the next safe moment.
        VDP_updateSprites(SPRITE_COUNT, DMA_QUEUE);

        probePlayerX = x;
        probeScore = score;
        probeBoost = boost;
        probeFrame++;

        // 4. Wait until the VDP has finished drawing the current picture. In the
        //    short pause before the next one (the "vertical blank"), SGDK sends
        //    what we queued and reads the controller. This wait is also what
        //    keeps the game at a steady speed.
        SYS_doVBlankProcess();
    }
    return 0;   // never reached: a console game has nothing to return to
}
