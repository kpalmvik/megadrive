import { type Buttons, Console } from "./console.ts";

export const right = { right: true };
export const left = { left: true };
const READY = 0;
const FINISH = 256;

/** Someone in the boat, who counts in seconds whatever the console's speed. */
export class Rower {
  readonly console: Console;
  private readonly framesPerSecond: number;
  private isReady = false;
  private lean: Buttons = left;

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
    if (!this.isReady && this.console.u16("probeOars") !== READY) this.console.play(Math.round(this.framesPerSecond * 0.75), { left: true });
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

  /** One stroke that follows the oars all the way, back and forward, and turns when they have arrived. */
  follow() {
    this.reachForTheFirstStroke();
    this.leanUntil(right, FINISH);
    this.leanUntil(left, READY);
  }

  /** Follows the oars too, but for a number of frames instead of whole strokes. */
  keepRowing(frames: number) {
    for (let i = 0; i < frames; i++) {
      const oars = this.console.u16("probeOars");
      if (oars === READY) this.lean = right;
      if (oars === FINISH) this.lean = left;
      this.console.play(1, this.lean);
    }
  }

  private leanUntil(buttons: Buttons, there: number) {
    while (this.console.u16("probeOars") !== there && !this.isHome) this.console.play(1, buttons);
  }

  get x() {
    return this.console.u16("probeX");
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
