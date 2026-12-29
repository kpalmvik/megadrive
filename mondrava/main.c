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
enum { SHUTTLE = ROCK_KINDS, COURIER, TUG, CONTAINER, HEADLIGHTS, OBSTACLE_KINDS };
#define VEHICLE_KINDS (OBSTACLE_KINDS - ROCK_KINDS)
#define ROCK_COUNT 16
#define DROP_OFF_HATCH_COLUMNS 3
#define DROP_OFF_HATCH_ROWS 3

// Lost cargo is gone from the screen in a second, so only a few more than a full rope can
// be falling at once.
#define LOST_MAX (TOWED_MAX + 4)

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

#define BUBBLE_SIZE 24
#define BUBBLE_SIDE_TILES (BUBBLE_SIZE / BLOCK_SIZE)
#define TILES_PER_BUBBLE (BUBBLE_SIDE_TILES * BUBBLE_SIDE_TILES)
#define DOCK_SIGN_SIZE 24
#define DOCK_SIGN_SIDE_TILES (DOCK_SIGN_SIZE / BLOCK_SIZE)
#define TILES_PER_DOCK_SIGN (DOCK_SIGN_SIDE_TILES * DOCK_SIGN_SIDE_TILES)
#define FIRE_SIZE 16
#define FIRE_SIDE_TILES (FIRE_SIZE / BLOCK_SIZE)
#define TILES_PER_FIRE (FIRE_SIDE_TILES * FIRE_SIDE_TILES)
#define FIRE_PICTURES 3
#define MAGNET_WAVES 2
// Your score and the goal, such as 1200/2000. A sprite can be four tiles wide, so this takes three
// of them instead of one for each digit.
#define SCORE_LETTERS 12
#define LETTERS_PER_SPRITE 4
#define PAUSE_LETTERS 6
#define PAUSE_LETTER_TILES 2
#define PAUSE_LETTER_SIZE (PAUSE_LETTER_TILES * BLOCK_SIZE)
#define TILES_PER_PAUSE_LETTER (PAUSE_LETTER_TILES * PAUSE_LETTER_TILES)
#define SCORE_SPRITE_COUNT (SCORE_LETTERS / LETTERS_PER_SPRITE)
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
// The level and the goal, painted in letters of 2x2 tiles. The goal is above the title, because the
// floor slides down when the clamps open and that part stays in sight the longest.
#define PAINTED_LEVEL_ROW 14
#define PAINTED_GOAL_ROW 4
#define PAINTED_LETTERS_MAX 16
#define PAINTED_LETTER_TILES 2
#define TILES_PER_PAINTED_LETTER (PAINTED_LETTER_TILES * PAINTED_LETTER_TILES)
#define PLATE_TURNS 3
#define BAY_SETTLE_FRAMES 24

// How many of each can fly around in the launch tunnel at once.
#define FLYING_PLATES 10
#define TUNNEL_PARCELS 6

// The Z80 counts music frames, always 60 per second, so this is right on 50 Hz
// consoles too. It has to match the part before the loop in every song.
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
enum { LINE_BETWEEN_LANES, LINE_TO_ONCOMING, LANE_LINE_KINDS };

enum { SHORT_FLAMES, NORMAL_FLAMES, LONG_FLAMES, FLAME_LENGTH_COUNT };

enum { RED_PARCEL, BLUE_PARCEL, YELLOW_PARCEL, GREEN_PARCEL, PARCEL_KIND_COUNT };
#define NO_PARCEL PARCEL_KIND_COUNT

#define FALLING_COUNT 3

// What three in a row of each colour give the ship.
enum { FIRE = RED_PARCEL, SHIELD = BLUE_PARCEL, HATCH_CALL = YELLOW_PARCEL, MAGNET = GREEN_PARCEL };

// Everything delivered on the whole journey ends up in one pile.
#define JOURNEY_FLIGHTS 7
#define DROP_OFF_COUNT 2
#define CALLED_HATCHES_MAX 3
#define HANDOVERS_MAX (DROP_OFF_COUNT + CALLED_HATCHES_MAX + 1)
#define PILE_MAX (JOURNEY_FLIGHTS * HANDOVERS_MAX * TOWED_MAX)
#define RAIN_MAX 16

// The sound driver can mix three samples, one per channel, with the music. The
// drums use channel 1. A new sample cuts off the last one on the same channel.
#define CATCH_CHANNEL SOUND_PCM_CH2
#define CUT_CHANNEL SOUND_PCM_CH3
#define DELIVERY_CHANNEL SOUND_PCM_CH2
#define POWER_CHANNEL SOUND_PCM_CH2
#define BOUNCE_CHANNEL SOUND_PCM_CH3
#define DOORBELL_CHANNEL SOUND_PCM_CH3

// When two sprites overlap, the one with the lowest number is in front.
enum
{
    PAUSE_SPRITES,
    SCORE_SPRITES = PAUSE_SPRITES + PAUSE_LETTERS,
    BUBBLE_SPRITE = SCORE_SPRITES + SCORE_SPRITE_COUNT,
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
    SPRITE_COUNT = MAGNET_WAVE_SPRITES + MAGNET_WAVES,

    // The rocks come when the tunnel is gone, and the platform when the rocks are gone, so
    // they can use the same sprites. But parcels also drop into hatches among the rocks.
    ROCK_SPRITES = TUNNEL_PARCEL_SPRITES,
    DROPPED_SPRITES = ROCK_SPRITES + ROCK_COUNT,
    // The sign is gone when the dock comes, and nothing can drop before that.
    DOCK_SIGN_SPRITE = DROPPED_SPRITES,

    // The pile comes when the journey is over, so it can use any of them.
    RAIN_SPRITES = 0
};
_Static_assert(DROPPED_SPRITES + TOWED_MAX <= SPRITE_COUNT, "The handover must fit among the tunnel's sprites");
_Static_assert(SPRITE_COUNT <= SAT_MAX_SIZE, "The VDP only has room for 80 sprites");

enum { FLOOR_PLAIN, FLOOR_CORNER, FLOOR_TOP, FLOOR_LEFT, FLOOR_SCRATCH, FLOOR_RUST, FLOOR_STRIPES, FLOOR_HATCH, FLOOR_ARROW, FLOOR_TILE_COUNT };

// Tiles are numbered by their place in the VDP's memory. SGDK's own come first.
enum
{
    PLAYER_TILES = TILE_USER_INDEX,
    PARCEL_TILES = PLAYER_TILES + FLAME_LENGTH_COUNT * TILES_PER_SHIP,
    STAR_TILES = PARCEL_TILES + PARCEL_KIND_COUNT,
    LANE_LINE_TILES = STAR_TILES + STAR_DISTANCE_COUNT,
    ROPE_KNOT_TILE = LANE_LINE_TILES + LANE_LINE_KINDS,
    ROCK_TILES = ROPE_KNOT_TILE + 1,
    BIG_PARCEL_TILES = ROCK_TILES + OBSTACLE_KINDS * TILES_PER_ROCK,
    SMALL_PARCEL_TILES = BIG_PARCEL_TILES + PARCEL_KIND_COUNT * TILES_PER_BIG_PARCEL,
    BUBBLE_TILES = SMALL_PARCEL_TILES + PARCEL_KIND_COUNT * SMALL_PARCEL_SIZES,
    DOCK_SIGN_TILES = BUBBLE_TILES + TILES_PER_BUBBLE,
    FIRE_TILES = DOCK_SIGN_TILES + TILES_PER_DOCK_SIGN,
    MAGNET_WAVE_TILE = FIRE_TILES + FIRE_PICTURES * TILES_PER_FIRE,
    SPLINTER_TILE = MAGNET_WAVE_TILE + MAGNET_WAVE_TILES,
    POINTS_TILES = SPLINTER_TILE + 1,
    LETTER_TILES = POINTS_TILES + TOWED_MAX * TILES_PER_POINTS,
    FLOOR_TILES = LETTER_TILES + LETTER_COUNT * TILES_PER_LETTER,
    PLATE_TILES = FLOOR_TILES + FLOOR_TILE_COUNT,
    SCORE_TILES = PLATE_TILES + PLATE_TURNS * TILES_PER_PLATE,
    PAUSE_TILES = SCORE_TILES + SCORE_LETTERS,
    PAINTED_TILES = PAUSE_TILES + PAUSE_LETTERS * TILES_PER_PAUSE_LETTER,
    FIRST_FREE_TILE = PAINTED_TILES + PAINTED_LETTERS_MAX * TILES_PER_PAINTED_LETTER
};

// SGDK works out how much room there is when the game starts, so this number is measured.
#define ROOM_FOR_TILES 1425
_Static_assert(FIRST_FREE_TILE - TILE_USER_INDEX <= ROOM_FOR_TILES, "The VDP's memory is full");

