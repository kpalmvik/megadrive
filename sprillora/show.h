// The show, in the order the fireworks burst.
static const Firework show[] = {
    // frame, palette, shape, colours, column, row, sound
    {80, PAL1, POMPOM, BLUE, 20, 8, BOOM_SMALL},
    {200, PAL2, WILLOW, GOLD, 20, 6, BOOM_BIG},
    {420, PAL3, RING, VIOLET, 20, 8, BOOM_BIG},
    {550, PAL1, PALM, GREEN, 20, 7, BOOM_BIG},
    {720, PAL2, CROSSETTE, SILVER, 20, 8, BOOM_BIG},
    {850, PAL3, HEART, RED, 20, 8, BOOM_BIG},
    {990, PAL1, GLITTER, GOLD, 20, 8, BOOM_BIG},
    {1130, PAL2, FOUNTAIN, GOLD_TO_GREEN, 20, 16, BOOM_SMALL},
};

#define FIREWORKS (sizeof(show) / sizeof(show[0]))
#define SHOW_FRAMES 1280
