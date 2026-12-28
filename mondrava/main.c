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
#include "stamp.h"

// Vect2D_s16 positions start in the top left corner, and y grows downwards.
#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 224
#define BLOCK_SIZE 8
#define RIGHTMOST_X (SCREEN_WIDTH - BLOCK_SIZE)

// The ship looks bigger than it is. Only the 8x8 pixels in the middle of the hull count,
// so rocks must hit it properly.
#define SHIP_COLUMNS 2
#define SHIP_HULL_ROWS 16
#define SHIP_FLAME_ROWS 8
#define SHIP_ROWS (SHIP_HULL_ROWS + SHIP_FLAME_ROWS)
#define SHIP_MARGIN ((SHIP_HULL_ROWS - BLOCK_SIZE) / 2)
#define TILES_PER_SHIP (SHIP_COLUMNS * SHIP_ROWS / BLOCK_SIZE)
#define PLAYER_START_X ((SCREEN_WIDTH - 2 * BLOCK_SIZE) / 2)
#define PLAYER_START_Y 200
#define PLAYER_HIGHEST_Y (SCREEN_HEIGHT / 2)
#define JUST_ABOVE_SCREEN (-BLOCK_SIZE)

// The game moves once per frame, so speeds are in pixels per frame and times are
// counted in frames. European consoles only show 50 frames per second, and the
// whole game runs slower there.
#define PLAYER_SPEED 2
#define PLAYER_CLIMB_SPEED 1
#define PLAYER_SINK_SPEED 1
#define FALL_SPEED 2
#define SUBPIXELS 256

// The ship climbs one link for each parcel it tows, so the end of the rope stays where
// the ship started. The rope is full when the ship has reached its highest place.
#define ROPE_LINK_LENGTH 11
#define TOWED_MAX ((PLAYER_START_Y - PLAYER_HIGHEST_Y) / ROPE_LINK_LENGTH)

#define ROCK_SIZE 16
#define ROCK_SIDE_TILES (ROCK_SIZE / BLOCK_SIZE)
#define TILES_PER_ROCK (ROCK_SIDE_TILES * ROCK_SIDE_TILES)
#define ROCK_KINDS 3
#define ROCK_COUNT 16
#define GATE_POST_COUNT 2
#define DROP_OFF_HATCH_COLUMNS 3
#define DROP_OFF_HATCH_ROWS 3

// Lost cargo is gone from the screen in a second, so only a few more than a full rope can
// be falling at once.
#define LOST_MAX (TOWED_MAX + 4)

// Customs is a wall across the whole screen with an opening that slides sideways.
#define GATE_ROWS 3
#define GATE_HEIGHT (GATE_ROWS * BLOCK_SIZE)
#define GATE_POST_WIDTH 16
#define GATE_POST_COLUMNS (GATE_POST_WIDTH / BLOCK_SIZE)
#define TILES_PER_GATE_POST (GATE_ROWS * GATE_POST_COLUMNS)

// Backgrounds are grids of tiles, so positions on them count tiles, not pixels.
// The VDP can scroll a background in 20 columns, each two tiles wide.
#define SCROLL_COLUMNS 20
#define SCROLL_COLUMN_TILES 2
#define BACKGROUND_ROWS 32
#define STARS_PER_COLUMN 3

#define SMALL_PARCEL_SIZES 2
#define BIG_PARCEL_SIZE 16
#define BIG_PARCEL_SIDE_TILES (BIG_PARCEL_SIZE / BLOCK_SIZE)
#define TILES_PER_BIG_PARCEL (BIG_PARCEL_SIDE_TILES * BIG_PARCEL_SIDE_TILES)
#define CORNER_FRAME_SIZE 24
#define CORNER_FRAME_SIDE_TILES (CORNER_FRAME_SIZE / BLOCK_SIZE)
#define TILES_PER_CORNER_FRAME (CORNER_FRAME_SIDE_TILES * CORNER_FRAME_SIDE_TILES)

#define STAMP_BLOCK_SIZE 32
#define TILES_PER_STAMP_BLOCK 16
#define DELIVERED_STAMP_BLOCKS (DELIVERED_STAMP_COLUMNS * DELIVERED_STAMP_ROWS)
#define ELSEWHERE_STAMP_BLOCKS (ELSEWHERE_STAMP_COLUMNS * ELSEWHERE_STAMP_ROWS)

#define BUBBLE_SIZE 24
#define BUBBLE_SIDE_TILES (BUBBLE_SIZE / BLOCK_SIZE)
#define TILES_PER_BUBBLE (BUBBLE_SIDE_TILES * BUBBLE_SIDE_TILES)
#define FIRE_SIZE 16
#define FIRE_SIDE_TILES (FIRE_SIZE / BLOCK_SIZE)
#define TILES_PER_FIRE (FIRE_SIDE_TILES * FIRE_SIDE_TILES)
#define FIRE_PICTURES 3
#define MAGNET_WAVES 2
#define SCORE_DIGITS 5
// Everyone likes big numbers, so what counts as 1 is shown as 100.
#define SCORE_ZEROS 2
#define TILES_PER_POINTS (1 + SCORE_ZEROS)
#define MAGNET_WAVE_TILES 2

// Old TVs hide the edges of the picture.
#define CORNER_X 12
#define CORNER_Y 12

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
#define FLOOR_PLATE_TILES 4
#define PLATE_SIZE (FLOOR_PLATE_TILES * BLOCK_SIZE)
#define TILES_PER_PLATE (FLOOR_PLATE_TILES * FLOOR_PLATE_TILES)
#define FLOOR_PLATE_COLUMNS (SCREEN_COLUMNS / FLOOR_PLATE_TILES)
#define FLOOR_PLATE_ROWS (BACKGROUND_ROWS / FLOOR_PLATE_TILES)
#define FLOOR_LETTERS_Y (2 * PLATE_SIZE)
#define STRIPED_ROWS 2
#define PLATE_TURNS 3
#define BAY_SETTLE_FRAMES 24

// How many of each can fly around in the launch tunnel at once.
#define FLYING_PLATES 10
#define TUNNEL_PARCELS 6

// The Z80 counts music frames, always 60 per second, so this is right on 50 Hz
// consoles too. It has to match the part before the loop in theme.mml.
#define THEME_INTRO_BARS 4
#define THEME_BEATS_PER_BAR 4
#define THEME_FRAMES_PER_BEAT 24
#define THEME_FRAMES_PER_BAR (THEME_BEATS_PER_BAR * THEME_FRAMES_PER_BEAT)
#define THEME_INTRO_FRAMES (THEME_INTRO_BARS * THEME_FRAMES_PER_BAR)

// After the intro the theme has six parts of eight bars each, and the flight follows them.
enum { TUNE_PART, HARMONY_PART, BRIDGE_PART, BREAKDOWN_PART, RETURN_PART, CLIMAX_PART, THEME_PART_COUNT };
#define THEME_FRAMES_PER_PART (8 * THEME_FRAMES_PER_BAR)
#define THEME_PART_START(part) (THEME_INTRO_FRAMES + (part) * THEME_FRAMES_PER_PART)

enum { FAR, MIDDLE, NEAR, STAR_DISTANCE_COUNT };

enum { SHORT_FLAMES, NORMAL_FLAMES, LONG_FLAMES, FLAME_LENGTH_COUNT };

enum { RED_PARCEL, BLUE_PARCEL, YELLOW_PARCEL, GREEN_PARCEL, PARCEL_KIND_COUNT };
#define NO_PARCEL PARCEL_KIND_COUNT

// The ordered parcel falls again and again until you have it. The others are just there.
#define STRAYS_MAX 3
enum { ORDERED_PARCEL, STRAY_PARCEL, FALLING_COUNT = STRAY_PARCEL + STRAYS_MAX };

// What three in a row of each colour give the ship.
enum { FIRE = RED_PARCEL, SHIELD = BLUE_PARCEL, HATCH_CALL = YELLOW_PARCEL, MAGNET = GREEN_PARCEL };

#define ORDER_MAX 8

// Everything delivered on the whole journey ends up in one pile.
#define JOURNEY_FLIGHTS 7
#define DROP_OFFS_MAX 2
#define CALLED_HATCHES_MAX 3
#define HANDOVERS_MAX (DROP_OFFS_MAX + CALLED_HATCHES_MAX + 1)
#define PILE_MAX (JOURNEY_FLIGHTS * HANDOVERS_MAX * TOWED_MAX)
#define RAIN_MAX 16

// The sound driver can mix three samples, one per channel, with the music. The
// drums use channel 1. A new sample cuts off the last one on the same channel.
#define CATCH_CHANNEL SOUND_PCM_CH2
#define CUT_CHANNEL SOUND_PCM_CH3
#define DELIVERY_CHANNEL SOUND_PCM_CH2
#define POWER_CHANNEL SOUND_PCM_CH2
#define BOUNCE_CHANNEL SOUND_PCM_CH3

enum
{
    CORNER_PICTURE_SPRITE,
    CORNER_FRAME_SPRITE,
    PLAYER_SPRITE,
    FALLING_SPRITES,
    TOWED_SPRITES = FALLING_SPRITES + FALLING_COUNT,
    ROPE_KNOT_SPRITES = TOWED_SPRITES + TOWED_MAX,
    LOST_SPRITES = ROPE_KNOT_SPRITES + TOWED_MAX,
    LOST_KNOT_SPRITES = LOST_SPRITES + LOST_MAX,
    TUNNEL_PARCEL_SPRITES = LOST_KNOT_SPRITES + LOST_MAX,
    PLATE_SPRITES = TUNNEL_PARCEL_SPRITES + TUNNEL_PARCELS,
    LOOSE_LETTER_SPRITES = PLATE_SPRITES + FLYING_PLATES,
    MAGNET_WAVE_SPRITES = LOOSE_LETTER_SPRITES + TITLE_LENGTH,
    SCORE_SPRITES = MAGNET_WAVE_SPRITES + MAGNET_WAVES,
    SPRITE_COUNT = SCORE_SPRITES + SCORE_DIGITS,

    // Only flights without an order have powers, and they have no parcel in the corner.
    BUBBLE_SPRITE = CORNER_FRAME_SPRITE,

    // The rocks come when the tunnel is gone, and the platform when the rocks are gone, so
    // they can use the same sprites. But parcels also drop into hatches among the rocks.
    ROCK_SPRITES = TUNNEL_PARCEL_SPRITES,
    TICK_SPRITES = TUNNEL_PARCEL_SPRITES,
    LIST_SPRITES = TICK_SPRITES + ORDER_MAX,
    DROPPED_SPRITES = LIST_SPRITES + ORDER_MAX,
    GATE_POST_SPRITES = ROCK_SPRITES + ROCK_COUNT,

    // The pile and the stamp come when the flight is over, so they can use any of them.
    RAIN_SPRITES = 0,
    DELIVERED_SPRITES = 0,
    ELSEWHERE_SPRITES = DELIVERED_SPRITES + DELIVERED_STAMP_BLOCKS
};
_Static_assert(DROPPED_SPRITES + TOWED_MAX <= SPRITE_COUNT, "The handover must fit among the tunnel's sprites");
_Static_assert(DROPPED_SPRITES >= ROCK_SPRITES + ROCK_COUNT, "Rocks and dropped parcels are on screen together");
_Static_assert(GATE_POST_SPRITES + GATE_POST_COUNT <= SPRITE_COUNT, "The rocks and the customs gate must fit among the tunnel's sprites");
_Static_assert(SPRITE_COUNT <= SAT_MAX_SIZE, "The VDP only has room for 80 sprites");

enum { PAPER_PLAIN, PAPER_EDGE, PAPER_LINE, PAPER_TILE_COUNT };
enum { FLOOR_PLAIN, FLOOR_CORNER, FLOOR_TOP, FLOOR_LEFT, FLOOR_SCRATCH, FLOOR_RUST, FLOOR_STRIPES, FLOOR_HATCH, FLOOR_ARROW, FLOOR_BARRIER, FLOOR_TILE_COUNT };
#define ALPHABET_LENGTH 26

// Tiles are numbered by their place in the VDP's memory. SGDK's own come first.
enum
{
    PLAYER_TILES = TILE_USER_INDEX,
    PARCEL_TILES = PLAYER_TILES + FLAME_LENGTH_COUNT * TILES_PER_SHIP,
    STAR_TILES = PARCEL_TILES + PARCEL_KIND_COUNT,
    ROPE_KNOT_TILE = STAR_TILES + STAR_DISTANCE_COUNT,
    ROCK_TILES = ROPE_KNOT_TILE + 1,
    BIG_PARCEL_TILES = ROCK_TILES + ROCK_KINDS * TILES_PER_ROCK,
    PLATFORM_PICTURE_TILES = BIG_PARCEL_TILES + PARCEL_KIND_COUNT * TILES_PER_BIG_PARCEL,
    CORNER_FRAME_TILES = PLATFORM_PICTURE_TILES + TILES_PER_BIG_PARCEL,
    TICK_TILE = CORNER_FRAME_TILES + TILES_PER_CORNER_FRAME,
    SMALL_PARCEL_TILES = TICK_TILE + 1,
    BUBBLE_TILES = SMALL_PARCEL_TILES + PARCEL_KIND_COUNT * SMALL_PARCEL_SIZES,
    FIRE_TILES = BUBBLE_TILES + TILES_PER_BUBBLE,
    MAGNET_WAVE_TILE = FIRE_TILES + FIRE_PICTURES * TILES_PER_FIRE,
    SPLINTER_TILE = MAGNET_WAVE_TILE + MAGNET_WAVE_TILES,
    POINTS_TILES = SPLINTER_TILE + 1,
    LETTER_TILES = POINTS_TILES + TOWED_MAX * TILES_PER_POINTS,
    FLOOR_TILES = LETTER_TILES + LETTER_COUNT * TILES_PER_LETTER,
    PLATE_TILES = FLOOR_TILES + FLOOR_TILE_COUNT,
    GATE_POST_TILES = PLATE_TILES + PLATE_TURNS * TILES_PER_PLATE,
    PAPER_TILES = GATE_POST_TILES + TILES_PER_GATE_POST,
    PAPER_LETTER_TILES = PAPER_TILES + PAPER_TILE_COUNT,
    DELIVERED_STAMP_TILES = PAPER_LETTER_TILES + ALPHABET_LENGTH,
    ELSEWHERE_STAMP_TILES = DELIVERED_STAMP_TILES + DELIVERED_STAMP_BLOCKS * TILES_PER_STAMP_BLOCK,
    FIRST_FREE_TILE = ELSEWHERE_STAMP_TILES + ELSEWHERE_STAMP_BLOCKS * TILES_PER_STAMP_BLOCK
};

// SGDK works out how much room there is when the game starts, so this number is measured.
#define ROOM_FOR_TILES 1425
_Static_assert(FIRST_FREE_TILE - TILE_USER_INDEX <= ROOM_FOR_TILES, "The VDP's memory is full");

// The VDP has four palettes. The game uses the first, and the title the others. When
// the title is over, the launch tunnel takes two of them and the last one turns white. In the end, the
// pile takes over the letters' palette.
#define STILL_LETTER_PALETTE PAL1
#define EVEN_LETTER_GLINT_PALETTE PAL2
#define ODD_LETTER_GLINT_PALETTE PAL3
#define PAINT_PALETTE STILL_LETTER_PALETTE
#define PILE_PALETTE STILL_LETTER_PALETTE
#define FLOOR_PALETTE PAL2
#define WHITE_PALETTE PAL3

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
    COLOR_BLUE = 0x7,
    COLOR_DARK_YELLOW = 0x8,
    COLOR_DARK_RED = 0x9,
    COLOR_DARK_GREEN = 0xA,
    COLOR_DARK_GREY = 0xB,
    COLOR_GREY = 0xC,
    COLOR_DEEP_BLUE = 0xD,
    COLOR_LIGHT_GREY = 0xE,
    COLOR_SGDK_FONT = 0xF
};

// Copies of the game state for automated tests, which read them straight from the
// emulated console's memory. The game itself never uses them. "volatile" stops the
// compiler from removing these seemingly pointless writes.
#define PROBE_SETUP_DONE 0x4D444F4B   // "MDOK" in ASCII
volatile u32 probeMagic;
volatile s16 probePlayerX;
volatile s16 probePlayerY;
volatile s16 probeParcelX;
volatile s16 probeParcelY;
volatile u16 probeOrderCount;
volatile u16 probeMissingKind;
volatile u16 probeFlightNumber;
volatile u16 probeIsHandover;
volatile u16 probeIsDropOff;
volatile s16 probeHatchX;
volatile s16 probeHatchY;
volatile u16 probeHatchWidth;
volatile u16 probeDeliveredCount;
volatile u16 probeTickedCount;
volatile u16 probeStampCount;
volatile u16 probePileCount;
volatile u16 probeJourneyCount;
volatile u16 probeTowedCount;
volatile s16 probeRopeEndX;
volatile u16 probeHitCount;
volatile u16 probeLostCount;
volatile u16 probeEndCatchCount;
volatile u16 probeSavedCount;
volatile u16 probeLooseCount;
volatile u16 probeGateCount;
volatile u16 probeMusicTime;
volatile u16 probeBounceCount;
volatile u16 probeSplitCount;
volatile u16 probeCalledHatchCount;
volatile u16 probeNewPowerCount;
volatile u16 probeScore;
volatile u32 probeFrame;
// Where the order, the rope and the rocks are, for a simulated pilot.
const void* volatile probeOrder;
const void* volatile probeRope;
const void* volatile probeRocks;
const void* volatile probeLoose;
const void* volatile probeFalling;
const void* volatile probeGate;
const void* volatile probePowers;

// ---- Graphics ----

// A tile is 8x8 pixels. Each number is one row and each hex digit is one pixel, so
// you can see the shapes in the digits.
//
// Mondrava's ship is an old freighter, mended with whatever was lying around. The last
// eight rows are the flames.
static const u32 shipPicture[SHIP_ROWS][SHIP_COLUMNS] = {
    { 0x00000BBB, 0xBBB00000 },
    { 0x0000BE44, 0x44EB0000 },
    { 0x0000B422, 0x224B0000 },
    { 0x0000B421, 0x124B0000 },
    { 0x000BBBBB, 0xBBBBB000 },
    { 0x00BEEEEE, 0xBCCCCB00 },
    { 0xBBBE33EE, 0xBCCCCBBB },
    { 0xBEBE33EE, 0xBC88CBEB },
    { 0xBCBEEEEE, 0xBC88CBCB },
    { 0xBCBBBBBB, 0xBBBBBBCB },
    { 0xBCBCCCCB, 0xEE9EEBCB },
    { 0xBCBCCCCB, 0xE999EBCB },
    { 0xBCBC8CCB, 0xEE9EEBCB },
    { 0xBBBBBBBB, 0xBBBBBBBB },
    { 0x0BB000BB, 0xBB000BB0 },
    { 0x0BB0000B, 0xB0000BB0 },
    { 0x04400000, 0x00000440 },
    { 0x04300000, 0x00000340 },
    { 0x03300000, 0x00000330 },
    { 0x03300000, 0x00000330 },
    { 0x03800000, 0x00000830 },
    { 0x03800000, 0x00000830 },
    { 0x00800000, 0x00000800 },
    { 0x00800000, 0x00000800 }
};

