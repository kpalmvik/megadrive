import type { Console } from "./console.ts";

// D minor pentatonic: D, F, G, A and C, as semitones above C.
const SCALE = new Set([2, 5, 7, 9, 0]);

export class Ear {
  private readonly console: Console;

  constructor(console: Console) {
    this.console = console;
  }

  /** Plays on and returns what was heard, as one channel between -1 and 1. */
  listen(seconds: number) {
    this.console.takeSound();
    this.console.play(Math.round(seconds * 60));
    const stereo = this.console.takeSound();
    const mono = new Float64Array(stereo.reduce((sum, part) => sum + part.length / 2, 0));
    let at = 0;
    for (const part of stereo) for (let i = 0; i < part.length; i += 2) mono[at++] = (part[i] + part[i + 1]) / 65536;
    return mono;
  }

  /** How strong one pitch is in the sound. */
  strength(sound: Float64Array, frequency: number) {
    let real = 0;
    let imaginary = 0;
    const step = (2 * Math.PI * frequency) / this.console.soundRate;
    for (let i = 0; i < sound.length; i++) {
      const window = 0.5 - 0.5 * Math.cos((2 * Math.PI * i) / sound.length);
      real += sound[i] * window * Math.cos(step * i);
      imaginary += sound[i] * window * Math.sin(step * i);
    }
    return (Math.hypot(real, imaginary) * 4) / sound.length;
  }

  /** The strongest note between two MIDI numbers, and how strong it is. */
  loudestNote(sound: Float64Array, from = 48, to = 78) {
    let best = { note: 0, strength: 0 };
    for (let note = from; note <= to; note += 0.25) {
      const strength = this.strength(sound, 440 * 2 ** ((note - 69) / 12));
      if (strength > best.strength) best = { note, strength };
    }
    return best;
  }
}

export const isInScale = (note: number) => Number.isInteger(note) && SCALE.has(note % 12);
export const loudness = (sound: Float64Array) => Math.sqrt(sound.reduce((sum, v) => sum + v * v, 0) / sound.length);
export const decibels = (value: number, reference = 1) => 20 * Math.log10(Math.max(value, 1e-9) / reference);
