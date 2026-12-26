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