// The VDP has four palettes. The game uses the first, and the title the others. When
// the title is over, the launch tunnel takes two of them and the last one turns white. The letters'
// palette goes to the traffic, and in the end to the pile.
#define STILL_LETTER_PALETTE PAL1
#define EVEN_LETTER_GLINT_PALETTE PAL2
#define ODD_LETTER_GLINT_PALETTE PAL3
#define PAINT_PALETTE STILL_LETTER_PALETTE
#define PILE_PALETTE STILL_LETTER_PALETTE
#define TRAFFIC_PALETTE STILL_LETTER_PALETTE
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
volatile u16 probeFlightNumber;
volatile u16 probeIsHandover;
volatile u16 probeIsDropOff;
volatile s16 probeHatchX;
volatile s16 probeHatchY;
volatile u16 probeHatchWidth;
volatile u16 probeDeliveredCount;
volatile u16 probeGoal;
volatile u16 probeResultCount;
volatile u16 probePileCount;
volatile u16 probeJourneyCount;
volatile u16 probeTowedCount;
volatile s16 probeRopeEndX;
volatile u16 probeHitCount;
volatile u16 probeLostCount;
volatile u16 probeEndCatchCount;
volatile u16 probeSavedCount;
volatile u16 probeLooseCount;
volatile u16 probeMusicTime;
volatile u16 probeSong;
volatile u16 probeSongVersion;
volatile u16 probeBounceCount;
volatile u16 probeSplitCount;
volatile u16 probeCalledHatchCount;
volatile u16 probeNewPowerCount;
volatile u16 probeScore;
volatile u32 probeFrame;
// Where the rope, the rocks and everything else are, for a simulated pilot.
const void* volatile probeRope;
const void* volatile probeRocks;
const void* volatile probeLoose;
const void* volatile probeFalling;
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

// Blinks where a dock is about to come.
static const u32 dockSignPicture[DOCK_SIGN_SIZE][DOCK_SIGN_SIDE_TILES] = {
    { 0x80000000, 0x00000000, 0x00000008 },
    { 0x88000000, 0x00000000, 0x00000088 },
    { 0x83800000, 0x00000000, 0x00000838 },
    { 0x83388000, 0x00000000, 0x00088338 },
    { 0x83333800, 0x00000000, 0x00833338 },
    { 0x83333380, 0x00000000, 0x08333338 },
    { 0x88333338, 0x80000008, 0x83333388 },
    { 0x00833333, 0x38000083, 0x33333800 },
    { 0x00083333, 0x33800833, 0x33338000 },
    { 0x00008833, 0x33388333, 0x33880000 },
    { 0x80000083, 0x33333333, 0x38000008 },
    { 0x88000008, 0x33333333, 0x80000088 },
    { 0x83800000, 0x88333388, 0x00000838 },
    { 0x83388000, 0x00833800, 0x00088338 },
    { 0x83333800, 0x00088000, 0x00833338 },
    { 0x83333380, 0x00000000, 0x08333338 },
    { 0x88333338, 0x80000008, 0x83333388 },
    { 0x00833333, 0x38000083, 0x33333800 },
    { 0x00083333, 0x33800833, 0x33338000 },
    { 0x00008833, 0x33388333, 0x33880000 },
    { 0x00000083, 0x33333333, 0x38000000 },
    { 0x00000008, 0x33333333, 0x80000000 },
    { 0x00000000, 0x88333388, 0x00000000 },
    { 0x00000000, 0x00833800, 0x00000000 }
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

// Traffic has a palette of its own. The pictures are the same on both sides, so only the left half
// of each row is written down.
static const u32 vehiclePictures[VEHICLE_KINDS][ROCK_SIZE] = {
    [SHUTTLE - ROCK_KINDS] = {
        0x00000011,
        0x000001FF,
        0x00001777,
        0x00017788,
        0x10017888,
        0x71017888,
        0x87117888,
        0x88718889,
        0x88718899,
        0x18717444,
        0x01117499,
        0x00017499,
        0x00017889,
        0x00001788,
        0x00001448,
        0x00000110
    },
    [COURIER - ROCK_KINDS] = {
        0x00000000,
        0x00000000,
        0x00000111,
        0x00011CCC,
        0x001CCCCB,
        0x001CCBBB,
        0x011CBB44,
        0x1F1CB499,
        0x1F1CB499,
        0x011CBB44,
        0x001CBBBB,
        0x0011BBBB,
        0x00011BBB,
        0x00000111,
        0x00000000,
        0x00000000
    },
    [TUG - ROCK_KINDS] = {
        0x00000111,
        0x00001666,
        0x00016655,
        0x00016999,
        0x00015999,
        0x00115555,
        0x01515555,
        0x15515665,
        0x15515665,
        0x15515555,
        0x01115555,
        0x0001AAAA,
        0x0001ABBA,
        0x00001FF1,
        0x0000000B,
        0x0000000B
    },
    [CONTAINER - ROCK_KINDS] = {
        0x11111111,
        0x13333333,
        0x13222222,
        0x13212121,
        0x13212121,
        0x13212121,
        0x13212121,
        0x13212121,
        0x13212121,
        0x13212121,
        0x13212121,
        0x13212121,
        0x13222222,
        0x12222222,
        0x11111111,
        0x0000000B
    },
    [HEADLIGHTS - ROCK_KINDS] = {
        0x60606060,
        0x06060600,
        0x60606060,
        0x06060600,
        0x00606060,
        0x06060600,
        0x00606000,
        0x06060600,
        0x00666000,
        0x00606000,
        0x00666000,
        0x00646000,
        0x00444000,
        0x00444000,
        0x01444100,
        0x01444100
    }
};

static const u32 laneLineTiles[LANE_LINE_KINDS][8] = {
    [LINE_BETWEEN_LANES] = { [0 ... 7] = 0x11000000 },
    [LINE_TO_ONCOMING] = { [0 ... 7] = 0x88000000 }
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
    }
};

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

