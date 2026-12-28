import { buildRom } from "../build.ts";
import { type Buttons, Console } from "./console.ts";
import { ROCK_BYTES, ROCK_COUNT } from "./pilot.ts";

const THEME_FRAMES_PER_BAR = 96;
export const CLIMAX_STARTS = (4 + 5 * 8) * THEME_FRAMES_PER_BAR;
export const THEME_ENDS = CLIMAX_STARTS + 8 * THEME_FRAMES_PER_BAR;

export const steer = (from: number, to: number): Buttons => ({ left: to < from - 1, right: to > from + 1 });
export const towed = (game: Console) => game.u16("probeTowedCount");
export const lost = (game: Console) => game.u16("probeLostCount");

function change(source: string, from: RegExp, to: string) {
  const changed = source.replace(from, to);
  if (changed === source) throw new Error(`main.c no longer has a line like ${from}`);
  return changed;
}

export const withoutRocks = (source: string) => change(source, /isGateDue \? NO_MORE_ROCKS : flight->musicTime/, "NO_MORE_ROCKS");

export const withFewParcels = (source: string) => change(source, /#define SHORT_STRAY_INTERVAL_FRAMES \d+/, "#define SHORT_STRAY_INTERVAL_FRAMES 150");

export const withoutPowers = (source: string) => change(source, /\.hasPowers = TRUE/g, ".hasPowers = FALSE");

export const [RED, BLUE, YELLOW, GREEN] = [0, 1, 2, 3];

export const withRopeOf = (kinds: number[]) => (source: string) =>
  change(
    change(
      change(source, /static void makeRoomForNinth\(/, `static const u16 kinds[TOWED_MAX] = { ${kinds} };\nstatic u16 rolledBy;\nstatic void makeRoomForNinth(`),
      /takeOffRope\(rope, 0\);/,
      "takeOffRope(rope, 0);\n    rolledBy++;",
    ),
    /tieToEnd\(rope, kind, catcher == SHIP\);/,
    "if (rope->count == 0) rolledBy = 0;\n    tieToEnd(rope, kinds[(rolledBy + rope->count) % TOWED_MAX], catcher == SHIP);",
  );

export const withManyCalledHatches = (source: string) => change(source, /#define CALLED_HATCHES_MAX \d+/, "#define CALLED_HATCHES_MAX 12");

export const callingHatchesNonstop = (source: string) => withManyCalledHatches(change(source, /if \(flight->hasCalledHatch \|\| !canCome\)/, "if (!canCome)"));

export const catchingNothing = (source: string) =>
  change(source, /if \(isWithinReach\(ship, x, y, SHIP_REACH \+ extraReach\)\) return SHIP;/, "return NOBODY;");

export const withoutHatches = (source: string) => change(source, /\.dropOffCount = DROP_OFFS_MAX/g, ".dropOffCount = 0");

export const withShortField = (source: string) =>
  change(source, /#define HANDOVER_TIME .*/, "#define HANDOVER_TIME (THEME_INTRO_FRAMES + 400)");

export const withGoalsOf = (points: number) => (source: string) => change(source, /\.goal = \d+/g, `.goal = ${points}`);

export const startingWithFlight = (number: number) => (source: string) =>
  change(source, /u16 number = 0;/, `u16 number = ${number} - 1;`);

export const withJourneyOf = (flights: number) => (source: string) =>
  change(source, /#define JOURNEY_FLIGHTS \d+/, `#define JOURNEY_FLIGHTS ${flights}`);

export const withOnlyRedOrdered = (source: string) =>
  change(source, /order\.kinds\[i\] = randomBelow\(PARCEL_KIND_COUNT\);/, "order.kinds[i] = RED_PARCEL;");

export const withOrderOf = (count: number) => (source: string) =>
  change(source, /makeOrder\((?!u16)[^)]*\);/, `makeOrder(${count});`);

export function chaseParcel(game: Console) {
  game.play(1, steer(game.s16("probePlayerX"), game.s16("probeParcelX")));
}

export function playUntil(game: Console, isDone: () => boolean, playFrame = () => chaseParcel(game)) {
  for (let frame = 0; frame < 6000; frame++) {
    if (isDone()) return;
    playFrame();
  }
  throw new Error("It never happened");
}

export const NOTHING_MISSING = 4;

export function orderedKinds(game: Console) {
  const order = game.behindPointer("probeOrder", 2 * game.u16("probeOrderCount"));
  return Array.from({ length: order.length / 2 }, (_, i) => order.readUInt16BE(i * 2));
}

export function towedKinds(game: Console) {
  const [parcelBytes, kindOffset] = [20, 16];
  const rope = game.behindPointer("probeRope", 8 * parcelBytes);
  return Array.from({ length: towed(game) }, (_, i) => rope.readUInt16BE(i * parcelBytes + kindOffset));
}

export function slidingParcels(game: Console) {
  const [parcelBytes, slideOffset] = [20, 18];
  const rope = game.behindPointer("probeRope", 8 * parcelBytes);
  return Array.from({ length: towed(game) }, (_, i) => rope.readUInt16BE(i * parcelBytes + slideOffset)).filter((framesLeft) => framesLeft > 0).length;
}

export function looseParcels(game: Console) {
  const [parcelBytes, pixel, screenHeight] = [20, 1024, 224];
  const count = game.u16("probeLooseCount");
  const parcels = game.behindPointer("probeLoose", 12 * parcelBytes);
  return Array.from({ length: count }, (_, i) => i * parcelBytes)
    .map((at) => ({ x: parcels.readInt32BE(at) / pixel, y: parcels.readInt32BE(at + 4) / pixel, speedX: parcels.readInt32BE(at + 8) / pixel }))
    .filter(({ y }) => y < screenHeight);
}

export function missingFrom(ordered: number[], towedNow: number[]) {
  const unclaimed = [...towedNow];
  return ordered.filter((kind) => {
    const found = unclaimed.indexOf(kind);
    if (found >= 0) unclaimed.splice(found, 1);
    return found < 0;
  });
}

export function rocksOnScreen(game: Console) {
  const rocks = game.behindPointer("probeRocks", ROCK_COUNT * ROCK_BYTES);
  const tops = Array.from({ length: ROCK_COUNT }, (_, i) => rocks.readInt16BE(i * ROCK_BYTES + 2));
  return tops.filter((y) => y > -16 && y < 224).length;
}

export const hatchIsNear = (game: Console) => game.u16("probeIsDropOff") === 1;

export function whereToGo(game: Console) {
  if (game.u16("probeIsHandover") || hatchIsNear(game)) return game.s16("probeHatchX") + game.u16("probeHatchWidth") / 2 - 4;
  return game.s16("probeParcelX");
}

const SHIP_REACH = 8;

export function fallingParcels(game: Console) {
  const [parcelBytes, parcelCount] = [6, 4];
  const falling = game.behindPointer("probeFalling", parcelBytes * parcelCount);
  return Array.from({ length: parcelCount }, (_, i) => i * parcelBytes)
    .map((at) => ({ x: falling.readInt16BE(at), y: falling.readInt16BE(at + 2) }))
    .filter(({ y }) => y < 224);
}

export function whereToCollect(game: Console) {
  if (game.u16("probeIsHandover") || hatchIsNear(game)) return whereToGo(game);
  const [shipX, shipY] = [game.s16("probePlayerX"), game.s16("probePlayerY")];
  const [closest] = fallingParcels(game)
    .filter(({ x, y }) => y < shipY && Math.abs(x - shipX) < shipY - y + SHIP_REACH)
    .sort((a, b) => b.y - a.y);
  return closest?.x ?? shipX;
}

export function powerEnd(game: Console, kind: number) {
  const [powerBytes, endOffset] = [4, 2];
  return game.behindPointer("probePowers", 4 * powerBytes).readUInt16BE(kind * powerBytes + endOffset);
}
export const hasPower = (game: Console, kind: number) => powerEnd(game, kind) > 0;

export const [LEFT, MIDDLE, RIGHT] = [44, 160, 268];
export const FULL = 8;
export const flyTo = (game: Console, x: number) => game.play(1, steer(game.s16("probePlayerX"), x));
export const collect = (game: Console) => flyTo(game, whereToCollect(game));
export const sweep = (game: Console) => flyTo(game, game.u32("probeFrame") % 200 < 100 ? LEFT : RIGHT);
export const isFieldOver = (game: Console) => game.u16("probeMusicTime") >= CLIMAX_STARTS;

export async function startWith(wait: number, ...edits: ((source: string) => string)[]) {
  const game = await Console.switchOn(await buildRom((source) => edits.reduce((edited, edit) => edit(edited), source)));
  game.leaveTitleScreen(wait);
  game.play(30);
  return game;
}