// Each colour also has its own mark: tape, string, a strap or a label. Red and green
// look almost the same to many colour-blind players, so their marks differ the most.
static const u32 parcelTiles[PARCEL_KIND_COUNT][8] = {
    [RED_PARCEL] = {
        0x55445559,
        0x55445559,
        0x55445559,
        0x55445559,
        0x55445559,
        0x55445559,
        0x55445559,
        0x99999999
    },
    [BLUE_PARCEL] = {
        0x7774777D,
        0x7774777D,
        0x7774777D,
        0x4444444D,
        0x7774777D,
        0x7774777D,
        0x7774777D,
        0xDDDDDDDD
    },
    [YELLOW_PARCEL] = {
        0x33333BB8,
        0x3333BB38,
        0x333BB338,
        0x33BB3338,
        0x3BB33338,
        0xBB333338,
        0xB3333338,
        0x88888888
    },
    [GREEN_PARCEL] = {
        0x6666666A,
        0x6666666A,
        0x6644466A,
        0x6644466A,
        0x6644466A,
        0x6666666A,
        0x6666666A,
        0xAAAAAAAA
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

// It surrounds a parcel, so the middle of it never shows. The ship flies upwards, so the flames
// lean downwards.
static const u32 firePictures[FIRE_PICTURES][FIRE_SIZE][FIRE_SIDE_TILES] = {
    {
        { 0x00050000, 0x00000000 },
        { 0x00090000, 0x00000000 },
        { 0x00003333, 0x33333500 },
        { 0x00093333, 0x33333590 },
        { 0x09533333, 0x33333500 },
        { 0x05333333, 0x33339000 },
        { 0x00953333, 0x33339000 },
        { 0x00003333, 0x33335900 },
        { 0x00093333, 0x33333590 },
        { 0x00533333, 0x33333590 },
        { 0x95333333, 0x33330000 },
        { 0x00053333, 0x33330000 },
        { 0x00005335, 0x93355900 },
        { 0x00009539, 0x05393350 },
        { 0x09530950, 0x09503590 },
        { 0x05330090, 0x00909000 }
    },
    {
        { 0x00000000, 0x00000000 },
        { 0x00000000, 0x00003500 },
        { 0x00953333, 0x33333590 },
        { 0x09533333, 0x33339000 },
        { 0x00533333, 0x33330000 },
        { 0x00003333, 0x33339000 },
        { 0x00093333, 0x33333590 },
        { 0x00533333, 0x33333590 },
        { 0x95333333, 0x33335000 },
        { 0x00533333, 0x33330000 },
        { 0x00003333, 0x33339000 },
        { 0x00003333, 0x33333590 },
        { 0x00533593, 0x33953590 },
        { 0x05335905, 0x35099000 },
        { 0x00539009, 0x59000000 },
        { 0x00090000, 0x90009000 }
    },
    {
        { 0x00000000, 0x00005900 },
        { 0x00530000, 0x00005000 },
        { 0x09533333, 0x33330000 },
        { 0x00093333, 0x33339000 },
        { 0x00003333, 0x33333590 },
        { 0x00053333, 0x33333590 },
        { 0x09533333, 0x33333500 },
        { 0x09533333, 0x33330000 },
        { 0x00093333, 0x33330000 },
        { 0x00003333, 0x33335900 },
        { 0x00533333, 0x33333359 },
        { 0x05333333, 0x33335900 },
        { 0x05339359, 0x35330000 },
        { 0x00090590, 0x59539000 },
        { 0x00000900, 0x90953590 },
        { 0x00050000, 0x00093359 }
    }
};

static const u32 magnetWaveTiles[MAGNET_WAVE_TILES][8] = {
    {
        0x00000000,
        0x00600000,
        0x00660000,
        0x00066000,
        0x00066000,
        0x00006600,
        0x00006600,
        0x000066A0
    },
    {
        0x000066A0,
        0x00006600,
        0x00006600,
        0x00066000,
        0x00066000,
        0x00660000,
        0x00600000,
        0x00000000
    }
};

static const u32 splinterTile[8] = {
    0x00044000,
    0x004EEE00,
    0x04EEECC0,
    0x4EEECCB0,
    0x0EECCCBB,
    0x00CCCBBB,
    0x000CBBB0,
    0x0000BB00
};

static const u32 bubblePicture[BUBBLE_SIZE][BUBBLE_SIDE_TILES] = {
    { 0x00000000, 0x00042000, 0x00000000 },
    { 0x00000004, 0x44442222, 0x20000000 },
    { 0x00000444, 0x00000000, 0x22200000 },
    { 0x00004400, 0x00000000, 0x00220000 },
    { 0x00044004, 0x00000000, 0x00022000 },
    { 0x00440040, 0x00000000, 0x00002200 },
    { 0x00400400, 0x00000000, 0x00000200 },
    { 0x04400400, 0x00000000, 0x00000220 },
    { 0x04000000, 0x00000000, 0x00000020 },
    { 0x04000000, 0x00000000, 0x00000020 },
    { 0x04000000, 0x00000000, 0x00000020 },
    { 0x44000000, 0x00000000, 0x00000022 },
    { 0x22000000, 0x00000000, 0x00000022 },
    { 0x02000000, 0x00000000, 0x00000020 },
    { 0x02000000, 0x00000000, 0x00000020 },
    { 0x02000000, 0x00000000, 0x00000020 },
    { 0x02200000, 0x00000000, 0x00000220 },
    { 0x00200000, 0x00000000, 0x00000200 },
    { 0x00220000, 0x00000000, 0x00002200 },
    { 0x00022000, 0x00000000, 0x00022000 },
    { 0x00002200, 0x00000000, 0x00220000 },
    { 0x00000222, 0x00000000, 0x22200000 },
    { 0x00000002, 0x22222222, 0x20000000 },
    { 0x00000000, 0x00022000, 0x00000000 }
};

static const u32 tickTile[8] = {
    0x00000011,
    0x00000141,
    0x00001441,
    0x11014410,
    0x14144100,
    0x14441000,
    0x01410000,
    0x00100000
};

// A row of a rock is two tiles wide, so it takes two numbers. The light comes from the top
// left.
static const u32 rockPictures[ROCK_KINDS][ROCK_SIZE][ROCK_SIDE_TILES] = {
    {
        { 0x00000444, 0x44000000 },
        { 0x00004EEE, 0xE4E00000 },
        { 0x0004EEEE, 0xEEEC0000 },
        { 0x0004EEEE, 0xBECCC000 },
        { 0x004EEEBB, 0xBBCCC000 },
        { 0x04EEEBBB, 0xBCCCCB00 },
        { 0x04EEEBCB, 0xCCCCCB00 },
        { 0x04EEEECC, 0xCCCCCBB0 },
        { 0x04EEECCC, 0xBBBCCBBB },
        { 0x0EECCCCC, 0xBBCCBBBB },
        { 0x00CCCCCC, 0xBCCBBBBB },
        { 0x00CCCCCC, 0xCBBBBBBB },
        { 0x000CCCCC, 0xBBBBBBB0 },
        { 0x0000CCCB, 0xBBBBBB00 },
        { 0x0000BBBB, 0xBB000000 },
        { 0x000000B0, 0x00000000 }
    },
    {
        { 0x00000000, 0x00000000 },
        { 0x00000444, 0x44EC0000 },
        { 0x00044EEE, 0xEEECC000 },
        { 0x004EEEEE, 0xEECCCC00 },
        { 0x004EEEEE, 0xECCCCC00 },
        { 0x004BBBEE, 0xECCCCCB0 },
        { 0x04BBBCCE, 0xCCCCCCB0 },
        { 0x04BBCCCC, 0xCCCCCBB0 },
        { 0x04ECCCCC, 0xCCCCCBBB },
        { 0x0EECCCBB, 0xCCCCBBBB },
        { 0x0CCCCBBB, 0xBCBBBBBB },
        { 0x0CCCBBBB, 0xBBBBBBB0 },
        { 0x0CCCCBCC, 0xBBBBBB00 },
        { 0x00CCCCBB, 0xBB000000 },
        { 0x000CCBBB, 0x00000000 },
        { 0x00000000, 0x00000000 }
    },
    {
        { 0x00000000, 0x44EE0000 },
        { 0x00000004, 0xEEECC000 },
        { 0x0000444E, 0xEEECCC00 },
        { 0x044EEEEE, 0xEECCCC00 },
        { 0x04EEEEEE, 0xECCCCC00 },
        { 0x04EEEEEE, 0xCCCCCC00 },
        { 0x04EEEEBB, 0xBCCCCC00 },
        { 0x04EEEEBB, 0xCCCCCBB0 },
        { 0x04EEBBBB, 0xCCCCBBB0 },
        { 0x00ECBBBC, 0xCCCBBBB0 },
        { 0x00CCBBBB, 0xCCBBBB00 },
        { 0x00CCBBBC, 0xCCBBBB00 },
        { 0x00CCCCCC, 0xBBBBB000 },
        { 0x000CCCCB, 0xBBBBB000 },
        { 0x0000BBBB, 0xBBBB0000 },
        { 0x000000BB, 0xBBB00000 }
    }
};

// The company's platform, with the hatch in the middle.
static const u32 platformPicture[BIG_PARCEL_SIZE][BIG_PARCEL_SIDE_TILES] = {
    { 0xBBBBBBBB, 0xBBBBBBBB },
    { 0xBEEEEEEE, 0xEEEEEEEB },
    { 0xBECCCCCC, 0xCCCCCCBB },
    { 0xBEC33BB3, 0x3BB33CBB },
    { 0xBEC3BBBB, 0xBBBB3CBB },
    { 0xBECBBBBB, 0xBBBBBCBB },
    { 0xBECBBBBB, 0xBBBBBCBB },
    { 0xBEC3BBBB, 0xBBBB3CBB },
    { 0xBEC3BBBB, 0xBBBB3CBB },
    { 0xBECBBBBB, 0xBBBBBCBB },
    { 0xBECBBBBB, 0xBBBBBCBB },
    { 0xBEC3BBBB, 0xBBBB3CBB },
    { 0xBEC33BB3, 0x3BB33CBB },
    { 0xBECCCCCC, 0xCCCCCCBB },
    { 0xBEBBBBBB, 0xBBBBBBBB },
    { 0xBBBBBBBB, 0xBBBBBBBB }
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
    },
    [FLOOR_HATCH] = {
        0x11111111,
        0x11111111,
        0x11111111,
        0x11111111,
        0x11111111,
        0x11111111,
        0x11111111,
        0x11111111
    },
    [FLOOR_ARROW] = {
        0x22222244,
        0x22222444,
        0x22224444,
        0x22244442,
        0x22444422,
        0x24444222,
        0x44442222,
        0x44422222
    },
    [FLOOR_BARRIER] = {
        0xAAAA7777,
        0xAAA7777A,
        0xAA7777AA,
        0xA7777AAA,
        0x7777AAAA,
        0x777AAAA7,
        0x77AAAA77,
        0x7AAAA777
    }
};

// Also in the floor's palette: 7 is paper, 8 a line on it, 9 ink and A the red of customs.
static const u32 paperTiles[PAPER_TILE_COUNT][8] = {
    [PAPER_PLAIN] = {
        0x77777777,
        0x77777777,
        0x77777777,
        0x77777777,
        0x77777777,
        0x77777777,
        0x77777777,
        0x77777777
    },
    [PAPER_EDGE] = {
        0x70000007,
        0x77000077,
        0x77700777,
        0x77777777,
        0x77777777,
        0x77777777,
        0x77777777,
        0x77777777
    },
    [PAPER_LINE] = {
        0x77777777,
        0x77777777,
        0x77777777,
        0x88888888,
        0x77777777,
        0x77777777,
        0x77777777,
        0x77777777
    }
};

#define PAPER_COLOR 0x7
#define INK_COLOR 0x9

// The console only has 8 levels each of red, green and blue, so these ordinary RGB
// values are rounded to the nearest colour it can show.
static const u16 gameColors[16] = {
    [COLOR_DARK_BLUE] = RGB24_TO_VDPCOLOR(0x2040A0),
    [COLOR_LIGHT_BLUE] = RGB24_TO_VDPCOLOR(0x40C0FF),
    [COLOR_YELLOW] = RGB24_TO_VDPCOLOR(0xFFDB00),
    [COLOR_WHITE] = RGB24_TO_VDPCOLOR(0xFFFFFF),
    [COLOR_RED] = RGB24_TO_VDPCOLOR(0xFF2424),
    [COLOR_GREEN] = RGB24_TO_VDPCOLOR(0x24B624),
    [COLOR_BLUE] = RGB24_TO_VDPCOLOR(0x2449FF),
    [COLOR_DARK_YELLOW] = RGB24_TO_VDPCOLOR(0xB66D00),
    [COLOR_DARK_RED] = RGB24_TO_VDPCOLOR(0x920000),
    [COLOR_DARK_GREEN] = RGB24_TO_VDPCOLOR(0x006D24),
    [COLOR_DARK_GREY] = RGB24_TO_VDPCOLOR(0x404040),
    [COLOR_GREY] = RGB24_TO_VDPCOLOR(0x808080),
    [COLOR_DEEP_BLUE] = RGB24_TO_VDPCOLOR(0x002492),
    [COLOR_LIGHT_GREY] = RGB24_TO_VDPCOLOR(0xB6B692),
    [COLOR_SGDK_FONT] = RGB24_TO_VDPCOLOR(0xFFFFFF)
};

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
    [16 + 6] = RGB24_TO_VDPCOLOR(0x6D4924),
    [16 + PAPER_COLOR] = RGB24_TO_VDPCOLOR(0xFFFFDB),
    [16 + 8] = RGB24_TO_VDPCOLOR(0xB6B692),
    [16 + INK_COLOR] = RGB24_TO_VDPCOLOR(0x242449),
    [16 + 0xA] = RGB24_TO_VDPCOLOR(0xDB2424)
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

static void loadShipTiles(void)
{
    static const u8 flameRows[FLAME_LENGTH_COUNT] = { 3, 6, 8 };
    for (u16 length = 0; length < FLAME_LENGTH_COUNT; length++)
    {
        u32 tiles[SHIP_COLUMNS][SHIP_ROWS / 8][8];
        for (u16 y = 0; y < SHIP_ROWS; y++)
        {
            bool isBurntOut = y >= SHIP_HULL_ROWS + flameRows[length];
            for (u16 column = 0; column < SHIP_COLUMNS; column++) tiles[column][y / 8][y % 8] = isBurntOut ? 0 : shipPicture[y][column];
        }
        VDP_loadTileData(tiles[0][0], PLAYER_TILES + length * TILES_PER_SHIP, TILES_PER_SHIP, DMA);
    }
}

static void loadRockTiles(void)
{
    for (u16 kind = 0; kind < ROCK_KINDS; kind++)
    {
        u32 tiles[ROCK_SIDE_TILES][ROCK_SIDE_TILES][8];
        for (u16 y = 0; y < ROCK_SIZE; y++)
            for (u16 column = 0; column < ROCK_SIDE_TILES; column++)
                tiles[column][y / 8][y % 8] = rockPictures[kind][y][column];
        VDP_loadTileData(tiles[0][0], ROCK_TILES + kind * TILES_PER_ROCK, TILES_PER_ROCK, DMA);
    }
}

static u32 doublePixels(u16 row)
{
    u32 wide = 0;
    for (s16 shift = 12; shift >= 0; shift -= 4) wide = wide << 8 | ((row >> shift) & 0xF) * 0x11;
    return wide;
}

// The parcels again, twice as big, for the company's orders.
static void loadBigParcelTiles(void)
{
    for (u16 kind = 0; kind < PARCEL_KIND_COUNT; kind++)
    {
        u32 tiles[BIG_PARCEL_SIDE_TILES][BIG_PARCEL_SIDE_TILES][8];
        for (u16 y = 0; y < BIG_PARCEL_SIZE; y++)
        {
            u32 row = parcelTiles[kind][y / 2];
            tiles[0][y / 8][y % 8] = doublePixels(row >> 16);
            tiles[1][y / 8][y % 8] = doublePixels(row);
        }
        VDP_loadTileData(tiles[0][0], BIG_PARCEL_TILES + kind * TILES_PER_BIG_PARCEL, TILES_PER_BIG_PARCEL, DMA);
    }
}

// And again, smaller and smaller, for falling through the hatch.
static void loadSmallParcelTiles(void)
{
    static const u8 sizes[SMALL_PARCEL_SIZES] = { 6, 3 };
    for (u16 kind = 0; kind < PARCEL_KIND_COUNT; kind++)
    {
        for (u16 i = 0; i < SMALL_PARCEL_SIZES; i++)
        {
            u16 size = sizes[i];
            u16 edge = (BLOCK_SIZE - size) / 2;
            u32 tile[8] = { 0 };
            for (u16 y = 0; y < size; y++)
                for (u16 x = 0; x < size; x++)
                {
                    u32 pixel = (parcelTiles[kind][y * BLOCK_SIZE / size] >> (28 - 4 * (x * BLOCK_SIZE / size))) & 0xF;
                    tile[edge + y] |= pixel << (28 - 4 * (edge + x));
                }
            VDP_loadTileData(tile, SMALL_PARCEL_TILES + kind * SMALL_PARCEL_SIZES + i, 1, DMA);
        }
    }
}

// The tiles of a sprite go down each column first.
static void loadSpritePicture(const u32* picture, u16 sideTiles, u16 firstTile)
{
    for (u16 column = 0; column < sideTiles; column++)
        for (u16 row = 0; row < sideTiles; row++)
        {
            u32 tile[8];
            for (u16 y = 0; y < 8; y++) tile[y] = picture[(row * 8 + y) * sideTiles + column];
            VDP_loadTileData(tile, firstTile + column * sideTiles + row, 1, DMA);
        }
}

static void loadPowerTiles(void)
{
    loadSpritePicture(bubblePicture[0], BUBBLE_SIDE_TILES, BUBBLE_TILES);
    for (u16 i = 0; i < FIRE_PICTURES; i++) loadSpritePicture(firePictures[i][0], FIRE_SIDE_TILES, FIRE_TILES + i * TILES_PER_FIRE);
    VDP_loadTileData(magnetWaveTiles[0], MAGNET_WAVE_TILE, MAGNET_WAVE_TILES, DMA);
    VDP_loadTileData(splinterTile, SPLINTER_TILE, 1, DMA);
}

static void loadCornerTiles(void)
{
    u32 picture[BIG_PARCEL_SIDE_TILES][BIG_PARCEL_SIDE_TILES][8];
    for (u16 y = 0; y < BIG_PARCEL_SIZE; y++)
        for (u16 column = 0; column < BIG_PARCEL_SIDE_TILES; column++)
            picture[column][y / 8][y % 8] = platformPicture[y][column];
    VDP_loadTileData(picture[0][0], PLATFORM_PICTURE_TILES, TILES_PER_BIG_PARCEL, DMA);

    u32 frame[CORNER_FRAME_SIDE_TILES][CORNER_FRAME_SIDE_TILES][8];
    for (u16 y = 0; y < CORNER_FRAME_SIZE; y++)
    {
        bool isEdge = y == 0 || y == CORNER_FRAME_SIZE - 1;
        frame[0][y / 8][y % 8] = isEdge ? 0x0EEEEEEE : 0xEBBBBBBB;
        frame[1][y / 8][y % 8] = isEdge ? 0xEEEEEEEE : 0xBBBBBBBB;
        frame[2][y / 8][y % 8] = isEdge ? 0xEEEEEEE0 : 0xBBBBBBBE;
    }
    VDP_loadTileData(frame[0][0], CORNER_FRAME_TILES, TILES_PER_CORNER_FRAME, DMA);
}

static u16 plateTile(u16 column, u16 row)
{
    bool isLeft = column % FLOOR_PLATE_TILES == 0;
    bool isTop = row % FLOOR_PLATE_TILES == 0;
    if (isLeft && isTop) return FLOOR_CORNER;
    if (isLeft) return FLOOR_LEFT;
    return isTop ? FLOOR_TOP : FLOOR_PLAIN;
}

// One of the floor's plates as a sprite, squashed to three heights by skipping rows.
static void loadPlateTiles(void)
{
    static const u8 heights[PLATE_TURNS] = { PLATE_SIZE, 18, 6 };
    for (u16 turn = 0; turn < PLATE_TURNS; turn++)
    {
        u32 tiles[FLOOR_PLATE_TILES][FLOOR_PLATE_TILES][8];
        memset(tiles, 0, sizeof(tiles));
        for (u16 i = 0; i < heights[turn]; i++)
        {
            u16 from = i * PLATE_SIZE / heights[turn];
            u16 to = (PLATE_SIZE - heights[turn]) / 2 + i;
            for (u16 column = 0; column < FLOOR_PLATE_TILES; column++)
                tiles[column][to / 8][to % 8] = floorTiles[plateTile(column, from / 8)][from % 8];
        }
        VDP_loadTileData(tiles[0][0], PLATE_TILES + turn * TILES_PER_PLATE, TILES_PER_PLATE, DMA);
    }
}

static void loadGatePostTiles(void)
{
    for (u16 i = 0; i < TILES_PER_GATE_POST; i++) VDP_loadTileData(floorTiles[FLOOR_BARRIER], GATE_POST_TILES + i, 1, DMA);
}

// SGDK's letters are packed in the ROM, and their pixels are either 0 or F.
extern const TileSet font_default;
static const u32* letterPicture(const TileSet* font, char letter)
{
    return &font->tiles[(letter - ' ') * 8];
}

static u32 fillWith(u32 pixels, u16 color)
{
    return pixels & (color * 0x11111111u);
}

static void loadPaperLetterTiles(const TileSet* font)
{
    for (u16 letter = 0; letter < ALPHABET_LENGTH; letter++)
    {
        const u32* original = letterPicture(font, 'A' + letter);
        u32 tile[8];
        for (u16 y = 0; y < 8; y++) tile[y] = fillWith(original[y], INK_COLOR) | fillWith(~original[y], PAPER_COLOR);
        VDP_loadTileData(tile, PAPER_LETTER_TILES + letter, 1, DMA);
    }
}

// The points fly past stripes, floor and stars, so they have a shadow: the same digit again, one
// pixel to the right and one down.
static void loadShadedDigit(const TileSet* font, char digit, u16 tile)
{
    const u32* original = letterPicture(font, digit);
    u32 shaded[8];
    for (u16 y = 0; y < 8; y++)
    {
        u32 shadow = (original[y] >> 4) | (y == 0 ? 0 : original[y - 1] >> 4);
        shaded[y] = fillWith(original[y], COLOR_WHITE) | fillWith(shadow & ~original[y], COLOR_DARK_BLUE);
    }
    VDP_loadTileData(shaded, tile, 1, DMA);
}

// 100, 200 and so on up to 800.
static void loadPointsTiles(const TileSet* font)
{
    for (u16 i = 0; i < TOWED_MAX; i++)
    {
        u16 tile = POINTS_TILES + i * TILES_PER_POINTS;
        loadShadedDigit(font, '1' + i, tile);
        for (u16 zero = 1; zero <= SCORE_ZEROS; zero++) loadShadedDigit(font, '0', tile + zero);
    }
}

static void loadTextTiles(void)
{
    TileSet* font = unpackTileSet(&font_default, NULL);
    loadPaperLetterTiles(font);
    loadPointsTiles(font);
    MEM_free(font);
}

// The VDP can only show tiles that are in its own memory. DMA is a fast hardware
// copy that puts them there.
static void loadTiles(void)
{
    loadShipTiles();
    VDP_loadTileData(parcelTiles[0], PARCEL_TILES, PARCEL_KIND_COUNT, DMA);
    VDP_loadTileData(starTiles[0], STAR_TILES, STAR_DISTANCE_COUNT, DMA);
    VDP_loadTileData(ropeKnotTile, ROPE_KNOT_TILE, 1, DMA);
    loadRockTiles();
    loadBigParcelTiles();
    loadSmallParcelTiles();
    VDP_loadTileData(tickTile, TICK_TILE, 1, DMA);
    loadCornerTiles();
    loadPowerTiles();
    loadLetterTiles();
    VDP_loadTileData(floorTiles[0], FLOOR_TILES, FLOOR_TILE_COUNT, DMA);
    loadPlateTiles();
    VDP_loadTileData(paperTiles[0], PAPER_TILES, PAPER_TILE_COUNT, DMA);
    loadGatePostTiles();
    loadTextTiles();
    VDP_loadTileData(deliveredStamp[0][0], DELIVERED_STAMP_TILES, DELIVERED_STAMP_BLOCKS * TILES_PER_STAMP_BLOCK, DMA);
    VDP_loadTileData(elsewhereStamp[0][0], ELSEWHERE_STAMP_TILES, ELSEWHERE_STAMP_BLOCKS * TILES_PER_STAMP_BLOCK, DMA);
}

// Sprites are small images that can be at any pixel position. This only updates a
// list in our own memory, so nothing changes on screen yet.
static void placeSprite(u16 sprite, s16 x, s16 y, u16 tile)
{
    bool inFrontOfBackground = TRUE;
    VDP_setSprite(sprite, x, y, SPRITE_SIZE(1, 1), TILE_ATTR_FULL(PAL0, inFrontOfBackground, FALSE, FALSE, tile));
}

static void hideSprites(u16 first, u16 count)
{
    for (u16 i = 0; i < count; i++) VDP_setSpritePosition(first + i, 0, SCREEN_HEIGHT);
}

// The same picture with a palette where every colour is white. A sprite's palette is two
// bits among its attributes, and the last palette is the one with both bits set.
_Static_assert(WHITE_PALETTE == 3, "Setting both bits only gives the last palette");
static void whitenSprites(u16 first, u16 count)
{
    for (u16 i = 0; i < count; i++) vdpSpriteCache[first + i].attribut |= TILE_ATTR(WHITE_PALETTE, FALSE, FALSE, FALSE);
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

static void playCutSound(void)
{
    XGM2_playPCM((const u8*) sfx_cut, sizeof(sfx_cut), CUT_CHANNEL);
}

// Parcels fall in quick succession, so these sounds are short enough to be over before the next
// one. Letting them overlap on two channels gives the Z80 three samples to mix with the drums,
// and then it doesn't have time for the music, which slows down.
static void playDeliverySound(bool isOrdered)
{
    if (isOrdered) XGM2_playPCM((const u8*) sfx_deliver, sizeof(sfx_deliver), DELIVERY_CHANNEL);
    else XGM2_playPCM((const u8*) sfx_dump, sizeof(sfx_dump), DELIVERY_CHANNEL);
}

static void playBumpSound(void)
{
    XGM2_playPCM((const u8*) sfx_dump, sizeof(sfx_dump), CATCH_CHANNEL);
}

static void playPowerSound(void)
{
    XGM2_playPCM((const u8*) sfx_power, sizeof(sfx_power), POWER_CHANNEL);
}

static void playBounceSound(void)
{
    XGM2_playPCM((const u8*) sfx_bounce, sizeof(sfx_bounce), BOUNCE_CHANNEL);
}

static void playCrackSound(void)
{
    XGM2_playPCM((const u8*) sfx_crack, sizeof(sfx_crack), BOUNCE_CHANNEL);
}

static void playStampSound(void)
{
    XGM2_playPCM((const u8*) sfx_stamp, sizeof(sfx_stamp), CUT_CHANNEL);
}

// The PSG chip plays the arpeggios and the hi-hats, and its volume can be set by itself.
// The more you tow, the fuller the music.
#define LOWEST_SPARKLE 36
#define FULL_SPARKLE 100
static void setSparkle(u16 parcelCount)
{
    XGM2_setPSGVolume(LOWEST_SPARKLE + (FULL_SPARKLE - LOWEST_SPARKLE) * parcelCount / TOWED_MAX);
}

static bool isThemeIntroOver(void)
{
    return XGM2_getElapsed() >= THEME_INTRO_FRAMES;
}

static u16 themePart(u16 musicTime)
{
    if (musicTime < THEME_INTRO_FRAMES) return TUNE_PART;
    return min((musicTime - THEME_INTRO_FRAMES) / THEME_FRAMES_PER_PART, CLIMAX_PART);
}

// XGM2_play only leaves a message for the Z80. Until the Z80 has read it, its clock
// still shows how long the title music has played.
#define CLOCK_JUST_STARTED 4
static void startTheme(void)
{
    u32 titleTime = XGM2_getElapsed();
    XGM2_play(music_theme);
    while (XGM2_getElapsed() >= titleTime && XGM2_getElapsed() > CLOCK_JUST_STARTED) SYS_doVBlankProcess();
}

// ---- Player ----

// The controller arrives as one number, with a bit for each button.
static bool isPressed(u16 joy, u16 button)
{
    return (joy & button) != 0;
}

static s16 movePlayer(s16 x, u16 joy)
{
    if (isPressed(joy, BUTTON_LEFT)) x -= PLAYER_SPEED;
    if (isPressed(joy, BUTTON_RIGHT)) x += PLAYER_SPEED;
    return clamp(x, SHIP_MARGIN, RIGHTMOST_X - SHIP_MARGIN);
}

static u16 randomBelow(u16 limit)
{
    return random() % limit;
}

// ---- Parcels ----

typedef struct
{
    s16 x, y;
    u16 kind;
} Parcel;

// ---- Rope ----

// Swinging needs smaller steps than whole pixels. A fix32 counts in 1/1024 pixels, so
// adding is as fast as for any other 32-bit number, and shifting right divides.
typedef struct
{
    fix32 x, y;
    fix32 speedX, speedY;
    u16 kind;
    u16 slideFramesLeft;
} TowedParcel;

typedef struct
{
    TowedParcel parcels[TOWED_MAX];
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

// What the ship catches slides down the rope to its end, bumping the others on the way.
#define SLIDE_FRAMES_PER_LINK 4
#define BUMP_SPEED FIX32(0.6)

static void tieToEnd(Rope* rope, u16 kind, bool isCaughtByShip)
{
    TowedParcel* parcel = &rope->parcels[rope->count];
    if (rope->count == 0) *parcel = (TowedParcel) { .x = rope->shipX, .y = rope->shipY };
    else *parcel = rope->parcels[rope->count - 1];
    parcel->kind = kind;
    rope->count++;
    parcel->slideFramesLeft = isCaughtByShip ? rope->count * SLIDE_FRAMES_PER_LINK : 0;
}

static void slideParcels(Rope* rope)
{
    for (u16 i = 0; i < rope->count; i++)
    {
        TowedParcel* parcel = &rope->parcels[i];
        if (parcel->slideFramesLeft == 0) continue;
        parcel->slideFramesLeft--;
        u16 linksLeft = parcel->slideFramesLeft / SLIDE_FRAMES_PER_LINK;
        bool isPassingParcel = parcel->slideFramesLeft % SLIDE_FRAMES_PER_LINK == 0 && linksLeft > 0 && linksLeft <= i;
        if (isPassingParcel) rope->parcels[i - linksLeft].speedX += linksLeft % 2 == 0 ? BUMP_SPEED : -BUMP_SPEED;
    }
}

// The rope is a bit stiff, so neighbours even out their speeds. What one gains, the
// other loses. This calms the waves in the rope but not the swinging of all of it.
static void evenOutSpeeds(Rope* rope, fix32 shipSpeedX, fix32 shipSpeedY)
{
    fix32 aboveSpeedX = shipSpeedX;
    fix32 aboveSpeedY = shipSpeedY;
    TowedParcel* above = NULL;
    TowedParcel* parcel = rope->parcels;
    for (u16 i = rope->count; i > 0; i--)
    {
        fix32 gainX = (aboveSpeedX - parcel->speedX) >> ROPE_LOOSENESS_SHIFT;
        fix32 gainY = (aboveSpeedY - parcel->speedY) >> ROPE_LOOSENESS_SHIFT;
        aboveSpeedX = parcel->speedX;
        aboveSpeedY = parcel->speedY;
        parcel->speedX += gainX;
        parcel->speedY += gainY;
        if (above)
        {
            above->speedX -= gainX;
            above->speedY -= gainY;
        }
        above = parcel++;
    }
}

// How much of a link has to go to make it 11 pixels again, in 1/32768ths. The exact
// answer needs a square root, which is slow here. This is almost the same for links that
// are only a little too long, and they never get far in one frame. divu is a fast
// division for results that fit in 16 bits.
static s16 excessShare(u32 lengthSquared)
{
    u32 excess = lengthSquared - ROPE_LINK_LENGTH_SQUARED;
    u32 sum = lengthSquared + ROPE_LINK_LENGTH_SQUARED;
    return divu(excess << 8, sum >> 7);
}

static void glide(TowedParcel* parcel, fix32 push)
{
    parcel->speedX -= (parcel->speedX * CARGO_DRAG) >> CARGO_DRAG_SHIFT;
    parcel->speedY -= (parcel->speedY * CARGO_DRAG) >> CARGO_DRAG_SHIFT;
    parcel->speedY += push;
    parcel->x += parcel->speedX;
    parcel->y += parcel->speedY;
}

// Everything glides on by itself until its link is tight. Then the link pulls the parcel
// back, and pulls the one above just as hard the other way. Without that second pull,
// the rope would gain energy from nothing and crack like a whip. The ship is too heavy to
// be pulled, so there is no parcel above the first one.
static void pullTight(TowedParcel* above, fix32 aboveX, fix32 aboveY, TowedParcel* parcel)
{
    s16 linkX = (parcel->x - aboveX) >> FIX32_TO_LINK_UNITS_SHIFT;
    s16 linkY = (parcel->y - aboveY) >> FIX32_TO_LINK_UNITS_SHIFT;
    u32 lengthSquared = muls(linkX, linkX) + muls(linkY, linkY);
    if (lengthSquared <= ROPE_LINK_LENGTH_SQUARED) return;

    s16 share = excessShare(lengthSquared);
    fix32 pullX = muls(linkX, share) >> (15 - FIX32_TO_LINK_UNITS_SHIFT);
    fix32 pullY = muls(linkY, share) >> (15 - FIX32_TO_LINK_UNITS_SHIFT);
    parcel->x -= pullX;
    parcel->y -= pullY;
    parcel->speedX -= pullX;
    parcel->speedY -= pullY;
    if (!above) return;
    above->speedX += pullX;
    above->speedY += pullY;
}

static void moveCargo(Rope* rope)
{
    fix32 aboveX = rope->shipX;
    fix32 aboveY = rope->shipY;
    TowedParcel* above = NULL;
    TowedParcel* parcel = rope->parcels;
    for (u16 i = rope->count; i > 0; i--)
    {
        glide(parcel, ENGINE_PUSH);
        pullTight(above, aboveX, aboveY, parcel);
        aboveX = parcel->x;
        aboveY = parcel->y;
        above = parcel++;
    }
}

static void swingRope(Rope* rope, s16 playerX, s16 playerY)
{
    fix32 shipSpeedX = FIX32(playerX) - rope->shipX;
    fix32 shipSpeedY = FIX32(playerY) - rope->shipY;
    rope->shipX = FIX32(playerX);
    rope->shipY = FIX32(playerY);
    slideParcels(rope);
    evenOutSpeeds(rope, shipSpeedX, shipSpeedY);
    moveCargo(rope);
}

// The same as F32_toRoundedInt, but that is a call into SGDK, which costs more than the
// rounding itself.
static Vect2D_s16 nearestPixel(const TowedParcel* parcel)
{
    return (Vect2D_s16) {
        .x = (parcel->x + FIX32(0.5) - 1) >> FIX32_FRAC_BITS,
        .y = (parcel->y + FIX32(0.5) - 1) >> FIX32_FRAC_BITS
    };
}

static void placeKnot(u16 sprite, Vect2D_s16 above, Vect2D_s16 below)
{
    placeSprite(sprite, (above.x + below.x) / 2, (above.y + below.y) / 2, ROPE_KNOT_TILE);
}

// Sprites with lower numbers are drawn on top, so the parcels are numbered from the end of
// the rope. Then one that slides is in front of those it passes.
static u16 towedSprite(u16 parcel)
{
    return TOWED_SPRITES + TOWED_MAX - 1 - parcel;
}

// The rope is a line of places: the ship's first, then every parcel's. A parcel that
// slides is somewhere between two of them.
static Vect2D_s16 slidingPlace(const Vect2D_s16* places, u16 place, u16 slideFramesLeft)
{
    Vect2D_s16 next = places[place - slideFramesLeft / SLIDE_FRAMES_PER_LINK];
    u16 framesToNext = slideFramesLeft % SLIDE_FRAMES_PER_LINK;
    if (framesToNext == 0) return next;
    Vect2D_s16 last = places[place - slideFramesLeft / SLIDE_FRAMES_PER_LINK - 1];
    return (Vect2D_s16) {
        .x = next.x + (last.x - next.x) * framesToNext / SLIDE_FRAMES_PER_LINK,
        .y = next.y + (last.y - next.y) * framesToNext / SLIDE_FRAMES_PER_LINK
    };
}

// Where a parcel has dropped off, only a knot is left.
static u16 cargoTile(u16 kind)
{
    return kind == NO_PARCEL ? ROPE_KNOT_TILE : PARCEL_TILES + kind;
}

static u16 countCargo(const Rope* rope, u16 first)
{
    u16 count = 0;
    for (u16 i = first; i < rope->count; i++) if (rope->parcels[i].kind != NO_PARCEL) count++;
    return count;
}

static void cutOffEmptyEnd(Rope* rope)
{
    while (rope->count > 0 && rope->parcels[rope->count - 1].kind == NO_PARCEL) rope->count--;
}

// Everything below moves up one place. Only the parcels move, not the places, so the rope
// swings on as before.
static void takeOffRope(Rope* rope, u16 place)
{
    rope->count--;
    for (u16 i = place; i < rope->count; i++)
    {
        rope->parcels[i].kind = rope->parcels[i + 1].kind;
        rope->parcels[i].slideFramesLeft = min(rope->parcels[i + 1].slideFramesLeft, (i + 1) * SLIDE_FRAMES_PER_LINK);
    }
}

static void closeOneGap(Rope* rope)
{
    u16 gap = 0;
    while (gap < rope->count && rope->parcels[gap].kind != NO_PARCEL) gap++;
    if (gap < rope->count) takeOffRope(rope, gap);
}

static void placeRope(const Rope* rope, s16 playerX, s16 playerY)
{
    Vect2D_s16 places[1 + TOWED_MAX] = { { playerX, playerY } };
    for (u16 i = 0; i < rope->count; i++)
    {
        const TowedParcel* parcel = &rope->parcels[i];
        places[i + 1] = nearestPixel(parcel);
        placeKnot(ROPE_KNOT_SPRITES + i, places[i], places[i + 1]);
        Vect2D_s16 place = slidingPlace(places, i + 1, parcel->slideFramesLeft);
        placeSprite(towedSprite(i), place.x, place.y, cargoTile(parcel->kind));
    }
    hideSprites(TOWED_SPRITES, TOWED_MAX - rope->count);
    hideSprites(ROPE_KNOT_SPRITES + rope->count, TOWED_MAX - rope->count);
}

// Only the ship and the end of the rope catch things. A parcel that is still sliding hasn't
// reached the end, so the one above it catches.
// The end reaches a little further, since swinging it at something is hard enough.
typedef enum { NOBODY, SHIP, ROPE_END } Catcher;
#define SHIP_REACH (BLOCK_SIZE + SHIP_MARGIN)
#define ROPE_END_REACH 12

static bool isWithinReach(Vect2D_s16 catcher, s16 x, s16 y, s16 reach)
{
    return abs(x - catcher.x) < reach && abs(y - catcher.y) <= reach;
}

static Catcher findCatcher(const Rope* rope, Vect2D_s16 ship, s16 x, s16 y, s16 extraReach)
{
    if (isWithinReach(ship, x, y, SHIP_REACH + extraReach)) return SHIP;
    u16 count = rope->count;
    while (count > 0 && rope->parcels[count - 1].slideFramesLeft > 0) count--;
    if (count > 0 && isWithinReach(nearestPixel(&rope->parcels[count - 1]), x, y, ROPE_END_REACH + extraReach)) return ROPE_END;
    return NOBODY;
}

static s16 makeRoomForRope(s16 playerY, u16 towedCount)
{
    s16 goalY = PLAYER_START_Y - towedCount * ROPE_LINK_LENGTH;
    return clamp(goalY, playerY - PLAYER_CLIMB_SPEED, playerY + PLAYER_SINK_SPEED);
}

// ---- The order ----

// What the company wants this time. Only the number of each kind matters, not where on the
// rope they are.
typedef struct
{
    u16 kinds[ORDER_MAX];
    u16 count;
} Order;

// Some flights have no order. Then everything is as welcome as anything else.
static bool hasOrder(const Order* order)
{
    return order->count > 0;
}

static Order makeOrder(u16 count)
{
    Order order = { .count = count };
    for (u16 i = 0; i < count; i++) order.kinds[i] = randomBelow(PARCEL_KIND_COUNT);
    return order;
}

static void countKinds(const Rope* rope, u16* counts)
{
    memset(counts, 0, (PARCEL_KIND_COUNT + 1) * sizeof(u16));
    for (u16 i = 0; i < rope->count; i++) counts[rope->parcels[i].kind]++;
}

// The first ordered parcel that isn't on the rope, or NO_PARCEL when all of them are.
static u16 findMissing(const Order* order, const Rope* rope)
{
    u16 unclaimed[PARCEL_KIND_COUNT + 1];
    countKinds(rope, unclaimed);
    for (u16 i = 0; i < order->count; i++)
    {
        u16 kind = order->kinds[i];
        if (unclaimed[kind] == 0) return kind;
        unclaimed[kind]--;
    }
    return NO_PARCEL;
}

// The missing parcel flashes everywhere at once: in the corner and among the rocks.
#define PARCEL_FLASH_INTERVAL 24
#define PARCEL_FLASH_FRAMES 6
static bool isFlashFrame(u32 frame)
{
    return modu(frame, PARCEL_FLASH_INTERVAL) < PARCEL_FLASH_FRAMES;
}

static void placeCorner(u16 missingKind, u32 frame)
{
    u16 frameSize = SPRITE_SIZE(CORNER_FRAME_SIDE_TILES, CORNER_FRAME_SIDE_TILES);
    u16 pictureSize = SPRITE_SIZE(BIG_PARCEL_SIDE_TILES, BIG_PARCEL_SIDE_TILES);
    s16 inset = (CORNER_FRAME_SIZE - BIG_PARCEL_SIZE) / 2;
    u16 picture = missingKind == NO_PARCEL ? PLATFORM_PICTURE_TILES : BIG_PARCEL_TILES + missingKind * TILES_PER_BIG_PARCEL;
    VDP_setSprite(CORNER_FRAME_SPRITE, CORNER_X, CORNER_Y, frameSize, TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, CORNER_FRAME_TILES));
    VDP_setSprite(CORNER_PICTURE_SPRITE, CORNER_X + inset, CORNER_Y + inset, pictureSize, TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, picture));
    if (missingKind != NO_PARCEL && isFlashFrame(frame)) whitenSprites(CORNER_PICTURE_SPRITE, 1);
}

static void hideCorner(void)
{
    hideSprites(CORNER_PICTURE_SPRITE, 1);
    hideSprites(CORNER_FRAME_SPRITE, 1);
}

// ---- Powers ----

// Three parcels of the same colour in a row give the ship a power, for as long as they hang
// together. It doesn't matter where on the rope they are. A power reaches from the first of them
// to just before "end", and an end of 0 means that the ship doesn't have it.
#define PARCELS_PER_POWER 3
typedef struct
{
    u16 first, end;
} Power;

typedef struct
{
    Power of[PARCEL_KIND_COUNT];
} Powers;

static bool hasPower(const Powers* powers, u16 kind)
{
    return powers->of[kind].end > 0;
}

// The rope is never searched for what changed. Reading all of it once per frame is cheap, and
// then it doesn't matter why it changed: a catch, a rock or a hatch. The gaps that a hatch leaves
// are about to close, so they don't separate anything, and a parcel that still slides down the
// rope isn't next to anything yet.
static Powers findPowers(const Rope* rope)
{
    Powers powers = { 0 };
    u16 kind = NO_PARCEL;
    u16 first = 0, alike = 0;
    for (u16 i = 0; i < rope->count; i++)
    {
        u16 next = rope->parcels[i].kind;
        if (next == NO_PARCEL || rope->parcels[i].slideFramesLeft > 0) continue;
        if (next != kind)
        {
            kind = next;
            first = i;
            alike = 0;
        }
        alike++;
        if (alike >= PARCELS_PER_POWER) powers.of[kind] = (Power) { .first = first, .end = i + 1 };
    }
    return powers;
}

static bool isPowerNew(const Powers* powers, const Powers* before, u16 kind)
{
    return hasPower(powers, kind) && !hasPower(before, kind);
}

// A gleam runs down the parcels that give a power, so that you see which ones to hold on to.
#define FRAMES_PER_GLEAM_STEP 4
#define GLEAM_STEPS 8
static void placeGleam(const Powers* powers, u32 frame)
{
    u16 step = frame / FRAMES_PER_GLEAM_STEP % GLEAM_STEPS;
    for (u16 kind = 0; kind < PARCEL_KIND_COUNT; kind++)
    {
        u16 parcel = powers->of[kind].first + step;
        if (parcel < powers->of[kind].end) whitenSprites(towedSprite(parcel), 1);
    }
}

// The flames take the place of the rope's knots, which are behind the parcels, and copy where the
// parcels are from our list of sprites. They burn from the ship to the last red parcel of the
// three, and what hangs below that is on its own.
#define FRAMES_PER_FIRE_PICTURE 4
static void placeFire(u16 end, u32 frame)
{
    s16 margin = (FIRE_SIZE - BLOCK_SIZE) / 2;
    u16 picture = modu(frame / FRAMES_PER_FIRE_PICTURE, FIRE_PICTURES);
    for (u16 i = 0; i < end; i++)
    {
        const VDPSprite* parcel = &vdpSpriteCache[towedSprite(i)];
        VDPSprite* flames = &vdpSpriteCache[ROPE_KNOT_SPRITES + i];
        flames->x = parcel->x - margin;
        flames->y = parcel->y - margin;
        flames->size = SPRITE_SIZE(FIRE_SIDE_TILES, FIRE_SIDE_TILES);
        flames->attribut = TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, FIRE_TILES + picture * TILES_PER_FIRE);
        picture = picture == FIRE_PICTURES - 1 ? 0 : picture + 1;
    }
}

