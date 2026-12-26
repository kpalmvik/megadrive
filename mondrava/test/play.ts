import type { Buttons, Console } from "./console.ts";

export const steer = (from: number, to: number): Buttons => ({ left: to < from - 1, right: to > from + 1 });
export const towed = (game: Console) => game.u16("probeTowedCount");
export const lost = (game: Console) => game.u16("probeLostCount");

export function chaseParcel(game: Console) {
  game.play(1, steer(game.s16("probePlayerX"), game.s16("probeParcelX")));
}

export function playUntil(game: Console, isDone: () => boolean, playFrame = () => chaseParcel(game)) {
  for (let frame = 0; frame < 5000; frame++) {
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

export function missingFrom(ordered: number[], towedNow: number[]) {
  const unclaimed = [...towedNow];
  return ordered.filter((kind) => {
    const found = unclaimed.indexOf(kind);
    if (found >= 0) unclaimed.splice(found, 1);
    return found < 0;
  });
}
