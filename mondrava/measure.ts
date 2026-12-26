import { isMainThread, parentPort, Worker, workerData } from "node:worker_threads";
import { buildRom } from "./build.ts";
import { Console } from "./test/console.ts";
import { Pilot } from "./test/pilot.ts";
import { startingWithFlight } from "./test/play.ts";
import { surveyFlight } from "./test/survey.ts";

const FLIGHTS = 7;

type Trip = { flight: number; protectsRope: boolean; seed: number };

async function survey({ flight, protectsRope, seed }: Trip) {
  const game = await Console.switchOn(await buildRom(startingWithFlight(flight)));
  game.leaveTitleScreen(100 + seed);
  return surveyFlight(game, new Pilot(game, { protectsRope }));
}

const inWorker = (trip: Trip) =>
  new Promise((resolve, reject) => {
    const worker = new Worker(new URL(import.meta.url), { workerData: trip });
    worker.once("message", resolve);
    worker.once("error", reject);
  });

if (isMainThread) {
  const seed = Number(process.argv[2] ?? 1);
  const trips = Array.from({ length: FLIGHTS }, (_, i) => [true, false].map((protectsRope) => ({ flight: i + 1, protectsRope, seed }))).flat();
  const surveys = await Promise.all(trips.map(inWorker));
  console.table(
    trips.map(({ flight, protectsRope }, i) => ({
      flight,
      protects: protectsRope ? "rope" : "ship only",
      ...(surveys[i] as Awaited<ReturnType<typeof survey>>),
    })),
  );
} else {
  parentPort!.postMessage(await survey(workerData));
}
