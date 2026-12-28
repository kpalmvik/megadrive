import type { Console } from "./console.ts";
import { gateOnScreen, type Pilot } from "./pilot.ts";
import { CLIMAX_STARTS, lost, playUntil, rocksOnScreen, whereToCollect } from "./play.ts";

const FREEZE_FRAMES_PER_HIT = 10;
const FREEZE_FRAMES_PER_POWER = 16;

export function surveyFlight(game: Console, pilot: Pilot, goal = whereToCollect) {
  const survey = { hits: 0, hitsWithCustoms: 0, lost: 0, averageRocks: 0, mostRocks: 0, droppedFrames: 0 };
  let framesWithoutUpdate = 0;
  let [rocksSeen, frames] = [0, 0];
  playUntil(game, () => game.u16("probeMusicTime") >= CLIMAX_STARTS, () => {
    const [hitsBefore, frameBefore] = [game.u16("probeHitCount"), game.u32("probeFrame")];
    pilot.fly(goal(game));
    if (frameBefore > 0 && game.u32("probeFrame") === frameBefore) framesWithoutUpdate++;
    if (gateOnScreen(game)) survey.hitsWithCustoms += game.u16("probeHitCount") - hitsBefore;
    const rocks = rocksOnScreen(game);
    survey.mostRocks = Math.max(survey.mostRocks, rocks);
    rocksSeen += rocks;
    frames++;
  });
  survey.averageRocks = Math.round((10 * rocksSeen) / frames) / 10;
  survey.hits = game.u16("probeHitCount");
  survey.lost = lost(game);
  survey.droppedFrames = framesWithoutUpdate - survey.hits * FREEZE_FRAMES_PER_HIT - game.u16("probeNewPowerCount") * FREEZE_FRAMES_PER_POWER;
  return survey;
}
