// The show, in the order the fireworks burst.
static const Firework show[] = {
    // frame, palette, shape, colours, column, row, sound
    {90, PAL1, PEONY, RED, 20, 8, BOOM_BIG},
};

#define FIREWORKS (sizeof(show) / sizeof(show[0]))
#define SHOW_FRAMES 260
