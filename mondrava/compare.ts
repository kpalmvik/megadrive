import { execFileSync } from "node:child_process";
import { createHash } from "node:crypto";
import { readFile } from "node:fs/promises";
import { fileURLToPath } from "node:url";
import { buildRom } from "./build.ts";
import { type Buttons, Console } from "./test/console.ts";
import { whereToGo, withShortField } from "./test/play.ts";

const FRAMES = 3000;
const FRAMES_PER_DECISION = 12;
const PROBES = [
  "probePlayerX",
  "probePlayerY",
  "probeParcelX",
  "probeParcelY",
  "probeTowedCount",
  "probeRopeEndX",
  "probeHitCount",
  "probeLostCount",
  "probeDeliveredCount",
  "probeResultCount",
  "probeFlightNumber",
];

// The Z80 runs beside the game, so the smallest change in timing can make the game read its
// clock a moment earlier or later. Counting vertical blanks instead makes two builds comparable.
const withoutMusicClock = (source: string) =>
  source
    .replace("#include <genesis.h>\n", "#include <genesis.h>\nstatic u32 tuneStart;\n")
    .replace("XGM2_play(music_theme);", "XGM2_play(music_theme); tuneStart = vtimer;")
    .replaceAll("XGM2_getElapsed()", "(vtimer - tuneStart)");

function randomNumbers(seed: number) {
  let state = seed;
  return (limit: number) => {
    state = (state * 1103515245 + 12345) & 0x7fffffff;
    return (state >> 8) % limit;
  };
}

async function play(source: string, seed: number) {
  const game = await Console.switchOn(await buildRom(() => withoutMusicClock(withShortField(source))));
  const random = randomNumbers(seed);
  game.leaveTitleScreen(100 + seed);
  let buttons: Buttons = {};
  return Array.from({ length: FRAMES }, (_, frame) => {
    if (frame % FRAMES_PER_DECISION === 0) {
      const distance = whereToGo(game) - game.s16("probePlayerX");
      const choice = random(4);
      const isChasing = choice < 2 || game.u16("probeIsHandover") === 1;
      buttons = isChasing ? { left: distance < -2, right: distance > 2 } : { left: choice === 2, right: choice === 3 };
    }
    game.play(1, buttons);
    return {
      picture: createHash("md5").update(game.pixels()).digest("hex"),
      state: PROBES.map((probe) => game.s16(probe)).join(),
    };
  });
}

const seed = Number(process.argv[2] ?? 1);
const folder = fileURLToPath(new URL(".", import.meta.url));
const lastCommit = execFileSync("git", ["show", "HEAD:./main.c"], { cwd: folder, encoding: "utf8" });
const workingCopy = await readFile(`${folder}main.c`, "utf8");
const [before, after] = [await play(lastCommit, seed), await play(workingCopy, seed)];
const differing = (part: "picture" | "state") => before.flatMap((frame, i) => (frame[part] === after[i][part] ? [] : [i]));
for (const part of ["state", "picture"] as const) {
  const frames = differing(part);
  console.log(`${part}: ${frames.length} of ${FRAMES} frames differ`, frames.slice(0, 8).join(" "));
}
console.log("The last frame, to show what the replay reached:");
console.log(Object.fromEntries(after.at(-1)!.state.split(",").map((value, i) => [PROBES[i], Number(value)])));
