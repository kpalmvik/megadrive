import { fileURLToPath } from "node:url";
import { buildRom } from "./build.ts";
import { Console } from "./test/console.ts";
import { Pilot } from "./test/pilot.ts";
import { powerUpIsFalling, whereToCollect, whereToPowerUp } from "./test/play.ts";

const path = (relative: string) => fileURLToPath(new URL(relative, import.meta.url));

const FRAMES_OF_FLIGHT = 2751;

const game = await Console.switchOn(await buildRom());
game.play(130);
game.screenshot(path("title.png"));
game.play(2, { start: true });
const pilot = new Pilot(game, { protectsRope: true });
for (let frame = 0; frame < FRAMES_OF_FLIGHT; frame++) pilot.fly(powerUpIsFalling(game) ? whereToPowerUp(game) : whereToCollect(game));
game.screenshot(path("screenshot.png"));
console.log("Updated title.png and screenshot.png");
