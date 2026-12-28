import { type Buttons, Console } from "./console.ts";

export const right = { right: true };
export const left = { left: true };

/** Someone in the boat, who counts in seconds whatever the console's speed. */
export class Rower {
  readonly console: Console;
  private readonly framesPerSecond: number;
  private isReady = false;

  constructor(console: Console, framesPerSecond = 60) {
    this.console = console;
    this.framesPerSecond = framesPerSecond;
    while (this.console.u16("probeFrame") < 30) this.console.play(1);
  }

  wait(seconds: number) {
    this.console.play(Math.round(seconds * this.framesPerSecond));
  }

  /** The oars begin in the middle, so a whole first stroke starts with leaning forward. */
  reachForTheFirstStroke() {
    if (!this.isReady) this.console.play(Math.round(this.framesPerSecond * 0.75), { left: true });
    this.isReady = true;
  }

  /** Lean back to pull, lean forward again, and then rest. The time includes all three. */
  stroke(buttons: Buttons, seconds: number) {
    this.reachForTheFirstStroke();
    const frames = Math.round(seconds * this.framesPerSecond);
    const lean = Math.min(Math.round(this.framesPerSecond * 1.35), Math.floor(frames * 0.45));
    this.console.play(lean, buttons);
    this.console.play(lean, { ...buttons, right: false, left: true });
    this.console.play(frames - lean * 2);
  }

  get x() {
    return this.console.u16("probeX");
  }

  get y() {
    return this.console.u16("probeY");
  }

  /** The boat finds its way to the jetty by itself. */
  get isGlidingIn() {
    return this.console.u16("probeGlidingIn") === 1;
  }

  /** The boat has stopped at the jetty by the cabin. */
  get isHome() {
    return this.console.u16("probeHome") === 1;
  }

  /** How brightly the lake glows, 0-32. */
  get glow() {
    return this.console.u16("probeGlow");
  }
}