static void placeShield(Vect2D_s16 ship)
{
    s16 margin = (BUBBLE_SIZE - BLOCK_SIZE) / 2;
    VDP_setSprite(BUBBLE_SPRITE, ship.x - margin, ship.y - margin, SPRITE_SIZE(BUBBLE_SIDE_TILES, BUBBLE_SIDE_TILES), TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, BUBBLE_TILES));
}

// The magnet pulls sideways and stops about a ship's width away, so you still have to steer the
// last bit.
#define MAGNET_PULL 1
#define MAGNET_RANGE 96
#define MAGNET_REST_DISTANCE 20
_Static_assert(MAGNET_REST_DISTANCE - MAGNET_PULL >= SHIP_REACH, "The magnet must not catch parcels by itself");
static s16 magnetPull(s16 x, s16 shipX)
{
    s16 distance = shipX - x;
    if (abs(distance) <= MAGNET_REST_DISTANCE || abs(distance) > MAGNET_RANGE) return 0;
    return distance > 0 ? MAGNET_PULL : -MAGNET_PULL;
}

// Two arcs close in on the ship from the sides, over and over.
#define MAGNET_WAVE_NEAREST 14
#define MAGNET_WAVE_FRAMES 32
static void placeMagnetWaves(Vect2D_s16 ship, u32 frame)
{
    s16 distance = MAGNET_WAVE_NEAREST + (MAGNET_WAVE_FRAMES - 1 - frame % MAGNET_WAVE_FRAMES) / 2;
    s16 y = ship.y - BLOCK_SIZE / 2;
    VDP_setSprite(MAGNET_WAVE_SPRITES, ship.x + distance, y, SPRITE_SIZE(1, MAGNET_WAVE_TILES), TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, MAGNET_WAVE_TILE));
    VDP_setSprite(MAGNET_WAVE_SPRITES + 1, ship.x - distance, y, SPRITE_SIZE(1, MAGNET_WAVE_TILES), TILE_ATTR_FULL(PAL0, TRUE, FALSE, TRUE, MAGNET_WAVE_TILE));
}

