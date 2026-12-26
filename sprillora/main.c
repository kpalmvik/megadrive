#include <genesis.h>

// A drawn firework. The map says which tile goes where. For each frame, levels has 16 numbers that
// say how brightly each colour glows, and light says how much the burst lights up the town.
typedef struct {
    const u16 *map;
    const u8 *levels;
    const u8 *light;
    u16 frames;
    u16 width;
    u16 height;
} Shape;

#include "art.h"

#define FIRST_TILE TILE_USER_INDEX
#define PALETTE_SIZE 16

static u16 colours[4 * PALETTE_SIZE];

static void placeBurst(const Shape *shape, u16 palette, u16 column, u16 row) {
    const u16 attributes = TILE_ATTR(palette, FALSE, FALSE, FALSE) + FIRST_TILE;
    for (u16 y = 0; y < shape->height; y++)
        for (u16 x = 0; x < shape->width; x++) {
            const u16 tile = shape->map[y * shape->width + x];
            if (tile) VDP_setTileMapXY(BG_B, attributes + tile, column + x, row + y);
        }
}

// The whole trick. Nothing moves and no pixel is redrawn. Every pixel's colour number says when a
// spark passes it, so giving 15 colours new values makes thousands of pixels fly outwards.
static void lightBurst(const Shape *shape, const u16 *glow, u16 palette, u16 age) {
    const u8 *levels = &shape->levels[age * PALETTE_SIZE];
    u16 *colour = &colours[palette * PALETTE_SIZE];
    for (u16 i = 1; i < PALETTE_SIZE; i++) colour[i] = glow[levels[i]];
}

int main(bool hard) {
    VDP_loadTileData(artTiles, FIRST_TILE, ART_TILE_COUNT, DMA);
    colours[0] = glowColours[RED][0];
    placeBurst(&shapes[PEONY], PAL1, 12, 2);

    u16 age = 0;
    while (TRUE) {
        lightBurst(&shapes[PEONY], glowColours[RED], PAL1, age);
        PAL_setColors(0, colours, 64, DMA_QUEUE);
        if (++age == shapes[PEONY].frames) age = 0;
        SYS_doVBlankProcess();
    }
}
