import { availableParallelism } from "node:os";
import { isMainThread, parentPort, Worker, workerData } from "node:worker_threads";
import { buildRom } from "./build.ts";
import { LAP, waitFor } from "./test/audience.ts";
import { Console } from "./test/console.ts";

const FRAME = 3420 * 262; // master clock ticks. The recorded clock restarts every frame.
const PARTS = Math.max(2, Math.min(8, Math.floor(availableParallelism() / 2)));

type Part = { first: number; frames: number; hammering: boolean };
type Load = { clock: number; share: number };

// A frame's work starts when SGDK sends the queued data to the video chip and ends when the show
// asks to wait for the next picture. Interrupts and transfers in between are included.
async function measure({ first, frames, hammering }: Part): Promise<Load[]> {
  const show = await Console.switchOn(await buildRom());
  waitFor(show, 1);
  const buttons = (frame: number) => ({ a: hammering && frame % 4 < 2 });
  for (let frame = 0; frame < first; frame++) show.play(1, buttons(frame));

  const [start, end] = [show.address("DMA_flushQueue"), show.address("SYS_doVBlankProcessEx")];
  const loads: Load[] = [];
  let started: number | undefined;
  let read = 0;
  show.host.setTrace({ capacity: 1 << 16, enabled: true, cpuMask: 1 });
  for (let frame = 0; frame < frames; frame++) {
    show.play(1, buttons(first + frame));
    const { count } = show.host.traceInfo();
    const { pc, clock } = show.host.readTrace(read, count);
    read = count;
    for (let i = 0; i < pc.length; i++) {
      if (pc[i] === start) started = frame * FRAME + clock[i];
      if (pc[i] === end && started !== undefined) {
        loads.push({ clock: show.u16("probeClock"), share: ((frame * FRAME + clock[i] - started) / FRAME) * 100 });
        started = undefined;
      }
    }
  }
  return loads;
}

const inWorker = (part: Part) =>
  new Promise<Load[]>((resolve, reject) => {
    const worker = new Worker(new URL(import.meta.url), { workerData: part });
    worker.once("message", resolve);
    worker.once("error", reject);
  });

if (isMainThread) {
  const hammering = process.argv.includes("--hammering");
  const frames = Math.ceil(LAP / PARTS);
  const parts = Array.from({ length: PARTS }, (_, i) => ({ first: i * frames, frames, hammering }));
  const loads = (await Promise.all(parts.map(inWorker))).flat();
  const mean = loads.reduce((sum, { share }) => sum + share, 0) / loads.length;
  const worst = loads.toSorted((a, b) => b.share - a.share).slice(0, 12);
  console.log(`${hammering ? "Hammering the button: " : ""}${loads.length} frames, mean ${mean.toFixed(1)}% of a frame`);
  console.log(`Heaviest: ${worst.map(({ clock, share }) => `${share.toFixed(1)}% at ${clock}`).join(", ")}`);
} else {
  parentPort!.postMessage(await measure(workerData));
  process.exit();
}