// The big parcels are the ones that are used on the delivery note.
static void swellParcels(const Rope* rope, const Power* power, u16 kind)
{
    s16 margin = (BIG_PARCEL_SIZE - BLOCK_SIZE) / 2;
    for (u16 i = power->first; i < power->end; i++)
    {
        if (rope->parcels[i].kind != kind) continue;
        VDPSprite* parcel = &vdpSpriteCache[towedSprite(i)];
        parcel->x -= margin;
        parcel->y -= margin;
        parcel->size = SPRITE_SIZE(BIG_PARCEL_SIDE_TILES, BIG_PARCEL_SIDE_TILES);
        parcel->attribut = TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, BIG_PARCEL_TILES + kind * TILES_PER_BIG_PARCEL);
    }
}

static void waitWithSprites(u16 frames)
{
    sendSprites();
    for (u16 i = 0; i < frames; i++) SYS_doVBlankProcess();
}

// The game stops for a moment, just as when the rope is cut. The three parcels swell, first in
// white and then in their own colour, and what they give is already there.
#define NEW_POWER_WHITE_FRAMES 5
#define NEW_POWER_COLOUR_FRAMES 11
static void showNewPower(const Rope* rope, const Power* power, u16 kind)
{
    probeNewPowerCount++;
    playPowerSound();
    swellParcels(rope, power, kind);
    for (u16 i = power->first; i < power->end; i++) whitenSprites(towedSprite(i), 1);
    waitWithSprites(NEW_POWER_WHITE_FRAMES);
    for (u16 i = power->first; i < power->end; i++) vdpSpriteCache[towedSprite(i)].attribut &= ~TILE_ATTR(WHITE_PALETTE, FALSE, FALSE, FALSE);
    waitWithSprites(NEW_POWER_COLOUR_FRAMES);
}

// ---- Rocks ----

// A fix16 counts in 1/64 pixels, so a rock can move by less than a whole pixel per frame. It
// only holds values up to 512, which is enough here because the field never scrolls sideways.
typedef struct
{
    s16 x, y;
    u16 kind;
    bool hasHit;
    bool isSplinter;
    fix16 exactX, exactY;
    fix16 speedX, speedY;
} Rock;

typedef struct
{
    Rock rocks[ROCK_COUNT];
    s16 laneX;
    s16 distanceToNext;
    u16 lastFormation;
    u16 extraGap, extraRocks;
    bool areShifting;
} Rocks;

// When rocks don't shift there's always a way through. An invisible lane winds its way up
// through the rocks, and the formations are built along it, one after another in a random
// order. The numbers say how far a rock is from the middle of the lane and how far up it is
// in its formation.
typedef struct
{
    u8 length;
    s8 drift;
    u8 count;
    struct { s8 besideLane; u8 up; } rocks[6];
} Formation;

static const Formation formations[] = {
    { 40, 0, 2, { { -34, 20 }, { 34, 20 } } },                                                 // a gate
    { 88, 0, 4, { { 34, 8 }, { 37, 32 }, { 34, 56 }, { 37, 80 } } },                           // a fence
    { 72, 0, 6, { { -76, 8 }, { 76, 8 }, { -54, 32 }, { 54, 32 }, { -34, 58 }, { 34, 58 } } }, // a funnel
    { 112, 72, 6, { { -36, 16 }, { 40, 16 }, { -36, 56 }, { 40, 56 }, { -36, 96 }, { 40, 96 } } }, // stairs
    { 56, 40, 4, { { -34, 12 }, { -56, 20 }, { -38, 38 }, { -60, 46 } } },                     // a pile
    { 128, 0, 4, { { -32, 20 }, { 48, 52 }, { -32, 84 }, { 48, 116 } } },                      // a slalom
    { 80, 24, 6, { { -34, 10 }, { 34, 10 }, { -34, 40 }, { 34, 40 }, { -34, 70 }, { 34, 70 } } }  // a corridor
};
#define FORMATION_COUNT (sizeof(formations) / sizeof(formations[0]))

#define LANE_LEFTMOST_X 48
#define LANE_RIGHTMOST_X (SCREEN_WIDTH - LANE_LEFTMOST_X)
#define LANE_CLEARANCE 44

// The rocks thin out when the music calms down and close in when it rises. The gap is
// between two formations, and the extra rocks are scattered outside the lane. Shifting rocks
// come one at a time, so there it's halved.
static const struct { u8 gap, extraRocks; } density[THEME_PART_COUNT] = {
    [TUNE_PART] = { 48, 1 },
    [HARMONY_PART] = { 32, 1 },
    [BRIDGE_PART] = { 24, 2 },
    [BREAKDOWN_PART] = { 120, 0 },
    [RETURN_PART] = { 8, 2 },
    [CLIMAX_PART] = { 0, 0 }
};

// The last rocks and parcels must have left the screen when the platform comes.
#define HANDOVER_TIME THEME_PART_START(CLIMAX_PART)
#define TALLEST_FORMATION 128
#define NO_MORE_ROCKS LAST_ARRIVAL_TIME
#define LAST_ARRIVAL_TIME (HANDOVER_TIME - (SCREEN_HEIGHT + ROCK_SIZE + TALLEST_FORMATION) / FALL_SPEED)

static void setUpRocks(Rocks* rocks, u16 extraGap, u16 extraRocks, bool areShifting)
{
    memset(rocks, 0, sizeof(*rocks));
    rocks->extraGap = extraGap;
    rocks->extraRocks = extraRocks;
    rocks->areShifting = areShifting;
    for (u16 i = 0; i < ROCK_COUNT; i++) rocks->rocks[i].y = SCREEN_HEIGHT;
    rocks->laneX = SCREEN_WIDTH / 2;
    hideSprites(ROCK_SPRITES, ROCK_COUNT);
}

// Compares middles, so that things of different sizes can use it.
#define ROCK_CLEARANCE 28
static bool isTooClose(const Rock* rock, s16 middleX, s16 middleY)
{
    s16 distanceX = rock->x + ROCK_SIZE / 2 - middleX;
    s16 distanceY = rock->y + ROCK_SIZE / 2 - middleY;
    return abs(distanceX) < ROCK_CLEARANCE && abs(distanceY) < ROCK_CLEARANCE;
}

static bool isClearOfRocks(const Rocks* rocks, s16 middleX, s16 middleY)
{
    for (u16 i = 0; i < ROCK_COUNT; i++) if (isTooClose(&rocks->rocks[i], middleX, middleY)) return FALSE;
    return TRUE;
}

static bool isClearOfParcels(const Rock* rock, const Parcel* falling)
{
    for (u16 i = 0; i < FALLING_COUNT; i++) if (isTooClose(rock, falling[i].x + BLOCK_SIZE / 2, falling[i].y + BLOCK_SIZE / 2)) return FALSE;
    return TRUE;
}

// Rocks that don't fit are left out: beside the screen, in the way of a parcel or when all
// of them are in use.
static void sendRock(Rocks* rocks, const Parcel* falling, s16 middleX, u16 up, fix16 speedX, fix16 speedY)
{
    Rock new = {
        .x = middleX - ROCK_SIZE / 2,
        .y = -ROCK_SIZE - up,
        .kind = randomBelow(ROCK_KINDS),
        .speedX = speedX,
        .speedY = speedY
    };
    new.exactX = FIX16(new.x);
    new.exactY = FIX16(new.y);
    if (new.x <= -ROCK_SIZE || new.x >= SCREEN_WIDTH || !isClearOfParcels(&new, falling)) return;
    for (u16 i = 0; i < ROCK_COUNT; i++)
    {
        if (rocks->rocks[i].y < SCREEN_HEIGHT) continue;
        rocks->rocks[i] = new;
        return;
    }
}

static void sendExtraRock(Rocks* rocks, const Parcel* falling, const Formation* formation, s16 drift)
{
    u16 up = randomBelow(formation->length);
    s16 x = randomBelow(SCREEN_WIDTH);
    s16 laneX = rocks->laneX + drift * up / formation->length;
    if (abs(x - laneX) < LANE_CLEARANCE || !isClearOfRocks(rocks, x, -ROCK_SIZE / 2 - up)) return;
    sendRock(rocks, falling, x, up, 0, FIX16(FALL_SPEED));
}

static void sendFormation(Rocks* rocks, const Parcel* falling, u16 part)
{
    u16 number = (rocks->lastFormation + 1 + randomBelow(FORMATION_COUNT - 1)) % FORMATION_COUNT;
    const Formation* formation = &formations[number];
    rocks->lastFormation = number;

    s16 side = randomBelow(2) ? 1 : -1;
    s16 laneEndX = rocks->laneX + side * formation->drift;
    if (laneEndX < LANE_LEFTMOST_X || laneEndX > LANE_RIGHTMOST_X) side = -side;
    s16 drift = side * formation->drift;

    for (u16 i = 0; i < formation->count; i++)
    {
        u16 up = formation->rocks[i].up;
        sendRock(rocks, falling, rocks->laneX + drift * up / formation->length + side * formation->rocks[i].besideLane, up, 0, FIX16(FALL_SPEED));
    }
    for (u16 i = 0; i < density[part].extraRocks + rocks->extraRocks; i++) sendExtraRock(rocks, falling, formation, drift);

    rocks->laneX += drift;
    rocks->distanceToNext = formation->length + density[part].gap + rocks->extraGap;
}

// Shifting rocks have no lane and no formations, so gaps open and close on the way down.
// Each one is sent towards a place level with the ship: about one in three towards where the
// ship is now, so that you can't stay there, and the others towards anywhere. A rock never
// turns, so moving out of its way is always enough.
#define SLOWEST_ROCK FIX16(1.5)
#define FASTEST_ROCK FIX16(2.5)
#define FASTEST_DRIFT FIX16(0.75)
#define ROCKS_PER_AIMED_ROCK 3
_Static_assert((SCREEN_HEIGHT + ROCK_SIZE) * FIX16(1) / SLOWEST_ROCK <= HANDOVER_TIME - LAST_ARRIVAL_TIME, "The slowest rock must be gone when the platform comes");

// When a hatch is near, some of the rocks are on their way to it too. That's what makes it a
// risk to go there. With half of them, flying straight to it failed almost every time.
#define ROCKS_PER_ROCK_TO_HATCH 4
typedef struct
{
    Vect2D_s16 ship;
    bool isHatchNear;
    s16 hatchX;
} RockGoals;

static s16 chooseGoal(const RockGoals* goals)
{
    if (randomBelow(ROCKS_PER_AIMED_ROCK) == 0) return goals->ship.x;
    if (goals->isHatchNear && randomBelow(ROCKS_PER_ROCK_TO_HATCH) == 0) return goals->hatchX + randomBelow(DROP_OFF_HATCH_COLUMNS * BLOCK_SIZE);
    return randomBelow(RIGHTMOST_X);
}

static void sendShiftingRock(Rocks* rocks, const Parcel* falling, u16 part, const RockGoals* goals)
{
    fix16 speedY = SLOWEST_ROCK + randomBelow(FASTEST_ROCK - SLOWEST_ROCK + 1);
    fix16 speedX = (s16) randomBelow(2 * FASTEST_DRIFT + 1) - FASTEST_DRIFT;
    s16 goalX = chooseGoal(goals) + BLOCK_SIZE / 2;
    u16 framesToShip = divu(FIX16(goals->ship.y + ROCK_SIZE), speedY);
    s16 driftOnTheWay = speedX * (s16) framesToShip >> FIX16_FRAC_BITS;
    s16 startX = goalX - driftOnTheWay;
    if (startX < 0 || startX > SCREEN_WIDTH)
    {
        speedX = -speedX;
        startX = goalX + driftOnTheWay;
    }
    sendRock(rocks, falling, startX, 0, speedX, speedY);
    rocks->distanceToNext = density[part].gap / 2 + rocks->extraGap;
}

// A sprite at x = -128 has position 0 to the VDP, which then hides other sprites on the same
// lines. Rocks are taken away as soon as they are out of sight, long before that.
static bool hasDriftedAway(const Rock* rock)
{
    return rock->x <= -ROCK_SIZE || rock->x >= SCREEN_WIDTH;
}

static void moveRock(Rock* rock)
{
    rock->exactX += rock->speedX;
    rock->exactY += rock->speedY;
    rock->x = rock->exactX >> FIX16_FRAC_BITS;
    rock->y = rock->exactY >> FIX16_FRAC_BITS;
    if (hasDriftedAway(rock)) rock->y = SCREEN_HEIGHT;
}

static void moveRocks(Rocks* rocks, const Parcel* falling, u16 musicTime, const RockGoals* goals)
{
    for (u16 i = 0; i < ROCK_COUNT; i++) if (rocks->rocks[i].y < SCREEN_HEIGHT) moveRock(&rocks->rocks[i]);
    rocks->distanceToNext -= FALL_SPEED;
    if (rocks->distanceToNext > 0 || musicTime >= LAST_ARRIVAL_TIME) return;
    if (rocks->areShifting) sendShiftingRock(rocks, falling, themePart(musicTime), goals);
    else sendFormation(rocks, falling, themePart(musicTime));
}

// A sprite can wait far above the screen. The VDP counts lines modulo 512 and starts 128
// lines above the picture, so nothing shows until y is almost 0.
static void placeRocks(const Rocks* rocks)
{
    for (u16 i = 0; i < ROCK_COUNT; i++)
    {
        const Rock* rock = &rocks->rocks[i];
        if (rock->isSplinter)
        {
            s16 margin = (ROCK_SIZE - BLOCK_SIZE) / 2;
            placeSprite(ROCK_SPRITES + i, rock->x + margin, rock->y + margin, SPLINTER_TILE);
            continue;
        }
        u16 tile = ROCK_TILES + rock->kind * TILES_PER_ROCK;
        VDP_setSprite(ROCK_SPRITES + i, rock->x, rock->y, SPRITE_SIZE(ROCK_SIDE_TILES, ROCK_SIDE_TILES), TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, tile));
    }
}

// Something has cut the rope: what it was, how it's shown and how much of the rope is left.
typedef struct
{
    bool isHit;
    s16 middleX;
    u16 sprite, spriteCount;
    bool isShipHit;
    u16 parcelsLeft;
} Hit;

// Rocks are round, so this compares the distance between the middles. It's a little
// shorter than the pictures, so that a hit always looks like one.
#define ROCK_REACH 11
#define SPLINTER_REACH 7
#define SHIELD_REACH 18
static bool isHitting(const Rock* rock, s16 x, s16 y, s16 reach)
{
    s16 distanceY = rock->y + (ROCK_SIZE - BLOCK_SIZE) / 2 - y;
    if (abs(distanceY) >= reach) return FALSE;
    s16 distanceX = rock->x + (ROCK_SIZE - BLOCK_SIZE) / 2 - x;
    if (abs(distanceX) >= reach) return FALSE;
    return distanceX * distanceX + distanceY * distanceY < reach * reach;
}

#define BOUNCE_SPEED FIX16(2)
static void bounce(Rock* rock, s16 awayFromX)
{
    rock->speedX = rock->x + ROCK_SIZE / 2 < awayFromX + BLOCK_SIZE / 2 ? -BOUNCE_SPEED : BOUNCE_SPEED;
    rock->hasHit = TRUE;
    probeBounceCount++;
    playBounceSound();
}

// The shield cracks a rock into two splinters that fly out sideways. They can't hurt the ship as
// long as it has the shield, but they can cut the rope.
#define SPLINTER_SPEED FIX16(1.25)
#define SPLINTER_START FIX16(5)
static void crack(Rocks* rocks, Rock* rock)
{
    rock->isSplinter = TRUE;
    Rock other = *rock;
    rock->exactX -= SPLINTER_START;
    rock->speedX = -SPLINTER_SPEED;
    other.exactX += SPLINTER_START;
    other.speedX = SPLINTER_SPEED;
    probeSplitCount++;
    playCrackSound();
    for (u16 i = 0; i < ROCK_COUNT; i++)
    {
        if (rocks->rocks[i].y < SCREEN_HEIGHT) continue;
        rocks->rocks[i] = other;
        return;
    }
}

// The one closest to the ship. Parcels that slide aren't in their place yet, so they can't be hit
// there.
static u16 findHitParcel(const Rock* rock, const Rope* rope, const Vect2D_s16* places, u16 count, s16 reach)
{
    for (u16 i = 0; i < count; i++)
    {
        if (rope->parcels[i].slideFramesLeft > 0 || rope->parcels[i].kind == NO_PARCEL) continue;
        if (isHitting(rock, places[i].x, places[i].y, reach)) return i;
    }
    return count;
}

// If several rocks hit at once, the one closest to the ship decides. A rock only hits
// once, or it would cut off one parcel after another as the rope swings into it.
static Hit hitWithRocks(Rocks* rocks, const Powers* powers, const Rope* rope, s16 playerX, s16 playerY)
{
    Rock* hittingRock = NULL;
    Hit hit = { .isHit = FALSE, .parcelsLeft = rope->count };
    bool hasShield = hasPower(powers, SHIELD);
    Vect2D_s16 places[TOWED_MAX];
    for (u16 i = 0; i < rope->count; i++) places[i] = nearestPixel(&rope->parcels[i]);
    for (u16 i = 0; i < ROCK_COUNT && !hit.isShipHit; i++)
    {
        Rock* rock = &rocks->rocks[i];
        if (rock->hasHit || rock->y + ROCK_SIZE < playerY - SHIELD_REACH || rock->y >= SCREEN_HEIGHT) continue;
        s16 reach = rock->isSplinter ? SPLINTER_REACH : ROCK_REACH;
        if (hasShield)
        {
            if (!rock->isSplinter && isHitting(rock, playerX, playerY, SHIELD_REACH))
            {
                crack(rocks, rock);
                continue;
            }
        }
        else if (isHitting(rock, playerX, playerY, reach))
        {
            hittingRock = rock;
            hit.isShipHit = TRUE;
            hit.parcelsLeft = 0;
            continue;
        }
        u16 parcel = findHitParcel(rock, rope, places, hit.parcelsLeft, reach);
        if (parcel == hit.parcelsLeft) continue;
        if (parcel < powers->of[FIRE].end)
        {
            bounce(rock, places[parcel].x);
            continue;
        }
        hittingRock = rock;
        hit.parcelsLeft = parcel;
    }
    if (!hittingRock) return hit;
    hittingRock->hasHit = TRUE;
    hit.isHit = TRUE;
    hit.middleX = hittingRock->x + ROCK_SIZE / 2;
    hit.sprite = ROCK_SPRITES + (hittingRock - rocks->rocks);
    hit.spriteCount = 1;
    return hit;
}

// ---- Customs ----

static void scrollFloor(s16 pixelsDown)
{
    s16 scroll[SCROLL_COLUMNS];
    for (u16 column = 0; column < SCROLL_COLUMNS; column++) scroll[column] = -pixelsDown;
    VDP_setVerticalScrollTile(BG_A, 0, scroll, SCROLL_COLUMNS, DMA_QUEUE_COPY);
}

// The opening slides on while your rope is still passing through. The wall hits like a
// rock: once, and only what touches it and hangs below.
typedef struct
{
    s16 y;
    s16 openingX;
    s16 openingWidth;
    s16 slideSpeed;
    bool isActive, hasHit;
    s16 openingSubpixels;
    u16 scroll;
    s16 drawnColumn;
} Gate;

#define GATE_CLEARANCE 96
#define GATE_OPENING_WIDTH 64
#define GATE_FORGIVENESS 2
#define GATE_FRAMES_TO_SHIP ((PLAYER_START_Y - TOWED_MAX * ROPE_LINK_LENGTH) / FALL_SPEED)
#define GATE_REACTION_FRAMES 20
#define GATE_REACH ((GATE_FRAMES_TO_SHIP - GATE_REACTION_FRAMES) * PLAYER_SPEED)

// Each row of the wall is prepared before the flight, so that moving the opening only means
// copying it and clearing a few tiles.
static u16 stripedWall[SCREEN_COLUMNS];
static u16 signWall[SCREEN_COLUMNS];

static u16 signTile(char letter)
{
    return TILE_ATTR_FULL(FLOOR_PALETTE, FALSE, FALSE, FALSE, letter == ' ' ? PAPER_TILES + PAPER_PLAIN : PAPER_LETTER_TILES + letter - 'A');
}

static void prepareWall(void)
{
    static const char text[] = " CUSTOMS ";
    for (u16 column = 0; column < SCREEN_COLUMNS; column++)
    {
        stripedWall[column] = TILE_ATTR_FULL(FLOOR_PALETTE, FALSE, FALSE, FALSE, FLOOR_TILES + FLOOR_BARRIER);
        signWall[column] = signTile(text[column % strlen(text)]);
    }
}

static void drawWallRow(const Gate* gate, const u16* wall, u16 row)
{
    u16 tiles[SCREEN_COLUMNS];
    memcpy(tiles, wall, sizeof(tiles));
    s16 first = max(gate->openingX / BLOCK_SIZE, 0);
    s16 last = min((gate->openingX + gate->openingWidth - 1) / BLOCK_SIZE, SCREEN_COLUMNS - 1);
    for (s16 column = first; column <= last; column++) tiles[column] = 0;
    VDP_setTileMapDataRow(BG_A, tiles, BACKGROUND_ROWS - GATE_ROWS + row, 0, SCREEN_COLUMNS, DMA_QUEUE_COPY);
}

