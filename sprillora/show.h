// Most fireworks have no twin, so leaving out its column is fine.
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"

// The show, in the order the fireworks burst. Change it freely: `npm test` tells if two of them
// need the same palette at the same time. One palette is one burst, or two of the same kind.
static const Firework show[] = {
    // frame, palette, shape, colours, column, row, sound, twin's column

    // The ship's little rocket writes the title.
    {150, PAL1, TITLE_A, GOLD, 15, 5, SPARKLER},
    {150, PAL2, TITLE_B, GOLD, 24, 5, SILENT},
    {150, PAL3, TITLE_C, GOLD, 34, 5, SILENT},

    // Silence. Then one rocket, one burst.
    {860, PAL1, PEONY, RED, 20, 8, BOOM_BIG},

    // The show builds.
    {1090, PAL2, POMPOM, BLUE, 11, 7, BOOM_SMALL},
    {1160, PAL3, POMPOM, GREEN, 29, 6, BOOM_SMALL},
    {1290, PAL1, WILLOW, GOLD, 20, 6, BOOM_BIG},
    {1440, PAL2, POMPOM, VIOLET, 7, 7, BOOM_SMALL},
    {1480, PAL3, POMPOM, RED, 32, 7, BOOM_SMALL},
    {1600, PAL1, RING, VIOLET, 14, 8, BOOM_BIG},
    {1680, PAL2, PALM, GREEN, 30, 7, BOOM_BIG},
    {1790, PAL3, PEONY, RED_TO_BLUE, 13, 8, BOOM_BIG},
    {1900, PAL1, CROSSETTE, SILVER, 29, 8, BOOM_BIG},
    {1990, PAL2, GLITTER, GOLD, 12, 8, CRACKLE},
    {2080, PAL3, PEONY, BLUE, 28, 8, BOOM_BIG},
    {2190, PAL1, POMPOM, RED, 8, 8, BOOM_SMALL},
    {2222, PAL2, POMPOM, SILVER, 19, 5, BOOM_SMALL},
    {2254, PAL3, POMPOM, BLUE, 31, 8, BOOM_SMALL},
    {2400, PAL1, HEART, RED, 20, 8, BOOM_BIG},
    {2590, PAL2, FOUNTAIN, GOLD_TO_GREEN, 20, 16, BOOM_SMALL},
    {2650, PAL3, POMPOM, VIOLET, 5, 6, BOOM_SMALL, 35},
    {2790, PAL2, RING, GREEN, 11, 8, BOOM_BIG},
    {2830, PAL3, RING, RED, 29, 7, BOOM_BIG},
    {2960, PAL1, WILLOW, SILVER, 20, 6, BOOM_BIG},
    {3080, PAL2, POMPOM, BLUE, 7, 7, BOOM_SMALL, 33},
    {3200, PAL3, PALM, GOLD, 11, 7, BOOM_BIG},
    {3250, PAL2, PALM, RED, 29, 7, BOOM_BIG},
    {3424, PAL1, CROSSETTE, GOLD_TO_GREEN, 20, 8, BOOM_BIG},

    // Everyone thinks it's over. The finale: a new volley two or three times a second.
    {3660, PAL1, FOUNTAIN, GOLD, 20, 16, BOOM_SMALL},
    {3702, PAL2, POMPOM, RED, 4, 6, BOOM_SMALL, 35},
    {3804, PAL2, SALUTE, GREEN, 4, 8, BOOM_BIG, 36},
    {3818, PAL1, POMPOM, SILVER, 20, 4, BOOM_SMALL},
    {3838, PAL3, POMPOM, RED, 20, 13, BOOM_SMALL},
    {3892, PAL2, SALUTE, VIOLET, 4, 8, BOOM_BIG, 36},
    {3916, PAL1, POMPOM, GOLD, 20, 4, BOOM_SMALL},
    {3936, PAL3, POMPOM, GREEN, 20, 13, BOOM_SMALL},
    {3980, PAL2, SALUTE, BLUE, 4, 8, BOOM_BIG, 36},
    {4034, PAL1, SALUTE, SILVER, 20, 8, BOOM_BIG},
    {4068, PAL3, POMPOM, RED, 6, 5, BOOM_SMALL, 34},
    {4084, PAL2, POMPOM, VIOLET, 7, 14, BOOM_SMALL, 33},
    {4122, PAL1, SALUTE, GOLD, 20, 8, BOOM_BIG},
    {4182, PAL2, SALUTE, RED, 4, 8, BOOM_BIG},
    {4211, PAL1, SALUTE, BLUE, 20, 8, BOOM_BIG},
    {4240, PAL3, SALUTE, GREEN, 36, 8, BOOM_SMALL},
    {4269, PAL2, SALUTE, GOLD, 4, 8, BOOM_BIG},
    {4298, PAL1, SALUTE, VIOLET, 20, 8, BOOM_BIG},
    {4327, PAL3, SALUTE, RED, 36, 8, BOOM_SMALL},
    {4356, PAL2, SALUTE, BLUE, 4, 8, BOOM_BIG},
    {4385, PAL1, SALUTE, GOLD, 20, 8, BOOM_BIG},
    {4474, PAL1, SALUTE, SILVER, 20, 8, BOOM_BIG},
    {4478, PAL2, SALUTE, SILVER, 4, 8, BOOM_SMALL, 36},

    // One last breath, and then gold rain over the whole sky.
    {4600, PAL1, WILLOW, GOLD, 20, 6, BOOM_BIG},
    {4612, PAL2, WILLOW, GOLD, 4, 6, BOOM_SMALL, 36},

    // Dark again. Smoke, silence. Then a small rocket rises from the ship, and it starts over.
    {4846, PAL1, SMOKE_CLOUD, GREY, 8, 5, SILENT},
    {4856, PAL2, SMOKE_CLOUD, GREY, 33, 6, SILENT},
    {4880, PAL3, SMOKE_CLOUD, GREY, 21, 11, SILENT},
};

static const CrowdSound crowdSounds[] = {
    {905, OOH}, {1335, OOH}, {2430, CHEER}, {3000, OOH}, {3480, CHEER}, {4650, OOH}, {4750, CHEER},
};

#define FIREWORKS (sizeof(show) / sizeof(show[0]))
#define CROWD_SOUNDS (sizeof(crowdSounds) / sizeof(crowdSounds[0]))

// About 90 seconds. The ripple repeats every 256 frames, so a multiple of that makes every lap equal.
#define SHOW_FRAMES 5376
