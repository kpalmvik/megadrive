import type { Rower } from "./rower.ts";

/** The bright dots in the water, except where the moon is. Everything that burns is yellower than they are. */
export function stars({ console }: Rower) {
  const { rgba, width } = console.picture();
  const found: { x: number; y: number }[] = [];
  for (let y = 112; y < 184; y++)
    for (let x = 136; x < 316; x++) {
      const [r, g, b] = rgba.slice((y * width + x) * 4);
      const isByTheMoon = Math.hypot(x - 236, y - 176) < 20;
      if (!isByTheMoon && r > 165 && g >= r && b > 210) found.push({ x, y });
    }
  return found;
}