// The wall sits in the last rows of the background and scrolls down from there. Only whole
// tiles can open and close, so the posts, which are sprites, hide the edges.
static void drawGate(Gate* gate)
{
    s16 openingColumn = gate->openingX / BLOCK_SIZE;
    if (openingColumn == gate->drawnColumn) return;
    gate->drawnColumn = openingColumn;
    drawWallRow(gate, stripedWall, 0);
    drawWallRow(gate, signWall, 1);
    drawWallRow(gate, stripedWall, 2);
}

// When the wall reaches a ship with a full rope, the opening is as close to the middle as the
// ship can fly by then.
static void sendGate(Gate* gate, s16 shipX, u16 slideSpeed)
{
    s16 arrivalX = clamp(SCREEN_WIDTH / 2, shipX - GATE_REACH, shipX + GATE_REACH);
    s16 slideBeforeArrival = GATE_FRAMES_TO_SHIP * slideSpeed / SUBPIXELS;
    bool isSlidingRight = arrivalX == SCREEN_WIDTH / 2 ? randomBelow(2) : arrivalX < SCREEN_WIDTH / 2;
    memset(gate, 0, sizeof(*gate));
    gate->isActive = TRUE;
    gate->y = -GATE_HEIGHT;
    gate->openingX = arrivalX - GATE_OPENING_WIDTH / 2 + (isSlidingRight ? -slideBeforeArrival : slideBeforeArrival);
    gate->openingWidth = GATE_OPENING_WIDTH;
    gate->slideSpeed = isSlidingRight ? slideSpeed : -slideSpeed;
    gate->drawnColumn = -1;
    drawGate(gate);
}

static void removeGate(Gate* gate)
{
    gate->isActive = FALSE;
    hideSprites(GATE_POST_SPRITES, GATE_POST_COUNT);
    VDP_clearTileMapRect(BG_A, 0, BACKGROUND_ROWS - GATE_ROWS, SCREEN_COLUMNS, GATE_ROWS);
    scrollFloor(0);
}

static void moveGate(Gate* gate)
{
    if (!gate->isActive) return;
    gate->y += FALL_SPEED;
    gate->scroll += FALL_SPEED;
    gate->openingSubpixels += gate->slideSpeed;
    gate->openingX += gate->openingSubpixels / SUBPIXELS;
    gate->openingSubpixels %= SUBPIXELS;
    if (gate->y >= SCREEN_HEIGHT) removeGate(gate);
    else
    {
        drawGate(gate);
        scrollFloor(gate->scroll);
    }
}

static void placeGate(const Gate* gate)
{
    if (!gate->isActive) return;
    u16 tile = TILE_ATTR_FULL(FLOOR_PALETTE, TRUE, FALSE, FALSE, GATE_POST_TILES);
    u16 size = SPRITE_SIZE(GATE_POST_COLUMNS, GATE_ROWS);
    VDP_setSprite(GATE_POST_SPRITES, gate->openingX - GATE_POST_WIDTH, gate->y, size, tile);
    VDP_setSprite(GATE_POST_SPRITES + 1, gate->openingX + gate->openingWidth, gate->y, size, tile);
}

static bool isBlocked(const Gate* gate, s16 x, s16 y)
{
    if (y + BLOCK_SIZE - GATE_FORGIVENESS <= gate->y || y + GATE_FORGIVENESS >= gate->y + GATE_HEIGHT) return FALSE;
    return x + GATE_FORGIVENESS < gate->openingX || x + BLOCK_SIZE - GATE_FORGIVENESS > gate->openingX + gate->openingWidth;
}

static Hit hitWithGate(Gate* gate, const Rope* rope, s16 playerX, s16 playerY)
{
    Hit hit = { .isHit = FALSE, .parcelsLeft = rope->count };
    if (!gate->isActive || gate->hasHit) return hit;
    s16 hitX = playerX;
    hit.isShipHit = isBlocked(gate, playerX, playerY);
    hit.isHit = hit.isShipHit;
    if (hit.isShipHit) hit.parcelsLeft = 0;
    for (u16 i = 0; i < rope->count && !hit.isHit; i++)
    {
        Vect2D_s16 place = nearestPixel(&rope->parcels[i]);
        if (rope->parcels[i].slideFramesLeft > 0 || !isBlocked(gate, place.x, place.y)) continue;
        hitX = place.x;
        hit.isHit = TRUE;
        hit.parcelsLeft = i;
    }
    if (!hit.isHit) return hit;
    bool isLeftWall = hitX < gate->openingX + gate->openingWidth / 2;
    gate->hasHit = TRUE;
    hit.middleX = isLeftWall ? hitX - BLOCK_SIZE : hitX + 2 * BLOCK_SIZE;
    hit.sprite = GATE_POST_SPRITES + (isLeftWall ? 0 : 1);
    hit.spriteCount = 1;
    return hit;
}

// ---- Lost cargo ----

// Everything below a cut tumbles away, still tied together. It's the same rope, but with
// nothing holding the first parcel.
typedef struct
{
    TowedParcel parcels[LOST_MAX];
    bool isTiedToPrevious[LOST_MAX];
    u16 count;
    bool canBeSaved;
    u16 framesUntilCatch;
    u16 firstToBounce;
} LostCargo;

// When cargo can be saved, it drifts away slower than the ship sinks back, so the ship catches
// up with it. The wait shows that something was lost before you can have it back.
#define DRIFT_PUSH FIX32(0.0125)
#define FRAMES_BEFORE_SAVING 30
#define FRAMES_BETWEEN_SAVES 4
#define EXTRA_REACH_WHEN_SAVING 4
#define BUMP_REACH 12

static void removeLost(LostCargo* lost, u16 number)
{
    lost->count--;
    for (u16 i = number; i < lost->count; i++)
    {
        lost->parcels[i] = lost->parcels[i + 1];
        lost->isTiedToPrevious[i] = lost->isTiedToPrevious[i + 1];
    }
    lost->isTiedToPrevious[number] = FALSE;
}

// The knock goes to whatever was hit. Cargo that can be saved is also shoved aside as a whole.
// Otherwise the ship sinks right into it, and half of it comes back by itself. It pops up
// before it falls, because a rope is mostly cut close to the bottom of the screen, and
// without the detour the cargo is gone before anyone has had time to react.
#define KNOCK_SPEED FIX32(2.5)
#define SHOVE_SPEED FIX32(1.5)
#define POP_SPEED FIX32(1.5)

static void loseParcel(LostCargo* lost, const TowedParcel* parcel, bool isTiedToPrevious, fix32 knockSpeed)
{
    if (lost->count == LOST_MAX) removeLost(lost, 0);
    TowedParcel* loose = &lost->parcels[lost->count];
    *loose = *parcel;
    loose->slideFramesLeft = 0;
    if (lost->canBeSaved)
    {
        loose->speedX += knockSpeed > 0 ? SHOVE_SPEED : -SHOVE_SPEED;
        loose->speedY -= POP_SPEED;
    }
    lost->isTiedToPrevious[lost->count] = isTiedToPrevious;
    lost->count++;
    lost->framesUntilCatch = FRAMES_BEFORE_SAVING;
}

static void loseCargo(Rope* rope, LostCargo* lost, u16 parcelsLeft, fix32 knockSpeed)
{
    if (parcelsLeft == rope->count) return;
    rope->parcels[parcelsLeft].speedX += knockSpeed;
    for (u16 i = parcelsLeft; i < rope->count; i++) loseParcel(lost, &rope->parcels[i], i > parcelsLeft, knockSpeed);
    rope->count = parcelsLeft;
}

static void cutRope(Rope* rope, LostCargo* lost, const Hit* hit)
{
    bool isHitFromTheLeft = FIX32(hit->middleX - BLOCK_SIZE / 2) < rope->parcels[hit->parcelsLeft].x;
    loseCargo(rope, lost, hit->parcelsLeft, isHitFromTheLeft ? KNOCK_SPEED : -KNOCK_SPEED);
}

// There's only room for eight, so a ninth parcel pushes out the oldest one, next to the ship. If it
// pushed out the newest one instead, the rest of a full rope would never change.
static void makeRoomForNinth(Rope* rope, LostCargo* lost)
{
    if (countCargo(rope, 0) < rope->count)
    {
        closeOneGap(rope);
        return;
    }
    fix32 knockSpeed = randomBelow(2) ? KNOCK_SPEED : -KNOCK_SPEED;
    TowedParcel oldest = rope->parcels[0];
    oldest.speedX += knockSpeed;
    loseParcel(lost, &oldest, FALSE, knockSpeed);
    takeOffRope(rope, 0);
    probeLostCount++;
}

static void collect(Rope* rope, LostCargo* lost, u16 kind, Catcher catcher)
{
    if (rope->count == TOWED_MAX) makeRoomForNinth(rope, lost);
    tieToEnd(rope, kind, catcher == SHIP);
    playCatchSound();
}

// The ship can't leave the screen, so nothing it can save may do that either. The bounce is
// soft, or cargo cut near the side would come straight back.
static void bounceOffSides(TowedParcel* parcel)
{
    bool isLeaving = parcel->speedX < 0 ? parcel->x < 0 : parcel->x > FIX32(SCREEN_WIDTH - BLOCK_SIZE);
    if (isLeaving) parcel->speedX = -parcel->speedX / 4;
}

static void moveLostCargo(LostCargo* lost)
{
    bool isAnyVisible = FALSE;
    for (u16 i = 0; i < lost->count; i++)
    {
        TowedParcel* parcel = &lost->parcels[i];
        TowedParcel* above = parcel - 1;
        glide(parcel, lost->canBeSaved ? DRIFT_PUSH : ENGINE_PUSH);
        if (lost->isTiedToPrevious[i]) pullTight(above, above->x, above->y, parcel);
        if (lost->canBeSaved) bounceOffSides(parcel);
        if (parcel->y < FIX32(SCREEN_HEIGHT)) isAnyVisible = TRUE;
    }
    if (!isAnyVisible) lost->count = 0;
}

// Only when there's room for it. With a full rope it would bounce off and be pulled back, over and
// over, until the air was full of it.
static void attractLostCargo(LostCargo* lost, s16 shipX)
{
    for (u16 i = 0; i < lost->count; i++) lost->parcels[i].x += FIX32(magnetPull(nearestPixel(&lost->parcels[i]).x, shipX));
}

// A full rope can't take anything back, or it would knock off one parcel after another. So the
// cargo bounces, and you can keep it in the air until there's room. The whole rope counts here:
// it hangs so far down that most of the cargo never gets as high as the ship. That's up to
// 108 pairs to compare, so every other parcel has to wait for the next frame.
static void bounceLostCargo(LostCargo* lost, const Rope* rope, Vect2D_s16 ship)
{
    Vect2D_s16 places[1 + TOWED_MAX] = { ship };
    for (u16 i = 0; i < rope->count; i++) places[i + 1] = nearestPixel(&rope->parcels[i]);
    lost->firstToBounce = 1 - lost->firstToBounce;
    for (u16 i = lost->firstToBounce; i < lost->count; i += 2)
    {
        TowedParcel* parcel = &lost->parcels[i];
        if (parcel->kind == NO_PARCEL || parcel->speedY <= 0) continue;
        Vect2D_s16 place = nearestPixel(parcel);
        u16 touched = 0;
        while (touched <= rope->count && !isWithinReach(places[touched], place.x, place.y, BUMP_REACH)) touched++;
        if (touched > rope->count) continue;
        parcel->speedY = -POP_SPEED;
        playBumpSound();
    }
}

static void saveLostCargo(LostCargo* lost, Rope* rope, Vect2D_s16 ship)
{
    if (!lost->canBeSaved || lost->count == 0) return;
    if (lost->framesUntilCatch > 0)
    {
        lost->framesUntilCatch--;
        return;
    }
    if (rope->count == TOWED_MAX)
    {
        bounceLostCargo(lost, rope, ship);
        return;
    }
    for (u16 i = 0; i < lost->count; i++)
    {
        u16 kind = lost->parcels[i].kind;
        Vect2D_s16 place = nearestPixel(&lost->parcels[i]);
        if (kind == NO_PARCEL || place.y >= SCREEN_HEIGHT) continue;
        Catcher catcher = findCatcher(rope, ship, place.x, place.y, EXTRA_REACH_WHEN_SAVING);
        if (catcher == NOBODY) continue;
        collect(rope, lost, kind, catcher);
        removeLost(lost, i);
        lost->framesUntilCatch = FRAMES_BETWEEN_SAVES;
        probeSavedCount++;
        return;
    }
}

static void placeLostCargo(const LostCargo* lost)
{
    hideSprites(LOST_SPRITES, LOST_MAX);
    hideSprites(LOST_KNOT_SPRITES, LOST_MAX);
    Vect2D_s16 above = { 0, 0 };
    for (u16 i = 0; i < lost->count; i++)
    {
        Vect2D_s16 place = nearestPixel(&lost->parcels[i]);
        placeSprite(LOST_SPRITES + i, place.x, place.y, cargoTile(lost->parcels[i].kind));
        if (lost->isTiedToPrevious[i]) placeKnot(LOST_KNOT_SPRITES + i, above, place);
        above = place;
    }
}

