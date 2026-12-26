import { type Buttons, Console } from "./console.ts";

/** Someone in the boat, who counts in seconds whatever the console's speed. */
export class Rower {
  readonly console: Console;
  private readonly framesPerSecond: number;

  constructor(console: Console, framesPerSecond = 60) {
    this.console = console;
    this.framesPerSecond = framesPerSecond;
    while (this.console.u16("probeFrame") < 30) this.console.play(1);
  }

  wait(seconds: number) {
    this.console.play(Math.round(seconds * this.framesPerSecond));
  }

  /** One stroke, and then a rest. The time includes both. A calm pull takes a second, and a hurried one less. */
  stroke(buttons: Buttons, seconds: number) {
    const frames = Math.round(seconds * this.framesPerSecond);
    const held = Math.min(Math.round(this.framesPerSecond * 1.1), Math.ceil(frames * 0.4));
    this.console.play(held, buttons);
    this.console.play(frames - held);
  }

  get x() {
    return this.console.u16("probeX");
  }

  get y() {
    return this.console.u16("probeY");
  }

  /** 0 when the water is blind, 8 when it's still. */
  get clarity() {
    return this.console.u16("probeClarity");
  }
}
