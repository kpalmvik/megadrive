import { buildRom } from "./build.ts";
import { Console } from "./test/console.ts";
import { Rower } from "./test/rower.ts";

const FRAME = 3420 * 262; // master clock ticks. The recorded clock restarts every frame.
const [strokes = "4", rest = "10", startX] = process.argv.slice(2);

const inPlace = (source: string) => (startX ? source.replace(/#define START_X \d+/, `#define START_X ${startX}`) : source);
const console_ = await Console.switchOn(await buildRom(inPlace));
new Rower(console_);

// A frame's work starts when SGDK sends the queued data to the video chip and ends when the game
// asks to wait for the next picture. Interrupts and transfers in between are included.
const [start, end] = [console_.address("DMA_flushQueue"), console_.address("SYS_doVBlankProcessEx")];
const loads: { frame: number; share: number }[] = [];
let started: number | undefined;
let read = 0;
console_.host.setTrace({ capacity: 1 << 16, enabled: true, cpuMask: 1 });
const framesPerStroke = Number(rest) * 60;
for (let frame = 0; frame < Number(strokes) * framesPerStroke; frame++) {
  const part = (frame % framesPerStroke) / framesPerStroke;
  console_.play(1, { left: part < 0.45, right: part >= 0.45 && part < 0.9 });
  const { count } = console_.host.traceInfo();
  const { pc, clock } = console_.host.readTrace(read, count);
  read = count;
  for (let i = 0; i < pc.length; i++) {
    if (pc[i] === start) started = frame * FRAME + clock[i];
    if (pc[i] === end && started !== undefined) {
      loads.push({ frame, share: ((frame * FRAME + clock[i] - started) / FRAME) * 100 });
      started = undefined;
    }
  }
}
const mean = loads.reduce((sum, { share }) => sum + share, 0) / loads.length;
const worst = loads.toSorted((a, b) => b.share - a.share).slice(0, 8);
console.log(`${loads.length} frames, mean ${mean.toFixed(1)}% of a frame, ${console_.u16("probeLateFrames")} late`);
console.log(`Heaviest: ${worst.map(({ frame, share }) => `${share.toFixed(1)}% at ${frame}`).join(", ")}`);
process.exit();