// The game stops for a moment with whatever hit and everything it takes in white, so that you
// can see what happened. The Z80 plays on by itself.
#define HIT_FREEZE_FRAMES 10
static void showHit(const Hit* hit, const Rope* rope)
{
    u16 lostCount = rope->count - hit->parcelsLeft;
    whitenSprites(hit->sprite, hit->spriteCount);
    whitenSprites(towedSprite(rope->count - 1), lostCount);
    whitenSprites(ROPE_KNOT_SPRITES + hit->parcelsLeft, lostCount);
    if (hit->isShipHit) whitenSprites(PLAYER_SPRITE, 1);
    sendSprites();
    playCutSound();
    for (u16 i = 0; i < HIT_FREEZE_FRAMES; i++) SYS_doVBlankProcess();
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
static const u16 driftSpeeds[STAR_DISTANCE_COUNT] = {
    [FAR] = SUBPIXELS / 8,
    [MIDDLE] = SUBPIXELS / 4,
    [NEAR] = SUBPIXELS / 2
};

typedef struct
{
    u16 drift[STAR_DISTANCE_COUNT];
    u16 length;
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

// Layer A gets scroll columns too, but SGDK has set them all to 0, so PRESS START stays
// where it is.
static void setUpStars(void)
{
    VDP_setScrollingMode(HSCROLL_PLANE, VSCROLL_COLUMN);
    for (u16 column = 0; column < SCROLL_COLUMNS; column++)
        for (u16 i = 0; i < STARS_PER_COLUMN; i++) drawStar(column);
}

// At high speed a star is smeared into a streak. Every star on the screen uses one of
// three tiles, so rewriting those 96 bytes stretches them all at once.
static void stretchStars(Stars* stars, u16 length)
{
    if (length == stars->length) return;
    stars->length = length;
    u32 tiles[STAR_DISTANCE_COUNT][8];
    static const u32 streaks[STAR_DISTANCE_COUNT] = { 0x0B000000, 0x00C00000, 0x00040000 };
    for (u16 distance = 0; distance < STAR_DISTANCE_COUNT; distance++)
        for (u16 y = 0; y < 8; y++) tiles[distance][y] = y < length ? streaks[distance] : 0;
    VDP_loadTileData(length == 1 ? starTiles[0] : tiles[0], STAR_TILES, STAR_DISTANCE_COUNT, DMA_QUEUE_COPY);
}

static void moveStars(Stars* stars, u16 rush)
{
    stretchStars(stars, min(1 + rush / 2, 8));

    for (u16 distance = 0; distance < STAR_DISTANCE_COUNT; distance++)
        stars->drift[distance] += driftSpeeds[distance] * (1 + rush);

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
    setSparkle(TOWED_MAX);
    // The Z80 plays and loops the music with no more help from us.
    XGM2_play(music_title);

    u32 frame = 0;
    for (; !isPressed(JOY_readJoypad(JOY_1), BUTTON_START); frame++)
    {
        updateTitle(frame);
        blinkPressStart(frame);
        moveStars(stars, 0);
        SYS_doVBlankProcess();
    }
    hidePressStart();
    return frame;
}

// ---- The launch tunnel ----

// The start of every flight, in time with the music's intro. The ship races down the
// company's launch tunnel, which falls apart with every drum hit. Loose cargo tumbles
// past, so the player gets to steer, collect and tow before the real job begins.

// When the drums hit during the intro, in music frames. It has to match theme.mml.
static const u16 drumHits[] = {
    0, 36, 48, 72, 84,
    96, 132, 144, 168, 180,
    192, 216, 228, 240, 264, 276,
    288, 300, 306, 312, 318, 324, 330, 336, 342, 348, 354, 360, 372
};
#define DRUM_HITS (sizeof(drumHits) / sizeof(drumHits[0]))
#define SECOND_BAR 96

// A background is 256 pixels high and repeats, so the floor can pass by for ever. Like
// the stars, it moves in 1/256 pixels, and nothing jumps when the 16-bit number
// overflows. A hole stays where it is on the background and comes back every lap.
#define ENGINE_KICK (3 * SUBPIXELS)
#define ENGINE_KICK_FADE_SHIFT 3
#define TUNNEL_ACCELERATION 11
#define STAR_RUSH_AFTER_LAUNCH 24

#define PARCEL_SPREAD 72
#define PARCEL_AIM_SPEED (2 * FLYING_UNITS)
#define PARCELS_START 60
#define PARCELS_END (THEME_INTRO_FRAMES - 30)
#define FLASH_FRAMES 8

// Things that fly around move in 1/16 pixels.
#define FLYING_UNITS 16
typedef struct
{
    s16 x, y, speedX, speedY;
} Flying;

enum { FROM_ANYWHERE, FROM_THE_LEFT, FROM_THE_RIGHT, FROM_THE_MIDDLE, FROM_THE_SIDES, COLLAPSE_COUNT };

typedef struct
{
    u32 titleFrame;
    u16 settleFramesLeft;
    u16 floorScroll, floorSpeed, engineKick;
    u16 nextHit;
    u16 collapse;
    bool isTorn[FLOOR_PLATE_ROWS][FLOOR_PLATE_COLUMNS];
    bool isLetterLoose[TITLE_LENGTH];
    Flying letters[TITLE_LENGTH];
    Flying plates[FLYING_PLATES];
    u16 plateAges[FLYING_PLATES];
    u16 nextPlate;
    Flying parcels[TUNNEL_PARCELS];
    u16 parcelKinds[TUNNEL_PARCELS];
    u16 nextParcel, nextParcelTime, parcelInterval;
    bool hasCaught;
    u16 flashFramesLeft, starRush;
    u16 floorRowsLeft;
    bool isInSpace;
} Tunnel;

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

static void drawFloor(void)
{
    for (u16 row = 0; row < BACKGROUND_ROWS; row++)
        for (u16 column = 0; column < SCREEN_COLUMNS; column++)
            drawFloorTile(column, row, row < STRIPED_ROWS ? FLOOR_STRIPES : plateTile(column, row));
    for (u16 i = 0; i < sizeof(floorDamage) / sizeof(floorDamage[0]); i++)
        drawFloorTile(floorDamage[i].column, floorDamage[i].row, floorDamage[i].tile);
}

static Flying throwFrom(s16 x, s16 y)
{
    return (Flying) {
        .x = x * FLYING_UNITS,
        .y = y * FLYING_UNITS,
        .speedX = (s16) randomBelow(6 * FLYING_UNITS) - 3 * FLYING_UNITS,
        .speedY = (s16) randomBelow(3 * FLYING_UNITS) - 2 * FLYING_UNITS
    };
}

static bool isOnScreen(const Flying* thing)
{
    return thing->y < SCREEN_HEIGHT * FLYING_UNITS;
}

static void hideFlying(Flying* thing)
{
    *thing = (Flying) { .y = SCREEN_HEIGHT * FLYING_UNITS };
}

static void moveFlying(Flying* thing)
{
    if (!isOnScreen(thing)) return;
    thing->x += thing->speedX;
    thing->y += thing->speedY;
}

// Whatever comes loose is left behind by the ship, faster and faster.
static void leaveBehind(Flying* thing)
{
    thing->speedY += FLYING_UNITS / 4;
    moveFlying(thing);
}

static void placeFlying(u16 sprite, const Flying* thing, u16 size, u16 tileAttributes)
{
    s16 x = thing->x / FLYING_UNITS;
    bool isVisible = isOnScreen(thing) && x > -LETTER_SIZE && x < SCREEN_WIDTH;
    if (isVisible) VDP_setSprite(sprite, x, thing->y / FLYING_UNITS, size, tileAttributes);
    else VDP_setSpritePosition(sprite, 0, SCREEN_HEIGHT);
}

// Where something painted on the floor is on the screen. The floor can also stick in
// above the top edge, which is a negative position.
static s16 floorToScreen(const Tunnel* tunnel, u16 y)
{
    return ((y + tunnel->floorScroll / SUBPIXELS + LETTER_SIZE) & 0xFF) - LETTER_SIZE;
}

static s16 letterY(const Tunnel* tunnel, u16 letter)
{
    s16 y = floorToScreen(tunnel, FLOOR_LETTERS_Y);
    if (tunnel->titleFrame < TITLE_LANDED_FRAME) y -= heightAboveLanding(letter, tunnel->titleFrame);
    if (tunnel->settleFramesLeft == 0) return y;
    s16 settling = waveOffset(letter, tunnel->titleFrame) + TITLE_Y - FLOOR_LETTERS_Y;
    return y + settling * (s16) tunnel->settleFramesLeft / BAY_SETTLE_FRAMES;
}

static void tearLetter(Tunnel* tunnel, u16 letter)
{
    if (tunnel->isLetterLoose[letter]) return;
    tunnel->letters[letter] = throwFrom(TITLE_X + letter * LETTER_SIZE, letterY(tunnel, letter));
    tunnel->isLetterLoose[letter] = TRUE;
}

static void throwPlate(Tunnel* tunnel, s16 x, s16 y)
{
    tunnel->plates[tunnel->nextPlate] = throwFrom(x, y);
    tunnel->plateAges[tunnel->nextPlate] = 0;
    tunnel->nextPlate = (tunnel->nextPlate + 1) % FLYING_PLATES;
}

static void tearPlate(Tunnel* tunnel, u16 column, u16 row)
{
    tunnel->isTorn[row][column] = TRUE;
    VDP_clearTileMapRect(BG_A, column * FLOOR_PLATE_TILES, row * FLOOR_PLATE_TILES, FLOOR_PLATE_TILES, FLOOR_PLATE_TILES);
    throwPlate(tunnel, column * PLATE_SIZE, floorToScreen(tunnel, row * PLATE_SIZE));

    s16 letter = column - TITLE_X / PLATE_SIZE;
    if (row == FLOOR_LETTERS_Y / PLATE_SIZE && letter >= 0 && letter < TITLE_LENGTH) tearLetter(tunnel, letter);
}

// The lowest number goes first.
static u16 collapseOrder(u16 collapse, u16 column)
{
    u16 fromMiddle = abs(2 * column - (FLOOR_PLATE_COLUMNS - 1));
    switch (collapse)
    {
        case FROM_THE_LEFT: return column;
        case FROM_THE_RIGHT: return FLOOR_PLATE_COLUMNS - column;
        case FROM_THE_MIDDLE: return fromMiddle;
        case FROM_THE_SIDES: return FLOOR_PLATE_COLUMNS - fromMiddle;
        default: return 0;
    }
}

// Tries a few random plates and tears the one that should go first. That way each
// collapse has a direction, but never goes the same way twice.
#define PLATE_TRIES 8
static void tearSomePlate(Tunnel* tunnel)
{
    s16 bestColumn = -1;
    u16 bestRow = 0;
    for (u16 i = 0; i < PLATE_TRIES; i++)
    {
        u16 column = randomBelow(FLOOR_PLATE_COLUMNS);
        u16 row = randomBelow(FLOOR_PLATE_ROWS);
        bool isVisible = floorToScreen(tunnel, row * PLATE_SIZE) < SCREEN_HEIGHT - PLATE_SIZE;
        if (tunnel->isTorn[row][column] || !isVisible) continue;
        if (bestColumn >= 0 && collapseOrder(tunnel->collapse, column) >= collapseOrder(tunnel->collapse, bestColumn)) continue;
        bestColumn = column;
        bestRow = row;
    }
    if (bestColumn >= 0) tearPlate(tunnel, bestColumn, bestRow);
}

static void hitDrum(Tunnel* tunnel, u16 time)
{
    tunnel->engineKick = ENGINE_KICK;
    tearSomePlate(tunnel);
    if (time >= SECOND_BAR) tearSomePlate(tunnel);
}

static void throwParcel(Tunnel* tunnel, u16 time, s16 playerX, u16 missingKind)
{
    s16 x = playerX + (s16) randomBelow(2 * PARCEL_SPREAD) - PARCEL_SPREAD;
    Flying* parcel = &tunnel->parcels[tunnel->nextParcel];
    *parcel = throwFrom(clamp(x, 0, RIGHTMOST_X), JUST_ABOVE_SCREEN);
    parcel->speedX /= 8;
    parcel->speedY = 3 * FLYING_UNITS + randomBelow(2 * FLYING_UNITS);
    tunnel->parcelKinds[tunnel->nextParcel] = tunnel->hasCaught || missingKind == NO_PARCEL ? randomBelow(PARCEL_KIND_COUNT) : missingKind;
    tunnel->nextParcel = (tunnel->nextParcel + 1) % TUNNEL_PARCELS;
    tunnel->nextParcelTime = time + tunnel->parcelInterval + randomBelow(tunnel->parcelInterval);
}

static void catchParcels(Tunnel* tunnel, Rope* rope, LostCargo* lost, Vect2D_s16 ship)
{
    for (u16 i = 0; i < TUNNEL_PARCELS; i++)
    {
        Flying* parcel = &tunnel->parcels[i];
        if (!isOnScreen(parcel)) continue;
        Catcher catcher = findCatcher(rope, ship, parcel->x / FLYING_UNITS, parcel->y / FLYING_UNITS, 0);
        if (catcher == NOBODY) continue;
        hideFlying(parcel);
        tunnel->hasCaught = TRUE;
        collect(rope, lost, tunnel->parcelKinds[i], catcher);
    }
}

static void placeTunnel(const Tunnel* tunnel)
{
    for (u16 letter = 0; letter < TITLE_LENGTH; letter++)
    {
        u16 tile = TILE_ATTR_FULL(PAINT_PALETTE, TRUE, FALSE, FALSE, LETTER_TILES + titleLetters[letter] * TILES_PER_LETTER);
        u16 size = SPRITE_SIZE(LETTER_SIDE_TILES, LETTER_SIDE_TILES);
        if (tunnel->isLetterLoose[letter]) placeFlying(LOOSE_LETTER_SPRITES + letter, &tunnel->letters[letter], size, tile);
        else VDP_setSprite(LOOSE_LETTER_SPRITES + letter, TITLE_X + letter * LETTER_SIZE, letterY(tunnel, letter), size, tile);
    }
    for (u16 i = 0; i < FLYING_PLATES; i++)
    {
        // A sprite can't rotate, but it can be drawn flatter, thin, flatter and upside
        // down, and full again. That looks like a plate tumbling through the air.
        static const u8 turns[] = { 0, 1, 2, 1 };
        u16 step = (tunnel->plateAges[i] / 4) % 8;
        bool isUpsideDown = step >= 3 && step < 7;
        u16 tile = PLATE_TILES + turns[step % 4] * TILES_PER_PLATE;
        placeFlying(PLATE_SPRITES + i, &tunnel->plates[i], SPRITE_SIZE(FLOOR_PLATE_TILES, FLOOR_PLATE_TILES), TILE_ATTR_FULL(FLOOR_PALETTE, TRUE, isUpsideDown, FALSE, tile));
    }
    for (u16 i = 0; i < TUNNEL_PARCELS; i++)
        placeFlying(TUNNEL_PARCEL_SPRITES + i, &tunnel->parcels[i], SPRITE_SIZE(1, 1), TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, PARCEL_TILES + tunnel->parcelKinds[i]));
}

static void moveLooseThings(Tunnel* tunnel)
{
    for (u16 i = 0; i < TITLE_LENGTH; i++) if (tunnel->isLetterLoose[i]) leaveBehind(&tunnel->letters[i]);
    for (u16 i = 0; i < FLYING_PLATES; i++)
    {
        leaveBehind(&tunnel->plates[i]);
        tunnel->plateAges[i]++;
    }
    for (u16 i = 0; i < TUNNEL_PARCELS; i++) moveFlying(&tunnel->parcels[i]);
}

// Until the first parcel has been caught, they are what the company wants and steer towards
// the ship. Everyone should see what the job is, even without touching the controller.
static void aimParcels(Tunnel* tunnel, s16 playerX)
{
    if (tunnel->hasCaught) return;
    for (u16 i = 0; i < TUNNEL_PARCELS; i++)
    {
        Flying* parcel = &tunnel->parcels[i];
        s16 distance = playerX * FLYING_UNITS - parcel->x;
        parcel->speedX = clamp(distance / 8, -PARCEL_AIM_SPEED, PARCEL_AIM_SPEED);
    }
}

static void rushThroughTunnel(Tunnel* tunnel, u16 time, s16 playerX, u16 missingKind)
{
    while (tunnel->nextHit < DRUM_HITS && time >= drumHits[tunnel->nextHit])
    {
        hitDrum(tunnel, time);
        tunnel->nextHit++;
    }
    if (time >= tunnel->nextParcelTime && time < PARCELS_END) throwParcel(tunnel, time, playerX, missingKind);

    tunnel->titleFrame++;
    if (tunnel->settleFramesLeft > 0) tunnel->settleFramesLeft--;
    tunnel->floorSpeed = tunnel->engineKick + (time < SECOND_BAR ? 0 : (time - SECOND_BAR) * TUNNEL_ACCELERATION);
    tunnel->engineKick -= tunnel->engineKick >> ENGINE_KICK_FADE_SHIFT;
    tunnel->floorScroll += tunnel->floorSpeed;
    tunnel->starRush = tunnel->floorSpeed / SUBPIXELS;
    scrollFloor(tunnel->floorScroll / SUBPIXELS);
}

static void shootIntoSpace(Tunnel* tunnel)
{
    for (u16 letter = 0; letter < TITLE_LENGTH; letter++) tearLetter(tunnel, letter);
    tunnel->isInSpace = TRUE;
    tunnel->flashFramesLeft = FLASH_FRAMES;
    tunnel->starRush = STAR_RUSH_AFTER_LAUNCH;
}

// Clearing the whole floor takes too long for one frame, so it goes in four parts, hidden
// by the flash.
#define ROWS_CLEARED_PER_FRAME (BACKGROUND_ROWS / 4)
_Static_assert(FLASH_FRAMES > 4, "The flash has to hide the floor until all of it is gone");
static void blowAwayFloor(Tunnel* tunnel)
{
    for (u16 i = 0; i < 2; i++) tearSomePlate(tunnel);
    tunnel->floorRowsLeft -= ROWS_CLEARED_PER_FRAME;
    VDP_clearTileMapRect(BG_A, 0, tunnel->floorRowsLeft, SCREEN_COLUMNS, ROWS_CLEARED_PER_FRAME);
    for (u16 row = tunnel->floorRowsLeft; row < tunnel->floorRowsLeft + ROWS_CLEARED_PER_FRAME; row += FLOOR_PLATE_TILES)
        memset(tunnel->isTorn[row / FLOOR_PLATE_TILES], TRUE, sizeof(tunnel->isTorn[0]));
    if (tunnel->floorRowsLeft == 0) scrollFloor(0);
}

static void calmDown(Tunnel* tunnel)
{
    if (tunnel->floorRowsLeft > 0) blowAwayFloor(tunnel);
    if (tunnel->flashFramesLeft > 0)
    {
        tunnel->flashFramesLeft--;
        u16 level = tunnel->flashFramesLeft * 2;
        u16 color = level << 8 | level << 4 | level;
        PAL_setColors(0, &color, 1, DMA_QUEUE_COPY);
    }
    if (tunnel->starRush > 0) tunnel->starRush--;
}

static bool isShowOver(const Tunnel* tunnel)
{
    if (!tunnel->isInSpace || tunnel->starRush > 0) return FALSE;
    for (u16 i = 0; i < TITLE_LENGTH; i++) if (isOnScreen(&tunnel->letters[i])) return FALSE;
    for (u16 i = 0; i < FLYING_PLATES; i++) if (isOnScreen(&tunnel->plates[i])) return FALSE;
    for (u16 i = 0; i < TUNNEL_PARCELS; i++) if (isOnScreen(&tunnel->parcels[i])) return FALSE;
    return TRUE;
}

static void updateTunnel(Tunnel* tunnel, s16 playerX, u16 missingKind)
{
    if (tunnel->isInSpace) calmDown(tunnel);
    else if (isThemeIntroOver()) shootIntoSpace(tunnel);
    else rushThroughTunnel(tunnel, XGM2_getElapsed(), playerX, missingKind);
    aimParcels(tunnel, playerX);
    moveLooseThings(tunnel);
    placeTunnel(tunnel);
}

// A rope that is full before the flight has begun leaves nothing to look forward to.
#define SPARSE_PARCEL_INTERVAL 40

static void setUpTunnel(Tunnel* tunnel, u32 titleFrame, bool isAfterTitle, bool areParcelsSparse)
{
    bool isAvalanche = randomBelow(4) == 0;
    memset(tunnel, 0, sizeof(*tunnel));
    tunnel->titleFrame = titleFrame;
    tunnel->settleFramesLeft = isAfterTitle ? BAY_SETTLE_FRAMES : 0;
    tunnel->collapse = randomBelow(COLLAPSE_COUNT);
    tunnel->nextParcelTime = PARCELS_START;
    tunnel->floorRowsLeft = BACKGROUND_ROWS;
    tunnel->parcelInterval = isAvalanche ? 8 : 18;
    if (areParcelsSparse) tunnel->parcelInterval = SPARSE_PARCEL_INTERVAL;
    for (u16 i = 0; i < FLYING_PLATES; i++) hideFlying(&tunnel->plates[i]);
    for (u16 i = 0; i < TUNNEL_PARCELS; i++) hideFlying(&tunnel->parcels[i]);
}

// SGDK moves the colours a step closer in every vertical blank, while the game goes on.
static void fadeToBayColors(void)
{
    u16 colors[16 + 32];
    memcpy(colors, gameColors, sizeof(gameColors));
    memcpy(&colors[16], bayColors, sizeof(bayColors));
    PAL_fadeTo(paletteColor(PAL0, 0), paletteColor(FLOOR_PALETTE, 15), colors, BAY_SETTLE_FRAMES, TRUE);
}

// The floor is drawn in black first. Then the colours fade in, and the VDP does the
// rest: no tile has to change. The title's letters become the paint on the floor.
static void openTunnel(const Tunnel* tunnel)
{
    placeTunnel(tunnel);
    sendSprites();
    SYS_doVBlankProcess();

    PAL_setPalette(FLOOR_PALETTE, palette_black, CPU);
    drawFloor();
    scrollFloor(0);
    fadeToBayColors();
}

// ---- The handover ----

// The platform slides past below the ship, with a hatch in it. Every parcel that touches the
// hatch falls in, but the rope stays. Its rows are counted from the bottom, because that's
// the end that comes first.
#define PLATFORM_SPEED 1
#define SHRINK_FRAMES 6

typedef struct
{
    s16 x, y;
    u16 kind;
    u16 age;
} DroppedParcel;

typedef struct
{
    u16 kind;
    s16 orderSlot;
} Arrival;
#define NOT_ORDERED -1

typedef struct
{
    u16 firstColumn, columns, rows;
    u16 hatchColumn, hatchColumns;
    u16 hatchRow, hatchRows;
} Platform;

typedef struct
{
    Platform platform;
    u16 scroll;
    u16 rowsDrawn;
    DroppedParcel dropped[TOWED_MAX];
    u16 droppedCount;
    Arrival arrived[TOWED_MAX];
    u16 arrivedCount;
    bool isTicked[ORDER_MAX];
    u16 tickedCount;
} Handover;

static u16 floorAttributes(u16 tile, bool isMirrored)
{
    return TILE_ATTR_FULL(FLOOR_PALETTE, FALSE, FALSE, isMirrored, FLOOR_TILES + tile);
}

// Stripes around the hatch and arrows that point at it.
static u16 platformTile(const Platform* platform, u16 column, u16 row)
{
    if (row >= platform->rows) return 0;
    s16 columns = platform->hatchColumns;
    s16 rows = platform->hatchRows;
    s16 besideHatch = column - platform->hatchColumn;
    s16 aboveHatch = row - platform->hatchRow;
    bool isInHatchColumns = besideHatch >= 0 && besideHatch < columns;
    if (isInHatchColumns && aboveHatch >= 0 && aboveHatch < rows) return floorAttributes(FLOOR_HATCH, FALSE);
    if (row == 0 || row == platform->rows - 1) return floorAttributes(FLOOR_STRIPES, FALSE);
    if (besideHatch >= -1 && besideHatch <= columns && aboveHatch >= -1 && aboveHatch <= rows) return floorAttributes(FLOOR_STRIPES, FALSE);

    bool isArrowRow = aboveHatch < -2 && (row % 3 == 1);
    if (isArrowRow && besideHatch == columns / 2 - 1) return floorAttributes(FLOOR_ARROW, FALSE);
    if (isArrowRow && besideHatch == columns / 2) return floorAttributes(FLOOR_ARROW, TRUE);
    return floorAttributes(plateTile(column, platform->rows - 1 - row), FALSE);
}

// The background is only 32 rows high, but it repeats. So each row is drawn just before it
// slides in at the top, over one that has left at the bottom.
static u16 slidingBackgroundRow(u16 row)
{
    return BACKGROUND_ROWS - 1 - row % BACKGROUND_ROWS;
}

static bool isRowDue(u16 row, u16 scroll)
{
    return row * BLOCK_SIZE < scroll + BLOCK_SIZE;
}

// After the platform come empty rows.
static void drawPlatformRow(const Platform* platform, u16 row)
{
    u16 tiles[SCREEN_COLUMNS] = { 0 };
    u16 endColumn = platform->firstColumn + platform->columns;
    for (u16 column = platform->firstColumn; column < endColumn; column++) tiles[column] = platformTile(platform, column, row);
    VDP_setTileMapDataRow(BG_A, tiles, slidingBackgroundRow(row), 0, SCREEN_COLUMNS, DMA_QUEUE_COPY);
}

#define HATCH_MARGIN_COLUMNS 3
static void setUpHandover(Handover* handover, u16 hatchColumns)
{
    memset(handover, 0, sizeof(*handover));
    handover->platform = (Platform) {
        .columns = SCREEN_COLUMNS,
        .rows = 22,
        .hatchColumn = HATCH_MARGIN_COLUMNS + randomBelow(SCREEN_COLUMNS - hatchColumns - 2 * HATCH_MARGIN_COLUMNS),
        .hatchColumns = hatchColumns,
        .hatchRow = 13,
        .hatchRows = 5
    };
    hideSprites(TICK_SPRITES, 2 * ORDER_MAX + TOWED_MAX);
}

// The hatches along the way are small docks at the edge farthest from the ship, so you have to
// cross the field to reach them.
static void setUpDropOff(Handover* handover, s16 shipX)
{
    bool isOnTheLeft = shipX > SCREEN_WIDTH / 2;
    u16 columns = DROP_OFF_HATCH_COLUMNS + 3;
    memset(handover, 0, sizeof(*handover));
    handover->platform = (Platform) {
        .firstColumn = isOnTheLeft ? 0 : SCREEN_COLUMNS - columns,
        .columns = columns,
        .rows = DROP_OFF_HATCH_ROWS + 2,
        .hatchColumn = isOnTheLeft ? 2 : SCREEN_COLUMNS - 2 - DROP_OFF_HATCH_COLUMNS,
        .hatchColumns = DROP_OFF_HATCH_COLUMNS,
        .hatchRow = 1,
        .hatchRows = DROP_OFF_HATCH_ROWS
    };
    hideSprites(DROPPED_SPRITES, TOWED_MAX);
}

static Vect2D_s16 hatchPlace(const Handover* handover)
{
    return (Vect2D_s16) {
        .x = handover->platform.hatchColumn * BLOCK_SIZE,
        .y = handover->scroll - (handover->platform.hatchRow + handover->platform.hatchRows) * BLOCK_SIZE
    };
}

static bool isPlatformGone(const Handover* handover)
{
    return handover->scroll >= handover->platform.rows * BLOCK_SIZE + SCREEN_HEIGHT;
}

// Nothing hangs lower than this, so the hatch has passed the whole rope.
#define HATCH_PASSED_Y (PLAYER_START_Y + 2 * BLOCK_SIZE)
static bool hasHatchPassed(const Handover* handover)
{
    return hatchPlace(handover).y >= HATCH_PASSED_Y;
}

static void slidePlatform(Handover* handover)
{
    for (u16 i = 0; i < handover->droppedCount; i++)
    {
        handover->dropped[i].y += PLATFORM_SPEED;
        handover->dropped[i].age++;
    }
    if (isPlatformGone(handover)) return;
    handover->scroll += PLATFORM_SPEED;
    if (isRowDue(handover->rowsDrawn, handover->scroll))
    {
        drawPlatformRow(&handover->platform, handover->rowsDrawn);
        handover->rowsDrawn++;
    }
    scrollFloor(handover->scroll);
}

static bool isInHatch(const Handover* handover, Vect2D_s16 parcel)
{
    Vect2D_s16 hatch = hatchPlace(handover);
    s16 x = parcel.x + BLOCK_SIZE / 2 - hatch.x;
    s16 y = parcel.y + BLOCK_SIZE / 2 - hatch.y;
    return x >= 0 && x < (s16) handover->platform.hatchColumns * BLOCK_SIZE && y >= 0 && y < (s16) handover->platform.hatchRows * BLOCK_SIZE;
}

static s16 tickOff(Handover* handover, const Order* order, u16 kind)
{
    for (u16 i = 0; i < order->count; i++)
    {
        if (order->kinds[i] != kind || handover->isTicked[i]) continue;
        handover->isTicked[i] = TRUE;
        handover->tickedCount++;
        return i;
    }
    return NOT_ORDERED;
}

static void dropParcels(Handover* handover, const Order* order, Rope* rope)
{
    for (u16 i = 0; i < rope->count && handover->droppedCount < TOWED_MAX; i++)
    {
        TowedParcel* parcel = &rope->parcels[i];
        Vect2D_s16 place = nearestPixel(parcel);
        if (parcel->kind == NO_PARCEL || !isInHatch(handover, place)) continue;
        s16 orderSlot = tickOff(handover, order, parcel->kind);
        handover->dropped[handover->droppedCount++] = (DroppedParcel) { .x = place.x, .y = place.y, .kind = parcel->kind };
        handover->arrived[handover->arrivedCount++] = (Arrival) { .kind = parcel->kind, .orderSlot = orderSlot };
        playDeliverySound(orderSlot != NOT_ORDERED || !hasOrder(order));
        parcel->kind = NO_PARCEL;
    }
}

// Each parcel in a delivery is worth one more than the one before. So a full rope is worth almost
// twice as much as two half ones, and it pays to wait.
static u16 pointsFor(u16 parcels)
{
    return parcels * (parcels + 1) / 2;
}

// The points rise from the hatch, while everything else on the dock slides down.
#define POINTS_FRAMES 40
#define POINTS_SPEED 1
static void placePoints(u16 sprite, const DroppedParcel* parcel, u16 number, u16 age)
{
    s16 width = TILES_PER_POINTS * BLOCK_SIZE;
    s16 x = clamp(parcel->x - (width - BLOCK_SIZE) / 2, 0, SCREEN_WIDTH - width);
    s16 y = parcel->y - age * (PLATFORM_SPEED + POINTS_SPEED);
    VDP_setSprite(sprite, x, y, SPRITE_SIZE(TILES_PER_POINTS, 1), TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, POINTS_TILES + number * TILES_PER_POINTS));
}

// When a parcel has shrunk away, its sprite is free to show what it was worth.
#define GONE_FRAMES ((SMALL_PARCEL_SIZES + 1) * SHRINK_FRAMES)
static void placeDroppedParcels(const Handover* handover, bool hasPoints)
{
    for (u16 i = 0; i < handover->droppedCount; i++)
    {
        const DroppedParcel* parcel = &handover->dropped[i];
        u16 shrunk = parcel->age / SHRINK_FRAMES;
        u16 tile = shrunk == 0 ? PARCEL_TILES + parcel->kind : SMALL_PARCEL_TILES + parcel->kind * SMALL_PARCEL_SIZES + shrunk - 1;
        if (parcel->age < GONE_FRAMES) placeSprite(DROPPED_SPRITES + i, parcel->x, parcel->y, tile);
        else if (hasPoints && parcel->age < GONE_FRAMES + POINTS_FRAMES) placePoints(DROPPED_SPRITES + i, parcel, i, parcel->age - GONE_FRAMES);
        else hideSprites(DROPPED_SPRITES + i, 1);
    }
}