static const u16 trafficColors[16] = {
    [0x1] = RGB24_TO_VDPCOLOR(0x242449),
    [0x2] = RGB24_TO_VDPCOLOR(0x6D49B6),
    [0x3] = RGB24_TO_VDPCOLOR(0xB692FF),
    [0x4] = RGB24_TO_VDPCOLOR(0xFFFFFF),
    [0x5] = RGB24_TO_VDPCOLOR(0xFF6D00),
    [0x6] = RGB24_TO_VDPCOLOR(0xFFB649),
    [0x7] = RGB24_TO_VDPCOLOR(0x006D6D),
    [0x8] = RGB24_TO_VDPCOLOR(0x00B6B6),
    [0x9] = RGB24_TO_VDPCOLOR(0x92FFFF),
    [0xA] = RGB24_TO_VDPCOLOR(0x494949),
    [0xB] = RGB24_TO_VDPCOLOR(0x929292),
    [0xC] = RGB24_TO_VDPCOLOR(0xDBDBDB),
    [0xF] = RGB24_TO_VDPCOLOR(0xFF0049)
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
    [16 + 7] = RGB24_TO_VDPCOLOR(0xFFFFFF),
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

static u32 mirrorPixels(u32 row)
{
    u32 mirrored = 0;
    for (u16 i = 0; i < 8; i++, row >>= 4) mirrored = mirrored << 4 | (row & 0xF);
    return mirrored;
}

static void loadVehicleTiles(void)
{
    for (u16 vehicle = 0; vehicle < VEHICLE_KINDS; vehicle++)
    {
        u32 tiles[ROCK_SIDE_TILES][ROCK_SIZE];
        for (u16 y = 0; y < ROCK_SIZE; y++)
        {
            tiles[0][y] = vehiclePictures[vehicle][y];
            tiles[1][y] = mirrorPixels(vehiclePictures[vehicle][y]);
        }
        VDP_loadTileData(tiles[0], ROCK_TILES + (ROCK_KINDS + vehicle) * TILES_PER_ROCK, TILES_PER_ROCK, DMA);
    }
}

static u32 doublePixels(u16 row)
{
    u32 wide = 0;
    for (s16 shift = 12; shift >= 0; shift -= 4) wide = wide << 8 | ((row >> shift) & 0xF) * 0x11;
    return wide;
}

// The parcels again, twice as big, for when they give a new power.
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

// The points fly past stripes, floor and stars, so they have a shadow: the same digit again, one
// pixel to the right and one down.
static void shadeLetter(const TileSet* font, char letter, u16 color, u32* tile)
{
    const u32* original = letterPicture(font, letter);
    for (u16 y = 0; y < 8; y++)
    {
        u32 shadow = (original[y] >> 4) | (y == 0 ? 0 : original[y - 1] >> 4);
        tile[y] = fillWith(original[y], color) | fillWith(shadow & ~original[y], COLOR_DARK_BLUE);
    }
}

static void loadShadedDigit(const TileSet* font, char digit, u16 tile)
{
    u32 shaded[8];
    shadeLetter(font, digit, COLOR_WHITE, shaded);
    VDP_loadTileData(shaded, tile, 1, DMA);
}

// The score is written while you fly, so its letters wait in the 68000's own memory. ASCII has the
// slash just before the digits.
#define FIRST_SCORE_LETTER '/'
#define SCORE_ALPHABET_LENGTH ('9' - FIRST_SCORE_LETTER + 1)
enum { BELOW_GOAL, GOAL_REACHED, SCORE_COLORS };
static u32 scoreAlphabet[SCORE_COLORS][SCORE_ALPHABET_LENGTH][8];
static void prepareScoreAlphabet(const TileSet* font)
{
    for (u16 i = 0; i < SCORE_ALPHABET_LENGTH; i++)
    {
        shadeLetter(font, FIRST_SCORE_LETTER + i, COLOR_WHITE, scoreAlphabet[BELOW_GOAL][i]);
        shadeLetter(font, FIRST_SCORE_LETTER + i, COLOR_YELLOW, scoreAlphabet[GOAL_REACHED][i]);
    }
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

// Stays unpacked, because the hangar floor needs it before every launch.
static const TileSet* font;

static void loadTextTiles(void)
{
    font = unpackTileSet(&font_default, NULL);
    loadPointsTiles(font);
    prepareScoreAlphabet(font);
}

// The VDP can only show tiles that are in its own memory. DMA is a fast hardware
// copy that puts them there.
static void loadTiles(void)
{
    loadShipTiles();
    VDP_loadTileData(parcelTiles[0], PARCEL_TILES, PARCEL_KIND_COUNT, DMA);
    VDP_loadTileData(starTiles[0], STAR_TILES, STAR_DISTANCE_COUNT, DMA);
    VDP_loadTileData(laneLineTiles[0], LANE_LINE_TILES, LANE_LINE_KINDS, DMA);
    VDP_loadTileData(ropeKnotTile, ROPE_KNOT_TILE, 1, DMA);
    loadRockTiles();
    loadVehicleTiles();
    loadBigParcelTiles();
    loadSmallParcelTiles();
    loadPowerTiles();
    loadSpritePicture(dockSignPicture[0], DOCK_SIGN_SIDE_TILES, DOCK_SIGN_TILES);
    loadLetterTiles();
    VDP_loadTileData(floorTiles[0], FLOOR_TILES, FLOOR_TILE_COUNT, DMA);
    loadPlateTiles();
    loadTextTiles();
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

// Every song has the theme's length, so a flight works the same with any of them. The tempo is
// free: the bars in night.mml are longer, and there are fewer of them. The versions take turns, so
// that no flight sounds quite like the one before it, even when you try the same level again.
#define SONG_VERSIONS 2
typedef struct
{
    const u8* versions[SONG_VERSIONS];
    const u16* drumHits;
    u16 drumHitCount;
} Song;

// When the drums hit during the intro, in music frames, because that's when the launch tunnel
// breaks. music.test.ts checks them against the songs.
static const u16 themeDrumHits[] = {
    0, 36, 48, 72, 84,
    96, 132, 144, 168, 180,
    192, 216, 228, 240, 264, 276,
    288, 300, 306, 312, 318, 324, 330, 336, 342, 348, 354, 360, 372
};
static const u16 nightDrumHits[] = {
    0, 24, 48, 56, 80,
    128, 152, 176, 184, 192, 208, 224, 232, 240,
    256, 264, 272, 280, 288, 296, 304, 312, 320, 328, 336, 344, 352, 360, 368, 376
};
static const u16 lateDrumHits[] = {
    0, 36, 72,
    96, 132, 168, 174, 180, 186,
    192, 204, 216, 228, 240, 252, 264, 276,
    288, 294, 300, 306, 312, 318, 324, 330, 336, 342, 348, 354, 360, 366, 372, 378
};

#define SONG(name) { { music_##name, music_##name##_2 }, name##DrumHits, sizeof(name##DrumHits) / sizeof(name##DrumHits[0]) }
enum { THEME, NIGHT, LATE };
static const Song songs[] = {
    [THEME] = SONG(theme),
    [NIGHT] = SONG(night),
    [LATE] = SONG(late)
};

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
static void playDeliverySound(void)
{
    XGM2_playPCM((const u8*) sfx_deliver, sizeof(sfx_deliver), DELIVERY_CHANNEL);
}

static void playPowerSound(void)
{
    XGM2_playPCM((const u8*) sfx_power, sizeof(sfx_power), POWER_CHANNEL);
}

static void playDoorbell(void)
{
    XGM2_playPCM((const u8*) sfx_doorbell, sizeof(sfx_doorbell), DOORBELL_CHANNEL);
}

static void playBounceSound(void)
{
    XGM2_playPCM((const u8*) sfx_bounce, sizeof(sfx_bounce), BOUNCE_CHANNEL);
}

static void playCrackSound(void)
{
    XGM2_playPCM((const u8*) sfx_crack, sizeof(sfx_crack), BOUNCE_CHANNEL);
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
static u16 nextSongVersion;
static void startSong(u16 song)
{
    u32 titleTime = XGM2_getElapsed();
    XGM2_play(songs[song].versions[nextSongVersion]);
    probeSong = song;
    probeSongVersion = nextSongVersion;
    nextSongVersion = (nextSongVersion + 1) % SONG_VERSIONS;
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

enum { ASTEROIDS, TRADE_ROUTE };

// Shown wherever nothing is drawn.
static const u16 backdrops[] = {
    [ASTEROIDS] = RGB24_TO_VDPCOLOR(0x000000),
    [TRADE_ROUTE] = RGB24_TO_VDPCOLOR(0x240049)
};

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
    s16 distanceToNext;
    u16 extraGap;
    u16 place;
} Rocks;

// The rocks thin out when the music calms down and close in when it rises. The gaps are in pixels.
static const u8 gapsBetweenRocks[THEME_PART_COUNT] = {
    [TUNE_PART] = 24,
    [HARMONY_PART] = 16,
    [BRIDGE_PART] = 12,
    [BREAKDOWN_PART] = 60,
    [RETURN_PART] = 4,
    [CLIMAX_PART] = 0
};

// The last rocks and parcels must have left the screen when the platform comes. The slowest rock
// takes 160 frames, and the rest is for the short stops after hits, when only the music goes on.
#define HANDOVER_TIME THEME_PART_START(CLIMAX_PART)
#define FRAMES_TO_EMPTY_THE_FIELD 240
#define NO_MORE_ROCKS LAST_ARRIVAL_TIME
#define LAST_ARRIVAL_TIME (HANDOVER_TIME - FRAMES_TO_EMPTY_THE_FIELD)

static bool comesFromBehind(const Rock* rock)
{
    return rock->speedY < 0;
}

// One that comes from behind waits below the screen before it can be seen.
static bool isOnItsWay(const Rock* rock)
{
    return rock->y < SCREEN_HEIGHT || comesFromBehind(rock);
}

static void removeRock(Rock* rock)
{
    rock->y = SCREEN_HEIGHT;
    rock->speedY = 0;
}

static void setUpRocks(Rocks* rocks, u16 place, u16 extraGap)
{
    memset(rocks, 0, sizeof(*rocks));
    rocks->place = place;
    rocks->extraGap = extraGap;
    for (u16 i = 0; i < ROCK_COUNT; i++) removeRock(&rocks->rocks[i]);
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

static Rock newRock(u16 kind, s16 middleX, s16 y, fix16 speedX, fix16 speedY)
{
    s16 x = middleX - ROCK_SIZE / 2;
    return (Rock) { .x = x, .y = y, .kind = kind, .exactX = FIX16(x), .exactY = FIX16(y), .speedX = speedX, .speedY = speedY };
}

// Rocks that don't fit are left out: beside the screen, in the way of a parcel or when all
// of them are in use.
static void addRock(Rocks* rocks, const Parcel* falling, Rock new)
{
    if (new.x <= -ROCK_SIZE || new.x >= SCREEN_WIDTH || !isClearOfParcels(&new, falling)) return;
    for (u16 i = 0; i < ROCK_COUNT; i++)
    {
        if (isOnItsWay(&rocks->rocks[i])) continue;
        rocks->rocks[i] = new;
        return;
    }
}

// The rocks have different speeds, so gaps open and close on the way down. Each one is sent
// towards a place level with the ship: about one in three towards where the ship is now, so that
// you can't stay there, and the others towards anywhere. A rock never turns, so moving out of its
// way is always enough.
#define SLOWEST_ROCK FIX16(1.5)
#define FASTEST_ROCK FIX16(2.5)
#define FASTEST_DRIFT FIX16(0.75)
#define ROCKS_PER_AIMED_ROCK 3
_Static_assert((SCREEN_HEIGHT + ROCK_SIZE) * FIX16(1) / SLOWEST_ROCK <= FRAMES_TO_EMPTY_THE_FIELD, "The slowest rock must be gone when the platform comes");

// When a hatch is near, some of the rocks are on their way to it too. That's what makes it a
// risk to go there. With half of them, flying straight to it failed almost every time.
#define ROCKS_PER_ROCK_TO_HATCH 4
typedef struct
{
    Vect2D_s16 ship;
    bool isHatchNear;
    s16 hatchX;
} RockGoals;

static s16 chooseGoal(const RockGoals* goals, u16 rocksPerAimedRock)
{
    if (randomBelow(rocksPerAimedRock) == 0) return goals->ship.x;
    if (goals->isHatchNear && randomBelow(ROCKS_PER_ROCK_TO_HATCH) == 0) return goals->hatchX + randomBelow(DROP_OFF_HATCH_COLUMNS * BLOCK_SIZE);
    return randomBelow(RIGHTMOST_X);
}

// On the trade route these are couriers. Half of them are aimed, since the rest of the traffic
// never is.
#define COURIERS_PER_AIMED_COURIER 2
static void sendRock(Rocks* rocks, const Parcel* falling, const RockGoals* goals)
{
    bool isCourier = rocks->place == TRADE_ROUTE;
    fix16 speedY = SLOWEST_ROCK + randomBelow(FASTEST_ROCK - SLOWEST_ROCK + 1);
    fix16 speedX = (s16) randomBelow(2 * FASTEST_DRIFT + 1) - FASTEST_DRIFT;
    s16 goalX = chooseGoal(goals, isCourier ? COURIERS_PER_AIMED_COURIER : ROCKS_PER_AIMED_ROCK) + BLOCK_SIZE / 2;
    u16 framesToShip = divu(FIX16(goals->ship.y + ROCK_SIZE), speedY);
    s16 driftOnTheWay = speedX * (s16) framesToShip >> FIX16_FRAC_BITS;
    s16 startX = goalX - driftOnTheWay;
    if (startX < 0 || startX > SCREEN_WIDTH)
    {
        speedX = -speedX;
        startX = goalX + driftOnTheWay;
    }
    u16 kind = isCourier ? COURIER : randomBelow(ROCK_KINDS);
    addRock(rocks, falling, newRock(kind, startX, -ROCK_SIZE, speedX, speedY));
}

// To the game, a vehicle is a rock with another picture that keeps to its lane. We fly on the right,
// so the traffic to the left is oncoming and fast. The freight to the right goes the same way as we
// do, but slower. The lane in the middle is for those who are in a hurry, and they come from behind.
#define LANE_WIDTH 64
#define LANE_COUNT (SCREEN_WIDTH / LANE_WIDTH)
#define OVERTAKING_LANE 2
#define ONCOMING_SPEED FIX16(3)
#define OVERTAKING_SPEED FIX16(2.5)
#define FREIGHT_SPEED FIX16(1.5)
#define CONTAINERS_MAX 3
_Static_assert((SCREEN_HEIGHT + (CONTAINERS_MAX + 1) * ROCK_SIZE) * FIX16(1) / FREIGHT_SPEED <= FRAMES_TO_EMPTY_THE_FIELD, "The longest convoy must be gone when the platform comes");

// Vehicles in the same lane are equally fast, so they never run into each other.
static bool isLaneFree(const Rocks* rocks, u16 lane)
{
    for (u16 i = 0; i < ROCK_COUNT; i++)
    {
        const Rock* vehicle = &rocks->rocks[i];
        bool hasJustCome = comesFromBehind(vehicle) ? vehicle->y > SCREEN_HEIGHT - ROCK_SIZE : vehicle->y < ROCK_SIZE;
        if (hasJustCome && vehicle->x / LANE_WIDTH == lane) return FALSE;
    }
    return TRUE;
}

// A convoy is a tug and its containers, each of them a rock of its own. That's why the shield can
// crack one container while the others go on.
static void sendConvoy(Rocks* rocks, const Parcel* falling, s16 middleX)
{
    u16 containers = 1 + randomBelow(CONTAINERS_MAX);
    for (u16 i = 0; i <= containers; i++)
        addRock(rocks, falling, newRock(i == containers ? TUG : CONTAINER, middleX, -(i + 1) * ROCK_SIZE, 0, FREIGHT_SPEED));
}

// Overtakers reach the end of the rope before the ship. Rocks never do that, so their headlights
// show at the bottom edge for a second first.
#define HEADLIGHT_FRAMES 60
#define OVERTAKER_START_Y (SCREEN_HEIGHT + OVERTAKING_SPEED * HEADLIGHT_FRAMES / FIX16(1))
_Static_assert(HEADLIGHT_FRAMES + (SCREEN_HEIGHT + ROCK_SIZE) * FIX16(1) / OVERTAKING_SPEED <= FRAMES_TO_EMPTY_THE_FIELD, "The last overtaker must be gone when the platform comes");

static void sendOvertaker(Rocks* rocks, const Parcel* falling, s16 middleX)
{
    addRock(rocks, falling, newRock(SHUTTLE, middleX, OVERTAKER_START_Y, 0, -OVERTAKING_SPEED));
}

#define LANE_MARGIN 4
static void sendIntoLane(Rocks* rocks, const Parcel* falling, const RockGoals* goals)
{
    u16 lane = randomBelow(LANE_COUNT);
    bool isClosedByDock = goals->isHatchNear && goals->hatchX / LANE_WIDTH == lane;
    if (isClosedByDock || !isLaneFree(rocks, lane)) return;
    s16 middleX = lane * LANE_WIDTH + LANE_MARGIN + ROCK_SIZE / 2 + randomBelow(LANE_WIDTH - ROCK_SIZE - 2 * LANE_MARGIN + 1);
    if (lane == OVERTAKING_LANE) sendOvertaker(rocks, falling, middleX);
    else if (lane < OVERTAKING_LANE) addRock(rocks, falling, newRock(SHUTTLE, middleX, -ROCK_SIZE, 0, ONCOMING_SPEED));
    else sendConvoy(rocks, falling, middleX);
}

// Couriers don't care about lanes, so there is no safe place between two of them.
#define VEHICLES_PER_COURIER 3
static void sendObstacle(Rocks* rocks, const Parcel* falling, u16 part, const RockGoals* goals)
{
    if (rocks->place == TRADE_ROUTE && randomBelow(VEHICLES_PER_COURIER) > 0) sendIntoLane(rocks, falling, goals);
    else sendRock(rocks, falling, goals);
    rocks->distanceToNext = gapsBetweenRocks[part] + rocks->extraGap;
}

// A sprite at x = -128 has position 0 to the VDP, which then hides other sprites on the same
// lines. Rocks are taken away as soon as they are out of sight, long before that.
static bool isOutOfSight(const Rock* rock)
{
    return rock->x <= -ROCK_SIZE || rock->x >= SCREEN_WIDTH || (comesFromBehind(rock) && rock->y <= -ROCK_SIZE);
}

static void moveRock(Rock* rock)
{
    rock->exactX += rock->speedX;
    rock->exactY += rock->speedY;
    rock->x = rock->exactX >> FIX16_FRAC_BITS;
    rock->y = rock->exactY >> FIX16_FRAC_BITS;
    if (isOutOfSight(rock)) removeRock(rock);
}

static void moveRocks(Rocks* rocks, const Parcel* falling, u16 musicTime, const RockGoals* goals)
{
    for (u16 i = 0; i < ROCK_COUNT; i++) if (isOnItsWay(&rocks->rocks[i])) moveRock(&rocks->rocks[i]);
    rocks->distanceToNext -= FALL_SPEED;
    if (rocks->distanceToNext > 0 || musicTime >= LAST_ARRIVAL_TIME) return;
    sendObstacle(rocks, falling, themePart(musicTime), goals);
}

static void placeObstacle(u16 sprite, s16 x, s16 y, u16 kind, bool isUpsideDown)
{
    u16 palette = kind < ROCK_KINDS ? PAL0 : TRAFFIC_PALETTE;
    u16 tile = ROCK_TILES + kind * TILES_PER_ROCK;
    VDP_setSprite(sprite, x, y, SPRITE_SIZE(ROCK_SIDE_TILES, ROCK_SIDE_TILES), TILE_ATTR_FULL(palette, TRUE, isUpsideDown, FALSE, tile));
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
        bool isWaitingBelow = comesFromBehind(rock) && rock->y >= SCREEN_HEIGHT;
        if (isWaitingBelow) placeObstacle(ROCK_SPRITES + i, rock->x, SCREEN_HEIGHT - ROCK_SIZE, HEADLIGHTS, FALSE);
        else placeObstacle(ROCK_SPRITES + i, rock->x, rock->y, rock->kind, comesFromBehind(rock));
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
        if (isOnItsWay(&rocks->rocks[i])) continue;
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

// ---- The floor ----

static void scrollFloor(s16 pixelsDown)
{
    s16 scroll[SCROLL_COLUMNS];
    for (u16 column = 0; column < SCROLL_COLUMNS; column++) scroll[column] = -pixelsDown;
    VDP_setVerticalScrollTile(BG_A, 0, scroll, SCROLL_COLUMNS, DMA_QUEUE_COPY);
}

// ---- Lost cargo ----

// Everything below a cut tumbles away, still tied together. It's the same rope, but with
// nothing holding the first parcel.
typedef struct
{
    TowedParcel parcels[LOST_MAX];
    bool isTiedToPrevious[LOST_MAX];
    u16 count;
    u16 framesUntilCatch;
} LostCargo;

// Lost cargo is out of sight after about a second. The wait shows that something was lost before
// you can have it back, and then there's just time to catch one or two, if you're quick.
#define DRIFT_PUSH FIX32(0.03)
#define FRAMES_BEFORE_SAVING 30
#define FRAMES_BETWEEN_SAVES 4
#define EXTRA_REACH_WHEN_SAVING 4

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

// The knock goes to whatever was hit. All that came loose is also shoved aside as a whole.
// Otherwise the ship sinks right into it, and half of it comes back by itself.
#define KNOCK_SPEED FIX32(2.5)
#define SHOVE_SPEED FIX32(1.5)

static void loseParcel(LostCargo* lost, const TowedParcel* parcel, bool isTiedToPrevious, fix32 knockSpeed)
{
    if (lost->count == LOST_MAX) removeLost(lost, 0);
    TowedParcel* loose = &lost->parcels[lost->count];
    *loose = *parcel;
    loose->slideFramesLeft = 0;
    loose->speedX += knockSpeed > 0 ? SHOVE_SPEED : -SHOVE_SPEED;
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
        glide(parcel, DRIFT_PUSH);
        if (lost->isTiedToPrevious[i]) pullTight(above, above->x, above->y, parcel);
        bounceOffSides(parcel);
        if (parcel->y < FIX32(SCREEN_HEIGHT)) isAnyVisible = TRUE;
    }
    if (!isAnyVisible) lost->count = 0;
}

// Only when there's room for it.
static void attractLostCargo(LostCargo* lost, s16 shipX)
{
    for (u16 i = 0; i < lost->count; i++) lost->parcels[i].x += FIX32(magnetPull(nearestPixel(&lost->parcels[i]).x, shipX));
}

// A full rope can't take anything back, or it would knock off one parcel after another.
static void saveLostCargo(LostCargo* lost, Rope* rope, Vect2D_s16 ship)
{
    if (lost->count == 0) return;
    if (lost->framesUntilCatch > 0)
    {
        lost->framesUntilCatch--;
        return;
    }
    if (rope->count == TOWED_MAX) return;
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
    bool hasLanes;
    u16 laneScroll;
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
static void drawStars(u16 column)
{
    for (u16 i = 0; i < STARS_PER_COLUMN; i++) drawStar(column);
}

static void setUpStars(void)
{
    VDP_setScrollingMode(HSCROLL_PLANE, VSCROLL_COLUMN);
    for (u16 column = 0; column < SCROLL_COLUMNS; column++) drawStars(column);
}

// On the trade route, the columns where one lane ends and the next begins show a dashed line
// instead of stars. The line to the oncoming traffic is yellow.
#define SCROLL_COLUMNS_PER_LANE (LANE_WIDTH / (SCROLL_COLUMN_TILES * BLOCK_SIZE))
#define ROWS_PER_LANE_LINE 4
static void drawLaneLine(u16 scrollColumn)
{
    u16 lane = scrollColumn / SCROLL_COLUMNS_PER_LANE;
    u16 tile = LANE_LINE_TILES + (lane == OVERTAKING_LANE ? LINE_TO_ONCOMING : LINE_BETWEEN_LANES);
    for (u16 row = 0; row < BACKGROUND_ROWS; row += ROWS_PER_LANE_LINE) VDP_setTileMapXY(BG_B, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, tile), scrollColumn * SCROLL_COLUMN_TILES, row);
}

static bool isBetweenLanes(u16 scrollColumn)
{
    return scrollColumn > 0 && scrollColumn % SCROLL_COLUMNS_PER_LANE == 0;
}

// This takes several frames, so it's done while the screen is black.
static void drawPlace(Stars* stars, u16 place)
{
    bool hasLanes = place == TRADE_ROUTE;
    if (stars->hasLanes == hasLanes) return;
    stars->hasLanes = hasLanes;
    for (u16 column = 0; column < SCROLL_COLUMNS; column++)
    {
        if (!isBetweenLanes(column)) continue;
        VDP_clearTileMapRect(BG_B, column * SCROLL_COLUMN_TILES, 0, SCROLL_COLUMN_TILES, BACKGROUND_ROWS);
        if (hasLanes) drawLaneLine(column);
        else drawStars(column);
    }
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

    // The lines roll by as fast as docks and parcels. In the launch they are faster still, but if
    // they moved by more than half the distance between two, they would seem to go backwards.
    stars->laneScroll += min(FALL_SPEED * (1 + rush), ROWS_PER_LANE_LINE * BLOCK_SIZE / 2 - 2);
    if (stars->hasLanes)
        for (u16 column = SCROLL_COLUMNS_PER_LANE; column < SCROLL_COLUMNS; column += SCROLL_COLUMNS_PER_LANE) scroll[column] = -stars->laneScroll;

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

// For the first half of the intro, clamps hold the ship. The floor jolts and breaks, but the level
// and the goal are whole for long enough to be read.
#define CLAMPS_OPEN (THEME_INTRO_FRAMES / 2)
#define FIRST_ROW_BELOW_PAINT (PAINTED_LEVEL_ROW / FLOOR_PLATE_TILES + 1)
// A background is 256 pixels high and repeats, so the floor can pass by for ever. Like
// the stars, it moves in 1/256 pixels, and nothing jumps when the 16-bit number
// overflows. A hole stays where it is on the background and comes back every lap.
#define ENGINE_KICK (3 * SUBPIXELS)
#define ENGINE_KICK_FADE_SHIFT 3
#define TUNNEL_ACCELERATION 16
#define STAR_RUSH_AFTER_LAUNCH 24

#define PARCEL_SPREAD 72
#define PARCEL_AIM_SPEED (2 * FLYING_UNITS)
#define PARCELS_START 60
// A rope that is full before the flight has begun leaves nothing to look forward to.
#define TUNNEL_PARCEL_INTERVAL 40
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
    const Song* song;
    u16 nextHit;
    u16 collapse;
    bool isTorn[FLOOR_PLATE_ROWS][FLOOR_PLATE_COLUMNS];
    bool isReleased;
    bool isLetterLoose[TITLE_LENGTH];
    Flying letters[TITLE_LENGTH];
    Flying plates[FLYING_PLATES];
    u16 plateAges[FLYING_PLATES];
    u16 nextPlate;
    Flying parcels[TUNNEL_PARCELS];
    u16 parcelKinds[TUNNEL_PARCELS];
    u16 nextParcel, nextParcelTime;
    bool hasCaught;
    u16 flashFramesLeft, starRush;
    u16 floorRowsLeft;
    bool isInSpace;
    u16 backdrop;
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

static u16 writePoints(char* text, u16 points)
{
    u16 length = uintToStr(points, text, 1);
    if (points == 0) return length;
    for (u16 zero = 0; zero < SCORE_ZEROS; zero++) text[length++] = '0';
    text[length] = 0;
    return length;
}

// One of the four tiles of a letter that is twice as big as the font's. The paint covers the floor
// but not the gaps between its plates, so the tile has to be put together for its place.
#define FLOOR_GAP_COLOR 1
#define FRESH_PAINT_COLOR 7
static void mixPaintedTile(char letter, u16 column, u16 row, u32* tile)
{
    const u32* original = letterPicture(font, letter);
    const u32* floor = floorTiles[plateTile(column, row)];
    u16 half = (column % PAINTED_LETTER_TILES) * 4;
    for (u16 y = 0; y < 8; y++)
    {
        u32 letterRow = original[(row % PAINTED_LETTER_TILES) * 4 + y / 2];
        tile[y] = 0;
        for (u16 x = 0; x < 8; x++)
        {
            u16 shift = 28 - 4 * x;
            u16 floorColor = (floor[y] >> shift) & 0xF;
            bool isPainted = (letterRow >> (28 - 4 * (half + x / 2))) & 0xF;
            tile[y] |= (u32) (isPainted && floorColor != FLOOR_GAP_COLOR ? FRESH_PAINT_COLOR : floorColor) << shift;
        }
    }
}

// Letters start in even columns and rows, so that the place also tells which part of a letter it is.
static u16 paintOnFloor(const char* text, u16 row, u16 firstTile)
{
    u16 length = strlen(text);
    u16 firstColumn = (SCREEN_COLUMNS / 2 - length) / 2 * 2;
    u16 tile = firstTile;
    for (u16 i = 0; i < length; i++)
    {
        if (text[i] == ' ') continue;
        for (u16 part = 0; part < TILES_PER_PAINTED_LETTER; part++)
        {
            u16 column = firstColumn + i * PAINTED_LETTER_TILES + part % PAINTED_LETTER_TILES;
            u16 partRow = row + part / PAINTED_LETTER_TILES;
            u32 mixed[8];
            mixPaintedTile(text[i], column, partRow, mixed);
            VDP_loadTileData(mixed, tile, 1, DMA);
            VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(FLOOR_PALETTE, FALSE, FALSE, FALSE, tile), column, partRow);
            tile++;
        }
    }
    return tile;
}

static void paintGoalOnFloor(u16 level, u16 goal)
{
    char text[PAINTED_LETTERS_MAX] = "LEVEL ";
    uintToStr(level, &text[strlen(text)], 1);
    u16 nextTile = paintOnFloor(text, PAINTED_LEVEL_ROW, PAINTED_TILES);
    strcpy(text, "GOAL ");
    writePoints(&text[strlen(text)], goal);
    paintOnFloor(text, PAINTED_GOAL_ROW, nextTile);
}
_Static_assert(PAINTED_LEVEL_ROW % 2 == 0 && PAINTED_GOAL_ROW % 2 == 0, "Painted letters start in even rows");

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
        if (!tunnel->isReleased && row < FIRST_ROW_BELOW_PAINT) continue;
        bool isVisible = floorToScreen(tunnel, row * PLATE_SIZE) < SCREEN_HEIGHT - PLATE_SIZE;
        if (tunnel->isTorn[row][column] || !isVisible) continue;
        if (bestColumn >= 0 && collapseOrder(tunnel->collapse, column) >= collapseOrder(tunnel->collapse, bestColumn)) continue;
        bestColumn = column;
        bestRow = row;
    }
    if (bestColumn >= 0) tearPlate(tunnel, bestColumn, bestRow);
}

static void hitDrum(Tunnel* tunnel)
{
    tunnel->engineKick = ENGINE_KICK;
    tearSomePlate(tunnel);
    if (tunnel->isReleased) tearSomePlate(tunnel);
}

static void strainAgainstClamps(Tunnel* tunnel)
{
    tunnel->floorScroll = tunnel->engineKick;
}

static void rushForward(Tunnel* tunnel, u16 framesSinceRelease)
{
    tunnel->floorSpeed = tunnel->engineKick + framesSinceRelease * TUNNEL_ACCELERATION;
    tunnel->floorScroll += tunnel->floorSpeed;
    tunnel->starRush = tunnel->floorSpeed / SUBPIXELS;
}

static void throwParcel(Tunnel* tunnel, u16 time, s16 playerX)
{
    s16 x = playerX + (s16) randomBelow(2 * PARCEL_SPREAD) - PARCEL_SPREAD;
    Flying* parcel = &tunnel->parcels[tunnel->nextParcel];
    *parcel = throwFrom(clamp(x, 0, RIGHTMOST_X), JUST_ABOVE_SCREEN);
    parcel->speedX /= 8;
    parcel->speedY = 3 * FLYING_UNITS + randomBelow(2 * FLYING_UNITS);
    tunnel->parcelKinds[tunnel->nextParcel] = randomBelow(PARCEL_KIND_COUNT);
    tunnel->nextParcel = (tunnel->nextParcel + 1) % TUNNEL_PARCELS;
    tunnel->nextParcelTime = time + TUNNEL_PARCEL_INTERVAL + randomBelow(TUNNEL_PARCEL_INTERVAL);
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

// Until the first parcel has been caught, they steer towards the ship. Everyone should see what the job is, even without touching the controller.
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

static void rushThroughTunnel(Tunnel* tunnel, u16 time, s16 playerX)
{
    tunnel->isReleased = time >= CLAMPS_OPEN;
    while (tunnel->nextHit < tunnel->song->drumHitCount && time >= tunnel->song->drumHits[tunnel->nextHit])
    {
        hitDrum(tunnel);
        tunnel->nextHit++;
    }
    if (time >= tunnel->nextParcelTime && time < PARCELS_END) throwParcel(tunnel, time, playerX);

    tunnel->titleFrame++;
    if (tunnel->settleFramesLeft > 0) tunnel->settleFramesLeft--;
    if (tunnel->isReleased) rushForward(tunnel, time - CLAMPS_OPEN);
    else strainAgainstClamps(tunnel);
    tunnel->engineKick -= tunnel->engineKick >> ENGINE_KICK_FADE_SHIFT;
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

// Colours are 0x0BGR, with one hexadecimal digit each for blue, green and red.
static u16 brightestOf(u16 one, u16 other)
{
    u16 brightest = 0;
    for (u16 channel = 0x00F; channel <= 0xF00; channel <<= 4) brightest |= max(one & channel, other & channel);
    return brightest;
}

static void calmDown(Tunnel* tunnel)
{
    if (tunnel->floorRowsLeft > 0) blowAwayFloor(tunnel);
    if (tunnel->flashFramesLeft > 0)
    {
        tunnel->flashFramesLeft--;
        u16 level = tunnel->flashFramesLeft * 2;
        u16 color = brightestOf(level << 8 | level << 4 | level, tunnel->backdrop);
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

static void updateTunnel(Tunnel* tunnel, s16 playerX)
{
    if (tunnel->isInSpace) calmDown(tunnel);
    else if (isThemeIntroOver()) shootIntoSpace(tunnel);
    else rushThroughTunnel(tunnel, XGM2_getElapsed(), playerX);
    aimParcels(tunnel, playerX);
    moveLooseThings(tunnel);
    placeTunnel(tunnel);
}

static void setUpTunnel(Tunnel* tunnel, const Song* song, u32 titleFrame, bool isAfterTitle)
{
    memset(tunnel, 0, sizeof(*tunnel));
    tunnel->song = song;
    tunnel->titleFrame = titleFrame;
    tunnel->settleFramesLeft = isAfterTitle ? BAY_SETTLE_FRAMES : 0;
    tunnel->collapse = randomBelow(COLLAPSE_COUNT);
    tunnel->nextParcelTime = PARCELS_START;
    tunnel->floorRowsLeft = BACKGROUND_ROWS;
    for (u16 i = 0; i < FLYING_PLATES; i++) hideFlying(&tunnel->plates[i]);
    for (u16 i = 0; i < TUNNEL_PARCELS; i++) hideFlying(&tunnel->parcels[i]);
}

// SGDK moves the colours a step closer in every vertical blank, while the game goes on.
static void fadeToBayColors(u16 backdrop)
{
    u16 colors[16 + 32];
    memcpy(colors, gameColors, sizeof(gameColors));
    colors[0] = backdrop;
    memcpy(&colors[16], bayColors, sizeof(bayColors));
    PAL_fadeTo(paletteColor(PAL0, 0), paletteColor(FLOOR_PALETTE, 15), colors, BAY_SETTLE_FRAMES, TRUE);
}

// The floor is drawn in black first. Then the colours fade in, and the VDP does the
// rest: no tile has to change. The title's letters become the paint on the floor.
static void openTunnel(const Tunnel* tunnel, u16 level, u16 goal)
{
    placeTunnel(tunnel);
    sendSprites();
    SYS_doVBlankProcess();

    PAL_setPalette(FLOOR_PALETTE, palette_black, CPU);
    drawFloor();
    paintGoalOnFloor(level, goal);
    scrollFloor(0);
    fadeToBayColors(tunnel->backdrop);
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
    hideSprites(ROCK_SPRITES, ROCK_COUNT);
    hideSprites(DROPPED_SPRITES, TOWED_MAX);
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

static void dropParcels(Handover* handover, Rope* rope)
{
    for (u16 i = 0; i < rope->count && handover->droppedCount < TOWED_MAX; i++)
    {
        TowedParcel* parcel = &rope->parcels[i];
        Vect2D_s16 place = nearestPixel(parcel);
        if (parcel->kind == NO_PARCEL || !isInHatch(handover, place)) continue;
        handover->dropped[handover->droppedCount++] = (DroppedParcel) { .x = place.x, .y = place.y, .kind = parcel->kind };
        playDeliverySound();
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
static void placeDroppedParcels(const Handover* handover)
{
    for (u16 i = 0; i < handover->droppedCount; i++)
    {
        const DroppedParcel* parcel = &handover->dropped[i];
        u16 shrunk = parcel->age / SHRINK_FRAMES;
        u16 tile = shrunk == 0 ? PARCEL_TILES + parcel->kind : SMALL_PARCEL_TILES + parcel->kind * SMALL_PARCEL_SIZES + shrunk - 1;
        if (parcel->age < GONE_FRAMES) placeSprite(DROPPED_SPRITES + i, parcel->x, parcel->y, tile);
        else if (parcel->age < GONE_FRAMES + POINTS_FRAMES) placePoints(DROPPED_SPRITES + i, parcel, i, parcel->age - GONE_FRAMES);
        else hideSprites(DROPPED_SPRITES + i, 1);
    }
}

static bool arePointsRising(const Handover* handover)
{
    return handover->droppedCount > 0 && handover->dropped[handover->droppedCount - 1].age <= GONE_FRAMES + POINTS_FRAMES;
}

// The sprites always show the same tiles, and this changes what is in them. The VDP fetches the new
// ones in the next vertical blank, so they can't be on the stack.
static void placeScore(u16 score, u16 goal)
{
    static u32 tiles[SCORE_LETTERS][8];
    char text[2 * SCORE_LETTERS];
    u16 length = writePoints(text, score);
    text[length++] = '/';
    length += writePoints(&text[length], goal);

    u16 color = score >= goal ? GOAL_REACHED : BELOW_GOAL;
    memset(tiles, 0, sizeof(tiles));
    for (u16 i = 0; i < length; i++) memcpy(tiles[i], scoreAlphabet[color][text[i] - FIRST_SCORE_LETTER], sizeof(tiles[i]));
    VDP_loadTileData(tiles[0], SCORE_TILES, SCORE_LETTERS, DMA_QUEUE);

    hideSprites(SCORE_SPRITES, SCORE_SPRITE_COUNT);
    for (u16 i = 0; i * LETTERS_PER_SPRITE < length; i++)
        VDP_setSprite(SCORE_SPRITES + i, CORNER_X + i * LETTERS_PER_SPRITE * BLOCK_SIZE, CORNER_Y, SPRITE_SIZE(LETTERS_PER_SPRITE, 1), TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, SCORE_TILES + i * LETTERS_PER_SPRITE));
}
#define HIGHEST_SCORE (HANDOVERS_MAX * TOWED_MAX * (TOWED_MAX + 1) / 2)
_Static_assert(HIGHEST_SCORE < 1000 && 3 + SCORE_ZEROS + 1 + 3 + SCORE_ZEROS <= SCORE_LETTERS, "There must be room for a score, a slash and a goal");

// ---- Between two levels ----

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

static void waitFrames(Stars* stars, u16 frames)
{
    for (u16 i = 0; i < frames; i++) showNextFrame(stars);
}

#define RESULT_LEFT_COLUMN 13
#define RESULT_RIGHT_COLUMN 27
enum { RESULT_LEVEL_ROW = 8, RESULT_SCORE_ROW = 11, RESULT_GOAL_ROW = 13, RESULT_VERDICT_ROW = 17 };

static void drawPoints(const char* label, u16 points, u16 row)
{
    char text[SCORE_LETTERS];
    u16 length = writePoints(text, points);
    VDP_drawText(label, RESULT_LEFT_COLUMN, row);
    VDP_drawText(text, RESULT_RIGHT_COLUMN - length, row);
}

#define COUNTING_STEPS 16
#define FRAMES_PER_COUNTING_STEP 3
static void countScore(Stars* stars, u16 score)
{
    if (score == 0) return;
    for (u16 step = 1; step <= COUNTING_STEPS; step++)
    {
        drawPoints("SCORE", score * step / COUNTING_STEPS, RESULT_SCORE_ROW);
        if (step % 2 == 0) playDeliverySound();
        waitFrames(stars, FRAMES_PER_COUNTING_STEP);
    }
}

// Short enough that the next launch is never far away, whether you made it or not.
#define FADE_FRAMES 16
#define FRAMES_BEFORE_VERDICT 20
#define VERDICT_FRAMES 90
static void showResult(Stars* stars, u16 level, u16 score, u16 goal)
{
    static const char* const verdicts[] = { "TRY AGAIN", "GOAL REACHED" };
    bool isReached = score >= goal;
    char levelText[] = "LEVEL 0";
    levelText[strlen(levelText) - 1] += level;

    hideSprites(0, SPRITE_COUNT);
    VDP_clearTileMapRect(BG_A, 0, 0, SCREEN_COLUMNS, BACKGROUND_ROWS);
    scrollFloor(0);
    VDP_drawText(levelText, (SCREEN_COLUMNS - strlen(levelText)) / 2, RESULT_LEVEL_ROW);
    drawPoints("GOAL", goal, RESULT_GOAL_ROW);
    drawPoints("SCORE", 0, RESULT_SCORE_ROW);
    waitFrames(stars, FRAMES_BEFORE_VERDICT);
    countScore(stars, score);
    waitFrames(stars, FRAMES_BEFORE_VERDICT);

    const char* verdict = verdicts[isReached];
    VDP_drawText(verdict, (SCREEN_COLUMNS - strlen(verdict)) / 2, RESULT_VERDICT_ROW);
    if (isReached) playPowerSound();
    else playCutSound();
    probeResultCount++;
    waitFrames(stars, VERDICT_FRAMES);
}
_Static_assert(JOURNEY_FLIGHTS < 10, "The level is written with one digit");

// ---- The end of the journey ----

// Everything you delivered on the levels you made it through rains down into one pile. The theme
// just plays on, because the journey ends where it starts over.
typedef struct
{
    u8 kinds[PILE_MAX];
    u16 count;
    u16 score;
} Pile;

#define DEPOT_ROW 26
#define DEPOT_Y (DEPOT_ROW * BLOCK_SIZE)
#define DEPOT_ROWS 2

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
    fadeToBayColors(backdrops[ASTEROIDS]);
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

// The pile can be more than 300 parcels, and the VDP has 80 sprites. So a parcel is only a sprite
// while it falls, and becomes part of the background when it lands.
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
                playDeliverySound();
                setSparkle(TOWED_MAX * landed / pile->count);
            }
            else placeSprite(RAIN_SPRITES + i % RAIN_MAX, place.x, min(y, place.y), PARCEL_TILES + pile->kinds[i]);
        }
        showNextFrame(stars);
    }
    probePileCount = pile->count;
}

#define FRAMES_BEFORE_PRESS_START 240
#define PILE_SCORE_ROW 2
#define PILE_PRESS_START_ROW 4
static void waitForStart(Stars* stars)
{
    for (u32 frame = 0; !isPressed(JOY_readJoypad(JOY_1), BUTTON_START); frame++)
    {
        if (frame == FRAMES_BEFORE_PRESS_START) VDP_drawText("PRESS START", PRESS_START_COLUMN, PILE_PRESS_START_ROW);
        showNextFrame(stars);
    }
    while (isPressed(JOY_readJoypad(JOY_1), BUTTON_START)) showNextFrame(stars);
}

static void showTotal(u16 score)
{
    char text[] = "TOTAL SCORE            ";
    writePoints(&text[strlen("TOTAL SCORE ")], score);
    VDP_drawText(text, (SCREEN_COLUMNS - strlen(text)) / 2, PILE_SCORE_ROW);
    playPowerSound();
}

static void showProudPile(Stars* stars, const Pile* pile)
{
    openDepot(stars);
    setSparkle(0);
    rainParcels(stars, pile);
    waitForMusic(stars, nextMusicTime(THEME_FRAMES_PER_BAR));
    showTotal(pile->score);
    probeJourneyCount++;
    waitForStart(stars);
}

// ---- Pause ----

static const char pauseSign[PAUSE_LETTERS] = "PAUSED";

static u32 stretchHalfRow(u32 row, bool isRightHalf)
{
    u32 stretched = 0;
    for (u16 x = 0; x < 4; x++)
    {
        u32 pixel = (row >> (28 - 4 * (x + (isRightHalf ? 4 : 0)))) & 0xF;
        stretched = stretched << 8 | pixel << 4 | pixel;
    }
    return stretched;
}

// The VDP takes a sprite's tiles column by column.
static void loadPauseSign(void)
{
    for (u16 i = 0; i < PAUSE_LETTERS; i++)
    {
        const u32* original = letterPicture(font, pauseSign[i]);
        u32 tiles[PAUSE_LETTER_TILES][PAUSE_LETTER_SIZE];
        for (u16 column = 0; column < PAUSE_LETTER_TILES; column++)
            for (u16 y = 0; y < PAUSE_LETTER_SIZE; y++)
                tiles[column][y] = fillWith(stretchHalfRow(original[y / 2], column > 0), COLOR_WHITE);
        VDP_loadTileData(tiles[0], PAUSE_TILES + i * TILES_PER_PAUSE_LETTER, TILES_PER_PAUSE_LETTER, DMA);
    }
}

static void showPauseSign(void)
{
    s16 x = (SCREEN_WIDTH - PAUSE_LETTERS * PAUSE_LETTER_SIZE) / 2;
    s16 y = (SCREEN_HEIGHT - PAUSE_LETTER_SIZE) / 2;
    for (u16 i = 0; i < PAUSE_LETTERS; i++)
        VDP_setSprite(PAUSE_SPRITES + i, x + i * PAUSE_LETTER_SIZE, y, SPRITE_SIZE(PAUSE_LETTER_TILES, PAUSE_LETTER_TILES), TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, PAUSE_TILES + i * TILES_PER_PAUSE_LETTER));
}

static bool isStartPressed(void)
{
    return isPressed(JOY_readJoypad(JOY_1), BUTTON_START);
}

// The VDP keeps drawing the last picture for as long as nobody changes it. The Z80 has to be told to
// stop, and since the flight follows the music's clock, everything carries on from the same beat.
static void waitWhilePaused(void)
{
    XGM2_pause();
    showPauseSign();
    sendSprites();
    while (isStartPressed()) SYS_doVBlankProcess();
    while (!isStartPressed()) SYS_doVBlankProcess();
    hideSprites(PAUSE_SPRITES, PAUSE_LETTERS);
    XGM2_resume();
}

// ---- The game ----

// The journey. The rules stay the same while the rocks get denser and the hatch of the last platform gets narrower. The parcels, one every "parcelInterval" frames, get
// scarcer: at first the rope is soon full again, but on the last level a full one is rare.
typedef struct
{
    u8 place;
    u8 rockGap;
    u8 hatchColumns;
    u8 parcelInterval;
    u8 goal;
    u8 song;
} FlightPlan;

static const FlightPlan flightPlans[] = {
    { .place = ASTEROIDS, .rockGap = 28, .hatchColumns = 8, .parcelInterval = 40, .goal = 10, .song = THEME },
    { .place = ASTEROIDS, .rockGap = 26, .hatchColumns = 8, .parcelInterval = 50, .goal = 12, .song = THEME },
    { .place = TRADE_ROUTE, .rockGap = 12, .hatchColumns = 8, .parcelInterval = 60, .goal = 15, .song = NIGHT },
    { .place = TRADE_ROUTE, .rockGap = 8, .hatchColumns = 8, .parcelInterval = 70, .goal = 18, .song = NIGHT },
    { .place = ASTEROIDS, .rockGap = 20, .hatchColumns = 6, .parcelInterval = 80, .goal = 20, .song = LATE },
    { .place = ASTEROIDS, .rockGap = 18, .hatchColumns = 6, .parcelInterval = 90, .goal = 22, .song = LATE },
    { .place = ASTEROIDS, .rockGap = 16, .hatchColumns = 6, .parcelInterval = 100, .goal = 25, .song = LATE }
};
_Static_assert(sizeof(flightPlans) / sizeof(flightPlans[0]) >= JOURNEY_FLIGHTS, "Every flight needs a plan");

typedef struct
{
    s16 shipX, shipY;
    Rope rope;
    LostCargo lost;
    u32 frame;
    u16 musicTime;
    Parcel falling[FALLING_COUNT];
    u16 framesToNextParcel;
    Tunnel tunnel;
    bool isTunnelShowing;
    Powers powers;
    bool hasCalledHatch;
    Rocks rocks;
    bool isHandover;
    u16 dropOffsReached, hatchesCalled;
    bool isDropOffShowing, isHatchNear;
    u16 warningFramesLeft;
    Handover handover;
    u8 delivered[HANDOVERS_MAX * TOWED_MAX];
    u16 deliveredCount;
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
    }
    placeRope(&flight->rope, flight->shipX, flight->shipY);
}

// The rope is seldom empty after the tunnel, so there's time to look around first.
#define FRAMES_BEFORE_FIRST_PARCEL 150
static void setUpFlight(Flight* flight, u16 number, u32 titleFrame, bool isAfterTitle)
{
    memset(flight, 0, sizeof(*flight));
    flight->number = number;
    flight->plan = &flightPlans[number];
    flight->shipX = PLAYER_START_X;
    flight->shipY = PLAYER_START_Y;
    flight->rope.shipX = FIX32(PLAYER_START_X);
    flight->rope.shipY = FIX32(PLAYER_START_Y);
    for (u16 i = 0; i < FALLING_COUNT; i++) flight->falling[i] = (Parcel) { .y = SCREEN_HEIGHT };
    flight->framesToNextParcel = FRAMES_BEFORE_FIRST_PARCEL;
    flight->isTunnelShowing = TRUE;
    setUpTunnel(&flight->tunnel, &songs[flight->plan->song], titleFrame, isAfterTitle);
    hideSprites(PAUSE_SPRITES, PAUSE_LETTERS);
    hideSprites(BUBBLE_SPRITE, 1);
    hideSprites(MAGNET_WAVE_SPRITES, MAGNET_WAVES);
    placeScore(0, flight->plan->goal);

    placeShipAndCargo(flight);
    placeLostCargo(&flight->lost);
    setUpRocks(&flight->rocks, flight->plan->place, flight->plan->rockGap);
    linkSprites();
    flight->tunnel.backdrop = backdrops[flight->plan->place];
    openTunnel(&flight->tunnel, number + 1, flight->plan->goal);
    loadWhitePalette();
}

static void takeHit(Flight* flight, const Hit* hit)
{
    if (!hit->isHit) return;
    showHit(hit, &flight->rope);
    probeHitCount++;
    probeLostCount += countCargo(&flight->rope, hit->parcelsLeft);
    cutRope(&flight->rope, &flight->lost, hit);
}

static void leaveTunnel(Flight* flight)
{
    updateTunnel(&flight->tunnel, flight->shipX);
    catchParcels(&flight->tunnel, &flight->rope, &flight->lost, (Vect2D_s16) { flight->shipX, flight->shipY });
    flight->isTunnelShowing = !isShowOver(&flight->tunnel);
    if (!flight->isTunnelShowing) PAL_setPalette(TRAFFIC_PALETTE, trafficColors, DMA_QUEUE_COPY);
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

// Nothing falls on top of a rock.
static void sendParcel(Flight* flight, u16 index, u16 kind)
{
    Parcel* parcel = &flight->falling[index];
    if (!isClearOfRocks(&flight->rocks, parcel->x + BLOCK_SIZE / 2, BLOCK_SIZE / 2)) return;
    parcel->y = JUST_ABOVE_SCREEN;
    parcel->kind = kind;
}

// Three in a row are rare when the colours are random, so some of the parcels match the end of the
// rope.
#define PARCELS_PER_MATCH 3
static u16 chooseKind(const Flight* flight)
{
    const Rope* rope = &flight->rope;
    u16 kind = randomBelow(PARCEL_KIND_COUNT);
    if (rope->count == 0 || randomBelow(PARCELS_PER_MATCH) > 0) return kind;
    u16 last = rope->parcels[rope->count - 1].kind;
    return last == NO_PARCEL ? kind : last;
}

static void sendParcels(Flight* flight)
{
    if (flight->musicTime >= LAST_ARRIVAL_TIME || !flight->tunnel.isInSpace) return;
    u16 free = 0;
    while (free < FALLING_COUNT && !hasLeftScreen(&flight->falling[free])) free++;
    if (free == FALLING_COUNT) return;
    if (flight->framesToNextParcel > 0)
    {
        flight->framesToNextParcel--;
        return;
    }
    flight->falling[free].x = randomBelow(RIGHTMOST_X);
    flight->framesToNextParcel = flight->plan->parcelInterval;
    sendParcel(flight, free, chooseKind(flight));
}

// The launch tunnel falls apart in time with the drums, so nothing may stop the game there. Three
// alike that were caught in it give their power in space.
static void updatePowers(Flight* flight)
{
    if (flight->isTunnelShowing) return;
    Vect2D_s16 ship = { flight->shipX, flight->shipY };
    Powers before = flight->powers;
    flight->powers = findPowers(&flight->rope);

    hideSprites(BUBBLE_SPRITE, 1);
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
    probeParcelX = flight->falling[0].x;
    probeParcelY = flight->falling[0].y;
    probeTowedCount = rope->count;
    probeRopeEndX = rope->count == 0 ? flight->shipX : F32_toRoundedInt(rope->parcels[rope->count - 1].x);
    probeMusicTime = flight->musicTime;
    probeFlightNumber = flight->number;
    probeIsHandover = flight->isHandover;
    probeIsDropOff = flight->isHatchNear;
    probeHatchX = hatchPlace(&flight->handover).x;
    probeHatchY = hatchPlace(&flight->handover).y;
    probeHatchWidth = flight->handover.platform.hatchColumns * BLOCK_SIZE;
    probeDeliveredCount = flight->handover.droppedCount;
    probeRope = rope;
    probeRocks = &flight->rocks;
    probeLoose = &flight->lost;
    probeFalling = flight->falling;
    probeLooseCount = flight->lost.count;
    probePowers = &flight->powers;
    probeScore = flight->score;
    probeGoal = flight->plan->goal;
    probeFrame++;
}

static void moveObstacles(Flight* flight)
{
    RockGoals goals = {
        .ship = { flight->shipX, flight->shipY },
        .isHatchNear = flight->isHatchNear,
        .hatchX = hatchPlace(&flight->handover).x
    };
    moveRocks(&flight->rocks, flight->falling, flight->musicTime, &goals);
}

// It takes 140 frames to cross the screen, but only 120 for the hatch to reach a ship with a full
// rope. So a doorbell rings and a sign blinks where the dock is coming, long enough ahead that
// you always have time to get there.
#define DOCK_WARNING_FRAMES 90
#define DOCK_SIGN_Y 24
#define DOCK_SIGN_BLINK_FRAMES 8

// When the warning starts. The docks are about 20 seconds apart, and the platform at the end comes
// as long after the last one.
static const u16 dropOffTimes[DROP_OFF_COUNT] = {
    THEME_PART_START(HARMONY_PART) + 2 * THEME_FRAMES_PER_BAR - DOCK_WARNING_FRAMES,
    THEME_PART_START(BREAKDOWN_PART) - DOCK_WARNING_FRAMES
};

static void rememberDelivered(Flight* flight)
{
    const Handover* handover = &flight->handover;
    for (u16 i = 0; i < handover->droppedCount; i++) flight->delivered[flight->deliveredCount++] = handover->dropped[i].kind;
}

static void finishDropOff(Flight* flight)
{
    rememberDelivered(flight);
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

static void deliver(Flight* flight)
{
    Handover* handover = &flight->handover;
    u16 before = pointsFor(handover->droppedCount);
    dropParcels(handover, &flight->rope);
    u16 points = pointsFor(handover->droppedCount) - before;
    if (points == 0) return;
    flight->score += points;
    placeScore(flight->score, flight->plan->goal);
}

static void openDropOff(Flight* flight)
{
    flight->isDropOffShowing = TRUE;
    flight->isHatchNear = TRUE;
    setUpDropOff(&flight->handover, flight->shipX);
    flight->warningFramesLeft = DOCK_WARNING_FRAMES;
    playDoorbell();
}

static void warnAboutDock(Flight* flight)
{
    flight->warningFramesLeft--;
    if (flight->warningFramesLeft / DOCK_SIGN_BLINK_FRAMES % 2 == 0)
    {
        hideSprites(DOCK_SIGN_SPRITE, 1);
        return;
    }
    u16 tile = TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, DOCK_SIGN_TILES);
    VDP_setSprite(DOCK_SIGN_SPRITE, hatchPlace(&flight->handover).x, DOCK_SIGN_Y, SPRITE_SIZE(DOCK_SIGN_SIDE_TILES, DOCK_SIGN_SIDE_TILES), tile);
}

static bool isDropOffDue(const Flight* flight)
{
    return flight->dropOffsReached < DROP_OFF_COUNT && flight->musicTime >= dropOffTimes[flight->dropOffsReached];
}

// Hatches never share the screen, and the last one has to be gone when the platform comes. The
// music doesn't wait for the short stops after hits and new powers, so there's room for some.
#define LAST_CALL_TIME (HANDOVER_TIME - 6 * THEME_FRAMES_PER_BAR)

// Three yellow ones only call once, however long you hold on to them.
static void callHatch(Flight* flight)
{
    if (!hasPower(&flight->powers, HATCH_CALL))
    {
        flight->hasCalledHatch = FALSE;
        return;
    }
    bool canCome = !flight->isTunnelShowing && !flight->isDropOffShowing && flight->hatchesCalled < CALLED_HATCHES_MAX && flight->musicTime < LAST_CALL_TIME;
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
    if (flight->warningFramesLeft > 0)
    {
        warnAboutDock(flight);
        return;
    }
    slidePlatform(handover);
    if (flight->isHatchNear)
    {
        deliver(flight);
        cutOffEmptyEnd(&flight->rope);
        if (hasHatchPassed(handover)) finishDropOff(flight);
    }
    placeDroppedParcels(handover);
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
}

static void handOver(Flight* flight)
{
    slidePlatform(&flight->handover);
    deliver(flight);
    placeDroppedParcels(&flight->handover);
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

static void addToPile(Pile* pile, const Flight* flight)
{
    for (u16 i = 0; i < flight->deliveredCount; i++) pile->kinds[pile->count++] = flight->delivered[i];
    pile->score += flight->score;
}

// Tells whether you reached the goal. If you didn't, nothing from this flight counts.
static bool playFlight(Stars* stars, Pile* pile, u16 number, u32 titleFrame, bool isAfterTitle)
{
    // Too big for the stack, which is only 2.5 KB.
    static Flight flight;
    drawPlace(stars, flightPlans[number].place);
    setUpFlight(&flight, number, titleFrame, isAfterTitle);
    setSparkle(0);
    startSong(flight.plan->song);
    bool wasStartPressed = TRUE;

    while (!isFlightOver(&flight))
    {
        if (isStartPressed() && !wasStartPressed) waitWhilePaused();
        wasStartPressed = isStartPressed();
        updateFlight(&flight, stars);
        sendSprites();
        updateProbes(&flight);

        // Wait until the VDP has finished drawing the current picture. In the short
        // pause before the next one (the "vertical blank"), SGDK sends what we
        // queued and reads the controller. This wait is also what keeps the game at
        // a steady speed.
        SYS_doVBlankProcess();
    }
    rememberDelivered(&flight);
    showResult(stars, number + 1, flight.score, flight.plan->goal);
    if (flight.score < flight.plan->goal) return FALSE;
    addToPile(pile, &flight);
    return TRUE;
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
    static Pile pile;
    memset(&pile, 0, sizeof(pile));
    u32 titleFrame = showTitleScreen(stars);
    // Memory starts out the same every time the console is switched on, but nobody presses Start
    // on the same frame.
    nextSongVersion = titleFrame % SONG_VERSIONS;
    bool isAfterTitle = TRUE;
    for (u16 number = 0; number < JOURNEY_FLIGHTS;)
    {
        bool isReached = playFlight(stars, &pile, number, titleFrame, isAfterTitle);
        if (isReached) number++;
        fadeToBlack();
        titleFrame = TITLE_LANDED_FRAME;
        isAfterTitle = FALSE;
    }
    showProudPile(stars, &pile);
    fadeToBlack();
}

// SGDK sets up the console and then calls main.
int main(bool justSwitchedOn)
{
    Stars stars = { .drift = { 0 }, .length = 1 };

    loadTiles();
    loadPauseSign();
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
