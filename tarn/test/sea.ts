import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { Rower } from "./rower.ts";

export const APPROACH = 0;
export const DUET = 1;
export const DEPARTURE = 2;
export const LETTING_GO = 3;
export const DARK = 4;
export const PHRASES = 6;
export const right = { right: true };

export const atSea = (source: string) => source.replace("#define FIRST_PLACE LAKE", "#define FIRST_PLACE SEA");
export const afterTheDuet = (source: string) => atSea(source).replace("#define FIRST_CHAPTER APPROACH", "#define FIRST_CHAPTER DEPARTURE");

export const rowerIn = async (change: (source: string) => string) => new Rower(await Console.switchOn(await buildRom(change)));
export const chapter = ({ console }: Rower) => console.u16("probeChapter");

export function rowUntil(rower: Rower, wanted: number, strokes: number) {
  for (let i = 0; i < strokes && chapter(rower) < wanted; i++) rower.stroke(right, 10);
}

export function brightness({ console }: Rower) {
  const { rgba } = console.picture();
  let sum = 0;
  for (let i = 0; i < rgba.length; i += 4) sum += rgba[i] + rgba[i + 1] + rgba[i + 2];
  return sum / (rgba.length / 4) / 3;
}