static bool arePointsRising(const Handover* handover)
{
    return handover->droppedCount > 0 && handover->dropped[handover->droppedCount - 1].age <= GONE_FRAMES + POINTS_FRAMES;
}

// Every digit is a sprite with a tile from SGDK's font, which is always in the VDP's memory.
static void placeScore(u16 score)
{
    u16 digits[SCORE_DIGITS] = { 0 };
    u16 count = SCORE_ZEROS;
    for (u16 left = score; left > 0; left /= 10) digits[count++] = left % 10;
    if (score == 0) count = 0;
    hideSprites(SCORE_SPRITES + count, SCORE_DIGITS - count);
    for (u16 i = 0; i < count; i++) placeSprite(SCORE_SPRITES + i, CORNER_X + i * BLOCK_SIZE, CORNER_Y, TILE_FONT_INDEX + '0' - ' ' + digits[count - 1 - i]);
}
#define HIGHEST_SCORE (HANDOVERS_MAX * TOWED_MAX * (TOWED_MAX + 1) / 2)
_Static_assert(HIGHEST_SCORE < 1000, "There must be room for all the digits");

// The whole order, instead of only what is missing.
#define LIST_SPACING 13
static void placeList(const Handover* handover, const Order* order)
{
    for (u16 i = 0; i < order->count; i++)
    {
        s16 x = CORNER_X + i * LIST_SPACING;
        placeSprite(LIST_SPRITES + i, x, CORNER_Y, PARCEL_TILES + order->kinds[i]);
        if (handover->isTicked[i]) placeSprite(TICK_SPRITES + i, x + 2, CORNER_Y + 3, TICK_TILE);
    }
}

// ---- The delivery note ----

// Everything that was ordered and everything that arrived during one flight.
#define NOTE_SLOTS 9
typedef struct
{
    u16 ordered[NOTE_SLOTS];
    u16 orderedCount;
    Arrival arrived[HANDOVERS_MAX * TOWED_MAX];
    u16 arrivedCount;
} Delivery;

static void addToDelivery(Delivery* delivery, const Order* order, const Handover* handover)
{
    for (u16 i = 0; i < handover->arrivedCount; i++)
    {
        Arrival arrival = handover->arrived[i];
        if (arrival.orderSlot != NOT_ORDERED) arrival.orderSlot += delivery->orderedCount;
        delivery->arrived[delivery->arrivedCount++] = arrival;
    }
    for (u16 i = 0; i < order->count; i++) delivery->ordered[delivery->orderedCount++] = order->kinds[i];
}

// What was ordered next to what arrived. Then the stamp, which is always as proud.
#define NOTE_COLUMNS 28
#define NOTE_ROWS 22
#define NOTE_LEFT_COLUMN ((SCREEN_COLUMNS - NOTE_COLUMNS) / 2)
#define NOTE_BOTTOM_Y 200
#define NOTE_SPEED 8
#define NOTE_PARCELS_COLUMN 10
#define NOTE_LABELS_COLUMN 2

enum { ORDERED_ROW = 5, ARRIVED_ROW = 8, BONUS_ROW = 11 };

// Without an order there's nothing to compare with, so what arrived gets the whole note.
#define ONLY_ARRIVED_ROW ORDERED_ROW

typedef enum { ALWAYS, WITH_ORDER, WITHOUT_ORDER } NoteCondition;
static const struct { u8 column, row; NoteCondition condition; const char* text; } noteTexts[] = {
    { 2, 2, ALWAYS, "MONDRAVA INTERPLANETARY" },
    { NOTE_LABELS_COLUMN, ORDERED_ROW, WITH_ORDER, "ORDERED" },
    { NOTE_LABELS_COLUMN, ARRIVED_ROW, WITH_ORDER, "ARRIVED" },
    { NOTE_LABELS_COLUMN, BONUS_ROW, WITH_ORDER, "BONUS" },
    { NOTE_LABELS_COLUMN, ONLY_ARRIVED_ROW, WITHOUT_ORDER, "ARRIVED" }
};

static u16 paperAttributes(u16 tile, bool isUpsideDown)
{
    return TILE_ATTR_FULL(FLOOR_PALETTE, FALSE, isUpsideDown, FALSE, PAPER_TILES + tile);
}

static u16 noteTile(u16 row)
{
    if (row == 0) return paperAttributes(PAPER_EDGE, FALSE);
    if (row == NOTE_ROWS - 1) return paperAttributes(PAPER_EDGE, TRUE);
    return paperAttributes(row == 3 ? PAPER_LINE : PAPER_PLAIN, FALSE);
}

static void writeTexts(u16* tiles, u16 row, bool wasOrdered)
{
    NoteCondition skipped = wasOrdered ? WITHOUT_ORDER : WITH_ORDER;
    for (u16 i = 0; i < sizeof(noteTexts) / sizeof(noteTexts[0]); i++)
    {
        if (noteTexts[i].row != row || noteTexts[i].condition == skipped) continue;
        u16* tile = &tiles[noteTexts[i].column];
        for (const char* letter = noteTexts[i].text; *letter; letter++, tile++)
            if (*letter != ' ') *tile = TILE_ATTR_FULL(FLOOR_PALETTE, FALSE, FALSE, FALSE, PAPER_LETTER_TILES + *letter - 'A');
    }
}

// The big parcels were made for sprites, so their tiles go down each column first.
static u16 bigParcelTile(u16 palette, u16 kind, u16 column, u16 row)
{
    return TILE_ATTR_FULL(palette, FALSE, FALSE, FALSE, BIG_PARCEL_TILES + kind * TILES_PER_BIG_PARCEL + column * BIG_PARCEL_SIDE_TILES + row);
}

static void drawBigParcel(u16 palette, u16 kind, u16 column, u16 row)
{
    for (u16 y = 0; y < BIG_PARCEL_SIDE_TILES; y++)
        for (u16 x = 0; x < BIG_PARCEL_SIDE_TILES; x++)
            VDP_setTileMapXY(BG_A, bigParcelTile(palette, kind, x, y), column + x, row + y);
}

static void drawOrder(u16* tiles, const Delivery* delivery, u16 row)
{
    if (row < ORDERED_ROW || row >= ORDERED_ROW + BIG_PARCEL_SIDE_TILES) return;
    for (u16 i = 0; i < delivery->orderedCount * BIG_PARCEL_SIDE_TILES; i++)
        tiles[NOTE_PARCELS_COLUMN + i] = bigParcelTile(PAL0, delivery->ordered[i / BIG_PARCEL_SIDE_TILES], i % BIG_PARCEL_SIDE_TILES, row - ORDERED_ROW);
}

// The note slides in from the top, so its last row comes first.
static u16 noteBackgroundRow(u16 row)
{
    return slidingBackgroundRow(NOTE_ROWS - 1 - row);
}

static void drawNoteRow(const Delivery* delivery, u16 row)
{
    u16 tiles[NOTE_COLUMNS];
    for (u16 column = 0; column < NOTE_COLUMNS; column++) tiles[column] = noteTile(row);
    writeTexts(tiles, row, delivery->orderedCount > 0);
    drawOrder(tiles, delivery, row);
    VDP_setTileMapDataRow(BG_A, tiles, noteBackgroundRow(row), NOTE_LEFT_COLUMN, NOTE_COLUMNS, DMA_QUEUE_COPY);
}

static void showNextFrame(Stars* stars)
{
    probeMusicTime = XGM2_getElapsed();
    moveStars(stars, 0);
    sendSprites();
    SYS_doVBlankProcess();
}

static void waitForMusic(Stars* stars, u16 musicTime)
{
    while (XGM2_getElapsed() < musicTime) showNextFrame(stars);
}

static u16 nextMusicTime(u16 interval)
{
    return (XGM2_getElapsed() / interval + 1) * interval;
}

static void slideInNote(Stars* stars, const Delivery* delivery)
{
    u16 rowsDrawn = 0;
    for (u16 scroll = NOTE_SPEED; scroll <= NOTE_BOTTOM_Y; scroll += NOTE_SPEED)
    {
        while (rowsDrawn < NOTE_ROWS && isRowDue(rowsDrawn, scroll))
        {
            drawNoteRow(delivery, NOTE_ROWS - 1 - rowsDrawn);
            rowsDrawn++;
        }
        scrollFloor(scroll);
        showNextFrame(stars);
    }
}

static void drawArrival(u16 kind, u16 slot, u16 row)
{
    drawBigParcel(PAL0, kind, NOTE_LEFT_COLUMN + NOTE_PARCELS_COLUMN + slot * BIG_PARCEL_SIDE_TILES, noteBackgroundRow(row));
}

// The stamp is there long enough to laugh at before the tune is over. Otherwise the tune would
// start again, only to be cut off by the next flight.
#define THEME_END THEME_PART_START(THEME_PART_COUNT)
#define FADE_FRAMES 16
#define SHORTEST_LOOK_FRAMES 160
#define LAST_STAMP_BAR ((THEME_END - FADE_FRAMES - SHORTEST_LOOK_FRAMES - THEME_INTRO_FRAMES) / THEME_FRAMES_PER_BAR)
#define LAST_STAMP_TIME (THEME_INTRO_FRAMES + LAST_STAMP_BAR * THEME_FRAMES_PER_BAR)
#define STAMP_FALL_FRAMES 8

// The more you bring, the faster it's counted, but always in time with the music.
static u16 framesPerArrival(u16 arrivals)
{
    static const u8 paces[] = { THEME_FRAMES_PER_BEAT / 2, THEME_FRAMES_PER_BEAT / 4, THEME_FRAMES_PER_BEAT / 6 };
    s16 framesLeft = LAST_STAMP_TIME - STAMP_FALL_FRAMES - (s16) XGM2_getElapsed();
    for (u16 i = 0; i < sizeof(paces); i++) if (arrivals * paces[i] <= framesLeft) return paces[i];
    return THEME_FRAMES_PER_BEAT / 8;
}

// One at a time, in time with the music. What nobody ordered is a bonus, and there can be
// several rows of it.
static void showArrivals(Stars* stars, const Delivery* delivery)
{
    bool wasOrdered = delivery->orderedCount > 0;
    u16 firstRow = wasOrdered ? BONUS_ROW : ONLY_ARRIVED_ROW;
    u16 bonusCount = 0;
    if (delivery->arrivedCount == 0) return;
    waitForMusic(stars, nextMusicTime(THEME_FRAMES_PER_BEAT));
    u16 pace = framesPerArrival(delivery->arrivedCount);
    for (u16 i = 0; i < delivery->arrivedCount; i++)
    {
        u16 kind = delivery->arrived[i].kind;
        s16 slot = delivery->arrived[i].orderSlot;
        bool isOrdered = slot != NOT_ORDERED;
        if (isOrdered) drawArrival(kind, slot, ARRIVED_ROW);
        else
        {
            drawArrival(kind, bonusCount % NOTE_SLOTS, firstRow + bonusCount / NOTE_SLOTS * BIG_PARCEL_SIDE_TILES);
            bonusCount++;
        }
        playDeliverySound(isOrdered || !wasOrdered);
        waitForMusic(stars, nextMusicTime(pace));
    }
}

static void placeStamp(u16 firstSprite, u16 firstTile, u16 columns, u16 rows, s16 x, s16 y)
{
    for (u16 row = 0; row < rows; row++)
        for (u16 column = 0; column < columns; column++)
        {
            u16 block = row * columns + column;
            u16 tile = TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, firstTile + block * TILES_PER_STAMP_BLOCK);
            VDP_setSprite(firstSprite + block, x + column * STAMP_BLOCK_SIZE, y + row * STAMP_BLOCK_SIZE, SPRITE_SIZE(4, 4), tile);
        }
}

// The stamp falls faster and faster, and then everything shakes.
#define STAMP_SHAKE_FRAMES 12
#define STAMP_FLASH_FRAMES 2
static void slamStamp(Stars* stars, u16 firstSprite, u16 firstTile, u16 columns, u16 rows, s16 y)
{
    s16 x = (SCREEN_WIDTH - columns * STAMP_BLOCK_SIZE) / 2;
    for (s16 frame = 0; frame < STAMP_FALL_FRAMES; frame++)
    {
        s16 height = 3 * (STAMP_FALL_FRAMES * STAMP_FALL_FRAMES - frame * frame);
        placeStamp(firstSprite, firstTile, columns, rows, x, y - height);
        showNextFrame(stars);
    }
    playStampSound();
    for (s16 framesLeft = STAMP_SHAKE_FRAMES; framesLeft >= 0; framesLeft--)
    {
        s16 shake = framesLeft % 2 == 0 ? framesLeft / 2 : -framesLeft / 2;
        placeStamp(firstSprite, firstTile, columns, rows, x + shake, y);
        if (framesLeft > STAMP_SHAKE_FRAMES - STAMP_FLASH_FRAMES) whitenSprites(firstSprite, columns * rows);
        VDP_setHorizontalScroll(BG_A, shake);
        showNextFrame(stars);
    }
}

// The VDP shows at most 320 sprite pixels per line, and the stamps are 224 and 160 wide.
// So they must not share a line, or the end of the second one disappears.
#define DELIVERED_Y 104
#define DELIVERED_ELSEWHERE_Y 56
#define ELSEWHERE_Y (DELIVERED_ELSEWHERE_Y + DELIVERED_STAMP_ROWS * STAMP_BLOCK_SIZE)
static void stampDelivered(Stars* stars, bool hasArrived)
{
    waitForMusic(stars, nextMusicTime(THEME_FRAMES_PER_BAR) - STAMP_FALL_FRAMES);
    slamStamp(stars, DELIVERED_SPRITES, DELIVERED_STAMP_TILES, DELIVERED_STAMP_COLUMNS, DELIVERED_STAMP_ROWS, hasArrived ? DELIVERED_Y : DELIVERED_ELSEWHERE_Y);
    if (hasArrived) return;
    waitForMusic(stars, nextMusicTime(THEME_FRAMES_PER_BAR) - STAMP_FALL_FRAMES);
    slamStamp(stars, ELSEWHERE_SPRITES, ELSEWHERE_STAMP_TILES, ELSEWHERE_STAMP_COLUMNS, ELSEWHERE_STAMP_ROWS, ELSEWHERE_Y);
}

static void showDeliveryNote(Stars* stars, const Delivery* delivery)
{
    hideSprites(0, SPRITE_COUNT);
    VDP_clearTileMapRect(BG_A, 0, 0, SCREEN_COLUMNS, BACKGROUND_ROWS);
    slideInNote(stars, delivery);
    showArrivals(stars, delivery);
    stampDelivered(stars, delivery->arrivedCount > 0);
    probeStampCount++;
    u16 now = XGM2_getElapsed();
    waitForMusic(stars, max(THEME_END - FADE_FRAMES, now + SHORTEST_LOOK_FRAMES));
}

// ---- The end of the journey ----

// Everything you delivered rains down into one pile, and gets the same stamp as always. The
// theme just plays on, because the journey ends where it starts over.
typedef struct
{
    u8 kinds[PILE_MAX];
    u16 count;
} Pile;

#define DEPOT_ROW 26
#define DEPOT_Y (DEPOT_ROW * BLOCK_SIZE)
#define DEPOT_ROWS 2

static void addToPile(Pile* pile, const Delivery* delivery)
{
    for (u16 i = 0; i < delivery->arrivedCount; i++) pile->kinds[pile->count++] = delivery->arrived[i].kind;
}

static u16 pileWidth(u16 count)
{
    u16 width = 0;
    for (u16 room = 0; room < count; room += width) width++;
    return width;
}

// Each layer is one parcel narrower than the one below. The background can only show it in whole
// tiles, so a layer can't rest in the middle of two parcels.
static Vect2D_s16 placeInPile(u16 width, u16 number)
{
    s16 y = DEPOT_Y - BLOCK_SIZE;
    while (number >= width)
    {
        number -= width;
        width--;
        y -= BLOCK_SIZE;
    }
    return (Vect2D_s16) { .x = (SCREEN_COLUMNS / 2 - width / 2 + number) * BLOCK_SIZE, .y = y };
}

static void openDepot(Stars* stars)
{
    hideSprites(0, SPRITE_COUNT);
    VDP_clearTileMapRect(BG_A, 0, 0, SCREEN_COLUMNS, BACKGROUND_ROWS);
    scrollFloor(0);
    for (u16 row = 0; row < DEPOT_ROWS; row++)
        for (u16 column = 0; column < SCREEN_COLUMNS; column++)
            drawFloorTile(column, DEPOT_ROW + row, row == 0 ? FLOOR_STRIPES : plateTile(column, row - 1));
    fadeToBayColors();
    for (u16 frame = 0; frame <= BAY_SETTLE_FRAMES; frame++) showNextFrame(stars);
    PAL_setPalette(PILE_PALETTE, gameColors, DMA_QUEUE_COPY);
}

#define FRAMES_PER_RAINDROP (THEME_FRAMES_PER_BEAT / 8)
static s16 fallenAfter(u16 frames)
{
    return frames * frames / 8;
}
#define LONGEST_FALL_FRAMES (RAIN_MAX * FRAMES_PER_RAINDROP)
_Static_assert(LONGEST_FALL_FRAMES * LONGEST_FALL_FRAMES / 8 > DEPOT_Y, "Every parcel must land before its sprite is needed again");

// The pile can be more than 300 parcels, and the VDP has 80 sprites. So a parcel is only a sprite while it falls, and becomes part of the background when
// it lands.
static void rainParcels(Stars* stars, const Pile* pile)
{
    u16 width = pileWidth(pile->count);
    u16 start = nextMusicTime(THEME_FRAMES_PER_BAR);
    waitForMusic(stars, start);
    for (u16 landed = 0; landed < pile->count;)
    {
        u16 time = XGM2_getElapsed() - start;
        u16 thrown = min(time / FRAMES_PER_RAINDROP + 1, pile->count);
        hideSprites(RAIN_SPRITES, RAIN_MAX);
        for (u16 i = landed; i < thrown; i++)
        {
            Vect2D_s16 place = placeInPile(width, i);
            s16 y = fallenAfter(time - i * FRAMES_PER_RAINDROP) - BLOCK_SIZE;
            if (y >= place.y && i == landed)
            {
                landed++;
                VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PILE_PALETTE, FALSE, FALSE, FALSE, PARCEL_TILES + pile->kinds[i]), place.x / BLOCK_SIZE, place.y / BLOCK_SIZE);
                playDeliverySound(TRUE);
                setSparkle(TOWED_MAX * landed / pile->count);
            }
            else placeSprite(RAIN_SPRITES + i % RAIN_MAX, place.x, min(y, place.y), PARCEL_TILES + pile->kinds[i]);
        }
        showNextFrame(stars);
    }
    probePileCount = pile->count;
}

// A red stamp would drown in a colourful pile. The pile has a copy of the parcels' colours to
// itself, so halving 16 numbers dims all of it. Each colour has three bits of red, green and
// blue, and the mask removes the bits that end up in the wrong place.
static void dimPile(void)
{
    u16 dimmed[16];
    for (u16 i = 0; i < 16; i++) dimmed[i] = (gameColors[i] >> 1) & 0x666;
    PAL_setPalette(PILE_PALETTE, dimmed, DMA_QUEUE_COPY);
}

#define FRAMES_BEFORE_PRESS_START 240
#define PILE_PRESS_START_ROW 3
static void waitForStart(Stars* stars)
{
    for (u32 frame = 0; !isPressed(JOY_readJoypad(JOY_1), BUTTON_START); frame++)
    {
        if (frame == FRAMES_BEFORE_PRESS_START) VDP_drawText("PRESS START", PRESS_START_COLUMN, PILE_PRESS_START_ROW);
        showNextFrame(stars);
    }
    while (isPressed(JOY_readJoypad(JOY_1), BUTTON_START)) showNextFrame(stars);
}

static void showProudPile(Stars* stars, const Pile* pile)
{
    openDepot(stars);
    setSparkle(0);
    rainParcels(stars, pile);
    waitForMusic(stars, nextMusicTime(THEME_FRAMES_PER_BAR));
    dimPile();
    stampDelivered(stars, pile->count > 0);
    probeJourneyCount++;
    waitForStart(stars);
}

// ---- The game ----

// The journey. The rules stay the same while the rocks get denser, customs comes along and the
// hatch of the last platform gets narrower.
#define GATES_MAX 2
typedef struct
{
    u8 orderCount;
    bool areRocksShifting;
    u8 rockGap, extraRocks;
    u8 gateCount;
    u16 gateSpeed;
    u8 dropOffCount;
    bool canSaveCargo;
    bool hasPowers;
    u8 hatchColumns;
} FlightPlan;

static const FlightPlan flightPlans[] = {
    { .orderCount = 0, .areRocksShifting = TRUE, .rockGap = 28, .extraRocks = 0, .gateCount = 0, .dropOffCount = DROP_OFFS_MAX, .canSaveCargo = TRUE, .hasPowers = TRUE, .hatchColumns = 8 },
    { .orderCount = 0, .areRocksShifting = TRUE, .rockGap = 26, .extraRocks = 0, .gateCount = 0, .dropOffCount = DROP_OFFS_MAX, .canSaveCargo = TRUE, .hasPowers = TRUE, .hatchColumns = 8 },
    { .orderCount = 0, .areRocksShifting = TRUE, .rockGap = 24, .extraRocks = 0, .gateCount = 1, .gateSpeed = SUBPIXELS / 2, .dropOffCount = DROP_OFFS_MAX, .canSaveCargo = TRUE, .hasPowers = TRUE, .hatchColumns = 8 },
    { .orderCount = 0, .areRocksShifting = TRUE, .rockGap = 22, .extraRocks = 0, .gateCount = 1, .gateSpeed = SUBPIXELS * 3 / 4, .dropOffCount = DROP_OFFS_MAX, .canSaveCargo = TRUE, .hasPowers = TRUE, .hatchColumns = 8 },
    { .orderCount = 0, .areRocksShifting = TRUE, .rockGap = 20, .extraRocks = 0, .gateCount = 1, .gateSpeed = SUBPIXELS * 3 / 4, .dropOffCount = DROP_OFFS_MAX, .canSaveCargo = TRUE, .hasPowers = TRUE, .hatchColumns = 6 },
    { .orderCount = 0, .areRocksShifting = TRUE, .rockGap = 18, .extraRocks = 0, .gateCount = 2, .gateSpeed = SUBPIXELS, .dropOffCount = DROP_OFFS_MAX, .canSaveCargo = TRUE, .hasPowers = TRUE, .hatchColumns = 6 },
    { .orderCount = 0, .areRocksShifting = TRUE, .rockGap = 16, .extraRocks = 0, .gateCount = 2, .gateSpeed = SUBPIXELS, .dropOffCount = DROP_OFFS_MAX, .canSaveCargo = TRUE, .hasPowers = TRUE, .hatchColumns = 6 }
};
_Static_assert(sizeof(flightPlans) / sizeof(flightPlans[0]) >= JOURNEY_FLIGHTS, "Every flight needs a plan");

