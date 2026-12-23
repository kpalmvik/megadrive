// CATCH THE FRUIT, annotated.
//
// The console has two processors. This file runs on the main one, a 68000.
// The music plays on the other, a Z80, using a sound program from SGDK.
// The picture is drawn by a separate video chip, the VDP. We never draw pixels
// ourselves: we tell the VDP which 8x8 tiles exist and where to show them.

#include <genesis.h>      // SGDK, the Mega Drive library
#include "resources.h"    // generated from resources.res: music_theme, sfx_catch

// The screen is 320x224 pixels. (0, 0) is the top left and y grows downwards.
#define GROUND_Y 200      // top of the player's block
#define SPEED 2           // pixels per frame, so about 120 pixels per second

// Copies of the game state for the automated test, which reads them straight
// from the emulated console's memory. The game itself never uses them.
// "volatile" stops the compiler from removing these seemingly pointless writes.
// u16 is an unsigned 16-bit number, s16 a signed one, u32 an unsigned 32-bit one.
volatile u32 probeMagic;
volatile s16 probePlayerX;
volatile u16 probeScore;
volatile u32 probeFrame;

// ---- Graphics ----
// A tile is 8x8 pixels. Each number below is one row, and each hex digit is one
// pixel: a colour number from 0 to F (15). In sprites, 0 means transparent.
// With one row per line, you can see the shapes in the digits.
static const u32 solidTile[8] = {   // a light blue square with a dark blue edge
    0x11111111,
    0x12222221,
    0x12222221,
    0x12222221,
    0x12222221,
    0x12222221,
    0x12222221,
    0x11111111
};
#define FRUIT_COUNT 5
static const u32 fruitTiles[FRUIT_COUNT][8] = {
    {   // cherry
        0x00000660,
        0x00006060,
        0x00060060,
        0x00600600,
        0x05500550,
        0x54555455,
        0x55555555,
        0x05500550
    },
    {   // banana
        0x000000A0,
        0x00000330,
        0x00000330,
        0x00003330,
        0x00033330,
        0xA0333300,
        0x33333000,
        0x03330000
    },
    {   // orange
        0x00006600,
        0x00066000,
        0x00777700,
        0x07477770,
        0x74777777,
        0x77777777,
        0x07777770,
        0x00777700
    },
    {   // grapes
        0x00006000,
        0x00666600,
        0x08808800,
        0x89889880,
        0x08808800,
        0x00898800,
        0x00088000,
        0x00080000
    },
    {   // strawberry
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

// Turning a number into text is slow here, because every digit takes a division.
// The VDP keeps showing the same tiles until we replace them, so call this only
// when the score has changed, not every frame.
static void drawScore(u16 score)
{
    char text[16];
    sprintf(text, "SCORE %u  ", score);
    VDP_drawText(text, 1, 1);
}

// SGDK sets up the console and then calls main. "hard" says whether the console
// was just switched on (TRUE) or only reset (FALSE). We don't need to know.
int main(bool hard)
{
    // Positions are the top left corner of each object, in pixels.
    s16 x = 152, fruitX = 240, fruitY = 0;
    u16 fruit = 0;   // which of the fruitTiles is falling
    u16 score = 0;

    // ---- Setup, runs once ----

    // Give the colour numbers used in the tiles their actual colours.
    // The console only has 8 levels each of red, green and blue, so these
    // ordinary RGB values are rounded to the nearest colour it can show.
    PAL_setColor(1, RGB24_TO_VDPCOLOR(0x2040A0));   // dark blue
    PAL_setColor(2, RGB24_TO_VDPCOLOR(0x40C0FF));   // light blue
    PAL_setColor(3, RGB24_TO_VDPCOLOR(0xFFC020));   // yellow
    PAL_setColor(4, RGB24_TO_VDPCOLOR(0xFFFFFF));   // white
    PAL_setColor(5, RGB24_TO_VDPCOLOR(0xE02020));   // red
    PAL_setColor(6, RGB24_TO_VDPCOLOR(0x40C040));   // green
    PAL_setColor(7, RGB24_TO_VDPCOLOR(0xFF8000));   // orange
    PAL_setColor(8, RGB24_TO_VDPCOLOR(0x9040C0));   // purple
    PAL_setColor(9, RGB24_TO_VDPCOLOR(0xD090FF));   // light purple
    PAL_setColor(10, RGB24_TO_VDPCOLOR(0xA06020));  // brown, A in the tiles
    PAL_setColor(15, RGB24_TO_VDPCOLOR(0xFFFFFF));  // white, used by SGDK's font

    // Copy the tiles into the VDP's own memory. From here on we refer to them by
    // number. The first few numbers are taken by SGDK, and ours start at
    // TILE_USER_INDEX. DMA is a fast hardware copy.
    VDP_loadTileData(solidTile, TILE_USER_INDEX, 1, DMA);
    // The fruits go right after the block, one tile number each.
    VDP_loadTileData(fruitTiles[0], TILE_USER_INDEX + 1, FRUIT_COUNT, DMA);

    // Draw the ground on background layer B: 40 tiles wide and 2 high, starting
    // at column 0, row 26. Backgrounds are grids of tiles, so these positions
    // count tiles, not pixels: row 26 is pixel 208, right below the player.
    VDP_fillTileMapRect(BG_B, TILE_ATTR_FULL(PAL0, 0, 0, 0, TILE_USER_INDEX), 0, 26, 40, 2);

    // Text is made of tiles too, one per letter, so this is also a tile position.
    VDP_drawText("CATCH THE FRUIT", 12, 2);
    drawScore(score);

    probeMagic = 0x4D444F4B;   // "MDOK" in ASCII: tells the test that setup worked

    // Start the music. The Z80 plays and loops it with no more help from us.
    XGM2_play(music_theme);

    // ---- The game loop ----
    // Each time round is one frame: 60 per second, or 50 on European consoles,
    // where the whole game therefore runs slower.
    while (TRUE)
    {
        // 1. Read the controller. Each button is one bit in "joy", and "&" picks
        //    out the bit we're asking about. 312 is the 320 pixel wide screen
        //    minus the 8 pixel wide block.
        u16 joy = JOY_readJoypad(JOY_1);
        if ((joy & BUTTON_LEFT) && x > 0) x -= SPEED;
        if ((joy & BUTTON_RIGHT) && x < 312) x += SPEED;

        // 2. Update the game. The fruit is caught if it has fallen to the
        //    player's height and they are less than 8 pixels apart sideways,
        //    meaning they overlap.
        fruitY += 2;
        if (fruitY >= GROUND_Y - 8 && abs(fruitX - x) < 8)
        {
            score++;
            drawScore(score);
            // The sound goes on sample channel 2, so it mixes with the music.
            XGM2_playPCM(sfx_catch, sizeof(sfx_catch), SOUND_PCM_CH2);
            fruitY = 0;
            // "% 312" keeps the remainder, giving a random spot from 0 to 311.
            fruitX = random() % 312;
            fruit = random() % FRUIT_COUNT;
        }
        // Missed: the same fruit falls again in the same place, with no penalty.
        else if (fruitY > 224) fruitY = 0;

        // 3. Describe the new picture. Sprites are small images that can be at
        //    any pixel position, on top of the backgrounds. This only updates a
        //    list in our own memory, so nothing changes on screen yet.
        //    SPRITE_SIZE counts tiles. The 1 after PAL0 is high priority, which
        //    puts the sprite in front of the background tiles.
        VDP_setSprite(0, x, GROUND_Y, SPRITE_SIZE(1, 1), TILE_ATTR_FULL(PAL0, 1, 0, 0, TILE_USER_INDEX));
        //    Which fruit we see is only a matter of which tile number we ask for.
        VDP_setSprite(1, fruitX, fruitY, SPRITE_SIZE(1, 1), TILE_ATTR_FULL(PAL0, 1, 0, 0, TILE_USER_INDEX + 1 + fruit));

        // The VDP finds sprites by following links from one to the next, starting
        // at sprite 0. So: 0 leads to 1, and a link to 0 means "end of list".
        VDP_setSpriteLink(0, 1);
        VDP_setSpriteLink(1, 0);

        // Ask for the 2 sprites to be sent to the VDP at the next safe moment.
        VDP_updateSprites(2, DMA_QUEUE);

        probePlayerX = x;
        probeScore = score;
        probeFrame++;

        // 4. Wait until the VDP has finished drawing the current picture. In the
        //    short pause before the next one (the "vertical blank"), SGDK sends
        //    what we queued and reads the controller. This wait is also what
        //    keeps the game at a steady speed.
        SYS_doVBlankProcess();
    }
    return 0;   // never reached: a console game has nothing to return to
}