typedef struct
{
    s16 shipX, shipY;
    Rope rope;
    LostCargo lost;
    Order order;
    u16 missingKind;
    u32 frame;
    u16 musicTime;
    Parcel falling[FALLING_COUNT];
    u16 strayFramesLeft;
    Tunnel tunnel;
    bool isTunnelShowing;
    Powers powers;
    bool hasCalledHatch;
    Rocks rocks;
    Gate gate;
    u16 gatesLeft;
    bool isHandover;
    u16 dropOffsReached, hatchesCalled;
    bool isDropOffShowing, isHatchNear;
    Handover handover;
    Delivery delivery;
    u16 score;
    u16 framesSinceDeparture;
    u16 parcelsHeard;
    u16 number;
    const FlightPlan* plan;
} Flight;

static void loadWhitePalette(void)
{
    u16 white[16];
    for (u16 i = 0; i < 16; i++) white[i] = RGB24_TO_VDPCOLOR(0xFFFFFF);
    PAL_setPalette(WHITE_PALETTE, white, DMA_QUEUE_COPY);
}

static void placeShip(const Flight* flight)
{
    bool isBraking = flight->isHandover && flight->framesSinceDeparture == 0;
    u16 shortest = isBraking ? SHORT_FLAMES : NORMAL_FLAMES;
    u16 flicker = flight->frame / 3 % 2;
    u16 length = flight->framesSinceDeparture > 0 ? LONG_FLAMES : shortest + flicker;
    u16 tile = TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, PLAYER_TILES + length * TILES_PER_SHIP);
    VDP_setSprite(PLAYER_SPRITE, flight->shipX - SHIP_MARGIN, flight->shipY - SHIP_MARGIN, SPRITE_SIZE(SHIP_COLUMNS, SHIP_ROWS / BLOCK_SIZE), tile);
}

static void placeShipAndCargo(const Flight* flight)
{
    placeShip(flight);
    for (u16 i = 0; i < FALLING_COUNT; i++)
    {
        const Parcel* parcel = &flight->falling[i];
        placeSprite(FALLING_SPRITES + i, parcel->x, parcel->y, PARCEL_TILES + parcel->kind);
        if (parcel->kind == flight->missingKind && isFlashFrame(flight->frame)) whitenSprites(FALLING_SPRITES + i, 1);
    }
    if (flight->isHandover || !hasOrder(&flight->order)) hideCorner();
    else placeCorner(flight->missingKind, flight->frame);
    placeRope(&flight->rope, flight->shipX, flight->shipY);
}

// How often something nobody ordered falls past. Without an order it's all there is, so then
// there's more of it.
#define STRAY_INTERVAL_FRAMES 150
#define SHORT_STRAY_INTERVAL_FRAMES 40

static void setUpFlight(Flight* flight, u16 number, u32 titleFrame)
{
    memset(flight, 0, sizeof(*flight));
    flight->number = number;
    flight->plan = &flightPlans[number];
    flight->gatesLeft = flight->plan->gateCount;
    flight->lost.canBeSaved = flight->plan->canSaveCargo;
    flight->shipX = PLAYER_START_X;
    flight->shipY = PLAYER_START_Y;
    flight->rope.shipX = FIX32(PLAYER_START_X);
    flight->rope.shipY = FIX32(PLAYER_START_Y);
    flight->order = makeOrder(flight->plan->orderCount);
    flight->missingKind = findMissing(&flight->order, &flight->rope);
    for (u16 i = 0; i < FALLING_COUNT; i++) flight->falling[i] = (Parcel) { .y = SCREEN_HEIGHT };
    if (hasOrder(&flight->order)) flight->falling[ORDERED_PARCEL] = (Parcel) { .x = 240, .y = JUST_ABOVE_SCREEN, .kind = flight->missingKind };
    flight->strayFramesLeft = STRAY_INTERVAL_FRAMES;
    flight->isTunnelShowing = TRUE;
    setUpTunnel(&flight->tunnel, titleFrame, number == 0, !hasOrder(&flight->order));
    hideSprites(MAGNET_WAVE_SPRITES, MAGNET_WAVES);
    hideSprites(SCORE_SPRITES, SCORE_DIGITS);

    placeShipAndCargo(flight);
    placeLostCargo(&flight->lost);
    setUpRocks(&flight->rocks, flight->plan->rockGap, flight->plan->extraRocks, flight->plan->areRocksShifting);
    linkSprites();
    openTunnel(&flight->tunnel);
    loadWhitePalette();
}

static void takeHit(Flight* flight, const Hit* hit)
{
    if (!hit->isHit) return;
    showHit(hit, &flight->rope);
    probeHitCount++;
    probeLostCount += countCargo(&flight->rope, hit->parcelsLeft);
    cutRope(&flight->rope, &flight->lost, hit);
    flight->missingKind = findMissing(&flight->order, &flight->rope);
}

static void leaveTunnel(Flight* flight)
{
    updateTunnel(&flight->tunnel, flight->shipX, flight->missingKind);
    catchParcels(&flight->tunnel, &flight->rope, &flight->lost, (Vect2D_s16) { flight->shipX, flight->shipY });
    flight->isTunnelShowing = !isShowOver(&flight->tunnel);
}

static bool hasLeftScreen(const Parcel* parcel)
{
    return parcel->y >= SCREEN_HEIGHT;
}

static void moveFallingParcels(Flight* flight)
{
    if (!flight->tunnel.isInSpace) return;
    for (u16 i = 0; i < FALLING_COUNT; i++)
    {
        Parcel* parcel = &flight->falling[i];
        if (hasLeftScreen(parcel)) continue;
        parcel->y += FALL_SPEED;
        if (hasPower(&flight->powers, MAGNET)) parcel->x += magnetPull(parcel->x, flight->shipX);
    }
}

static void catchFallingParcels(Flight* flight)
{
    for (u16 i = 0; i < FALLING_COUNT; i++)
    {
        Parcel* parcel = &flight->falling[i];
        if (hasLeftScreen(parcel)) continue;
        Catcher catcher = findCatcher(&flight->rope, (Vect2D_s16) { flight->shipX, flight->shipY }, parcel->x, parcel->y, 0);
        if (catcher == NOBODY) continue;
        collect(&flight->rope, &flight->lost, parcel->kind, catcher);
        if (catcher == ROPE_END) probeEndCatchCount++;
        parcel->x = randomBelow(RIGHTMOST_X);
        parcel->y = SCREEN_HEIGHT;
    }
}

// If you miss the ordered parcel, it falls again in the same place. If a rock or customs
// is there, it waits.
static void sendParcel(Flight* flight, u16 index, u16 kind)
{
    Parcel* parcel = &flight->falling[index];
    if (!isClearOfRocks(&flight->rocks, parcel->x + BLOCK_SIZE / 2, BLOCK_SIZE / 2)) return;
    if (flight->gate.isActive && flight->gate.y < 2 * GATE_HEIGHT) return;
    parcel->y = JUST_ABOVE_SCREEN;
    parcel->kind = kind;
}

// Three in a row are rare when the colours are random. So where they give a power, some of the
// parcels match the end of the rope.
#define STRAYS_PER_MATCH 3
static u16 chooseStray(const Flight* flight)
{
    const Rope* rope = &flight->rope;
    u16 kind = randomBelow(PARCEL_KIND_COUNT);
    if (!flight->plan->hasPowers || rope->count == 0 || randomBelow(STRAYS_PER_MATCH) > 0) return kind;
    u16 last = rope->parcels[rope->count - 1].kind;
    return last == NO_PARCEL ? kind : last;
}

static void sendParcels(Flight* flight)
{
    if (flight->musicTime >= LAST_ARRIVAL_TIME) return;
    if (hasLeftScreen(&flight->falling[ORDERED_PARCEL]) && flight->missingKind != NO_PARCEL) sendParcel(flight, ORDERED_PARCEL, flight->missingKind);

    bool areStraysMany = !hasOrder(&flight->order);
    u16 lastStray = areStraysMany ? FALLING_COUNT - 1 : STRAY_PARCEL;
    u16 stray = STRAY_PARCEL;
    while (stray < lastStray && !hasLeftScreen(&flight->falling[stray])) stray++;
    if (!flight->tunnel.isInSpace || !hasLeftScreen(&flight->falling[stray])) return;
    if (flight->strayFramesLeft > 0)
    {
        flight->strayFramesLeft--;
        return;
    }
    flight->falling[stray].x = randomBelow(RIGHTMOST_X);
    flight->strayFramesLeft = areStraysMany ? SHORT_STRAY_INTERVAL_FRAMES : STRAY_INTERVAL_FRAMES;
    sendParcel(flight, stray, chooseStray(flight));
}

// The launch tunnel falls apart in time with the drums, so nothing may stop the game there. Three
// alike that were caught in it give their power in space.
static void updatePowers(Flight* flight)
{
    if (!flight->plan->hasPowers || flight->isTunnelShowing) return;
    Vect2D_s16 ship = { flight->shipX, flight->shipY };
    Powers before = flight->powers;
    flight->powers = findPowers(&flight->rope);

    hideSprites(MAGNET_WAVE_SPRITES, MAGNET_WAVES);
    placeGleam(&flight->powers, flight->frame);
    placeFire(flight->powers.of[FIRE].end, flight->frame);
    if (hasPower(&flight->powers, SHIELD)) placeShield(ship);
    if (hasPower(&flight->powers, MAGNET)) placeMagnetWaves(ship, flight->frame);
    for (u16 kind = 0; kind < PARCEL_KIND_COUNT; kind++) if (isPowerNew(&flight->powers, &before, kind)) showNewPower(&flight->rope, &flight->powers.of[kind], kind);
}

static void updateProbes(const Flight* flight)
{
    const Rope* rope = &flight->rope;
    probePlayerX = flight->shipX;
    probePlayerY = flight->shipY;
    const Parcel* nextParcel = &flight->falling[hasLeftScreen(&flight->falling[ORDERED_PARCEL]) ? STRAY_PARCEL : ORDERED_PARCEL];
    probeParcelX = nextParcel->x;
    probeParcelY = nextParcel->y;
    probeOrderCount = flight->order.count;
    probeMissingKind = flight->missingKind;
    probeTowedCount = rope->count;
    probeRopeEndX = rope->count == 0 ? flight->shipX : F32_toRoundedInt(rope->parcels[rope->count - 1].x);
    probeMusicTime = flight->musicTime;
    probeFlightNumber = flight->number;
    probeIsHandover = flight->isHandover;
    probeIsDropOff = flight->isHatchNear;
    probeHatchX = hatchPlace(&flight->handover).x;
    probeHatchY = hatchPlace(&flight->handover).y;
    probeHatchWidth = flight->handover.platform.hatchColumns * BLOCK_SIZE;
    probeDeliveredCount = flight->handover.arrivedCount;
    probeTickedCount = flight->handover.tickedCount;
    probeOrder = &flight->order;
    probeRope = rope;
    probeRocks = &flight->rocks;
    probeLoose = &flight->lost;
    probeFalling = flight->falling;
    probeLooseCount = flight->lost.count;
    probeGate = &flight->gate;
    probePowers = &flight->powers;
    probeScore = flight->score;
    probeFrame++;
}

// The last gate always comes in the calm part, and the one before it in the second.
static const u16 gateTimes[GATES_MAX] = {
    THEME_PART_START(BREAKDOWN_PART) + THEME_FRAMES_PER_BAR,
    THEME_PART_START(HARMONY_PART) + 4 * THEME_FRAMES_PER_BAR
};

static bool isCustomsDue(const Flight* flight)
{
    return flight->gatesLeft > 0 && flight->musicTime >= gateTimes[flight->gatesLeft - 1];
}

// The rocks stop for a while before a gate and after it. A gate and a dock are drawn on the same
// background, which can only scroll one way at a time, so they have to take turns.
static void moveObstacles(Flight* flight)
{
    Rocks* rocks = &flight->rocks;
    bool isGateDue = isCustomsDue(flight) && !flight->isDropOffShowing;
    if (isGateDue && rocks->distanceToNext <= FALL_SPEED - GATE_CLEARANCE)
    {
        flight->gatesLeft--;
        probeGateCount++;
        sendGate(&flight->gate, flight->shipX, flight->plan->gateSpeed);
        rocks->laneX = SCREEN_WIDTH / 2;
        rocks->distanceToNext = GATE_HEIGHT + GATE_CLEARANCE;
    }
    RockGoals goals = {
        .ship = { flight->shipX, flight->shipY },
        .isHatchNear = flight->isHatchNear,
        .hatchX = hatchPlace(&flight->handover).x
    };
    moveRocks(rocks, flight->falling, isGateDue ? NO_MORE_ROCKS : flight->musicTime, &goals);
    moveGate(&flight->gate);
}

// About 20 seconds apart. The platform at the end comes as long after the last one.
static const u16 dropOffTimes[DROP_OFFS_MAX] = {
    THEME_PART_START(HARMONY_PART) + 2 * THEME_FRAMES_PER_BAR,
    THEME_PART_START(BREAKDOWN_PART)
};

static void finishDropOff(Flight* flight)
{
    addToDelivery(&flight->delivery, &flight->order, &flight->handover);
    flight->isHatchNear = FALSE;
}

// The dock was drawn in the last rows of the background. Clearing all of it takes so long that a
// frame is dropped.
static void removeDropOff(Flight* flight)
{
    const Platform* dock = &flight->handover.platform;
    flight->isDropOffShowing = FALSE;
    VDP_clearTileMapRect(BG_A, dock->firstColumn, BACKGROUND_ROWS - dock->rows, dock->columns, dock->rows);
    scrollFloor(0);
}

// Without an order, there's a score instead.
static void deliver(Flight* flight)
{
    Handover* handover = &flight->handover;
    u16 before = pointsFor(handover->droppedCount);
    dropParcels(handover, &flight->order, &flight->rope);
    if (hasOrder(&flight->order)) return;
    flight->score += pointsFor(handover->droppedCount) - before;
    placeScore(flight->score);
}

static void openDropOff(Flight* flight)
{
    flight->isDropOffShowing = TRUE;
    flight->isHatchNear = TRUE;
    setUpDropOff(&flight->handover, flight->shipX);
}

static bool isCustomsInTheWay(const Flight* flight)
{
    return flight->gate.isActive || isCustomsDue(flight);
}

static bool isDropOffDue(const Flight* flight)
{
    return !isCustomsInTheWay(flight) && flight->dropOffsReached < flight->plan->dropOffCount && flight->musicTime >= dropOffTimes[flight->dropOffsReached];
}

// Hatches never share the screen, and the last one has to be gone when the platform comes. The
// music doesn't wait for the short stops after hits and new powers, so there's room for some.
#define LAST_CALL_TIME (HANDOVER_TIME - 5 * THEME_FRAMES_PER_BAR)

// Three yellow ones only call once, however long you hold on to them.
static void callHatch(Flight* flight)
{
    if (!hasPower(&flight->powers, HATCH_CALL))
    {
        flight->hasCalledHatch = FALSE;
        return;
    }
    bool canCome = !flight->isTunnelShowing && !flight->isDropOffShowing && !isCustomsInTheWay(flight) && flight->hatchesCalled < CALLED_HATCHES_MAX && flight->musicTime < LAST_CALL_TIME;
    if (flight->hasCalledHatch || !canCome) return;
    flight->hasCalledHatch = TRUE;
    flight->hatchesCalled++;
    probeCalledHatchCount++;
    openDropOff(flight);
}

static void visitDropOff(Flight* flight)
{
    Handover* handover = &flight->handover;
    if (!flight->isHatchNear) closeOneGap(&flight->rope);
    if (!flight->isDropOffShowing)
    {
        if (!isDropOffDue(flight)) return;
        flight->dropOffsReached++;
        openDropOff(flight);
    }
    slidePlatform(handover);
    if (flight->isHatchNear)
    {
        deliver(flight);
        cutOffEmptyEnd(&flight->rope);
        if (hasHatchPassed(handover)) finishDropOff(flight);
    }
    placeDroppedParcels(handover, !hasOrder(&flight->order));
    if (isPlatformGone(handover) && !arePointsRising(handover)) removeDropOff(flight);
}

static void flyThroughRocks(Flight* flight)
{
    if (flight->musicTime >= HANDOVER_TIME)
    {
        flight->isHandover = TRUE;
        setUpHandover(&flight->handover, flight->plan->hatchColumns);
        return;
    }
    placeRocks(&flight->rocks);
    visitDropOff(flight);
    Hit hit = hitWithRocks(&flight->rocks, &flight->powers, &flight->rope, flight->shipX, flight->shipY);
    takeHit(flight, &hit);
    placeGate(&flight->gate);
    hit = hitWithGate(&flight->gate, &flight->rope, flight->shipX, flight->shipY);
    takeHit(flight, &hit);
}

static void handOver(Flight* flight)
{
    slidePlatform(&flight->handover);
    deliver(flight);
    placeDroppedParcels(&flight->handover, !hasOrder(&flight->order));
    placeList(&flight->handover, &flight->order);
}

// With the hatch behind it, the ship is off to the next job.
#define DEPARTURE_ACCELERATION_SHIFT 3
static void flyAway(Flight* flight)
{
    flight->framesSinceDeparture++;
    flight->shipY -= flight->framesSinceDeparture >> DEPARTURE_ACCELERATION_SHIFT;
}

static bool isFlightOver(const Flight* flight)
{
    return flight->shipY < -(TOWED_MAX + 1) * ROPE_LINK_LENGTH;
}

// Delivered parcels still count, and the rope keeps its length when they are gone.
static void playAlong(Flight* flight)
{
    if (flight->parcelsHeard == flight->rope.count) return;
    flight->parcelsHeard = flight->rope.count;
    setSparkle(flight->rope.count);
}

static void updateFlight(Flight* flight, Stars* stars)
{
    playAlong(flight);
    flight->musicTime = XGM2_getElapsed();
    flight->shipX = movePlayer(flight->shipX, JOY_readJoypad(JOY_1));
    if (flight->isHandover && hasHatchPassed(&flight->handover)) flyAway(flight);
    else flight->shipY = makeRoomForRope(flight->shipY, flight->rope.count);

    if (flight->isTunnelShowing) leaveTunnel(flight);
    else moveObstacles(flight);

    moveFallingParcels(flight);
    catchFallingParcels(flight);
    sendParcels(flight);
    swingRope(&flight->rope, flight->shipX, flight->shipY);
    bool isSlow = flight->isHandover && flight->framesSinceDeparture == 0;
    if (!isSlow || flight->frame % 2 == 0) moveStars(stars, flight->tunnel.starRush);
    flight->missingKind = findMissing(&flight->order, &flight->rope);
    flight->frame++;
    placeShipAndCargo(flight);
    updatePowers(flight);
    callHatch(flight);

    moveLostCargo(&flight->lost);
    if (hasPower(&flight->powers, MAGNET) && flight->rope.count < TOWED_MAX) attractLostCargo(&flight->lost, flight->shipX);
    if (!flight->isHandover) saveLostCargo(&flight->lost, &flight->rope, (Vect2D_s16) { flight->shipX, flight->shipY });
    placeLostCargo(&flight->lost);
    if (flight->isHandover) handOver(flight);
    else if (!flight->isTunnelShowing) flyThroughRocks(flight);
}

static void playFlight(Stars* stars, Pile* pile, u16 number, u32 titleFrame)
{
    // Too big for the stack, which is only 2.5 KB.
    static Flight flight;
    setUpFlight(&flight, number, titleFrame);
    setSparkle(0);
    startTheme();

    while (!isFlightOver(&flight))
    {
        updateFlight(&flight, stars);
        sendSprites();
        updateProbes(&flight);

        // Wait until the VDP has finished drawing the current picture. In the short
        // pause before the next one (the "vertical blank"), SGDK sends what we
        // queued and reads the controller. This wait is also what keeps the game at
        // a steady speed.
        SYS_doVBlankProcess();
    }
    addToDelivery(&flight.delivery, &flight.order, &flight.handover);
    showDeliveryNote(stars, &flight.delivery);
    addToPile(pile, &flight.delivery);
}

static void fadeToBlack(void)
{
    PAL_fadeOut(paletteColor(PAL0, 0), paletteColor(FLOOR_PALETTE, 15), FADE_FRAMES, FALSE);
}

static void clearForTitle(void)
{
    hideSprites(0, SPRITE_COUNT);
    sendSprites();
    VDP_clearTileMapRect(BG_A, 0, 0, SCREEN_COLUMNS, BACKGROUND_ROWS);
    scrollFloor(0);
    SYS_doVBlankProcess();
}

static void goOnJourney(Stars* stars)
{
    Pile pile = { .count = 0 };
    u32 titleFrame = showTitleScreen(stars);
    for (u16 number = 0; number < JOURNEY_FLIGHTS; number++)
    {
        playFlight(stars, &pile, number, titleFrame);
        fadeToBlack();
        titleFrame = TITLE_LANDED_FRAME;
    }
    showProudPile(stars, &pile);
    fadeToBlack();
}

// SGDK sets up the console and then calls main.
int main(bool justSwitchedOn)
{
    Stars stars = { .drift = { 0 }, .length = 1 };

    loadTiles();
    prepareWall();
    setUpStars();
    linkSprites();

    probeMagic = PROBE_SETUP_DONE;

    while (TRUE)
    {
        clearForTitle();
        PAL_setPalette(PAL0, gameColors, CPU);
        loadLetterColors();
        goOnJourney(&stars);
    }
}
