import { fileURLToPath } from "node:url";
import { buildRom } from "./build.ts";
import { Console } from "./test/console.ts";
import { Pilot } from "./test/pilot.ts";
import { whereToGo } from "./test/play.ts";

const path = (relative: string) => fileURLToPath(new URL(relative, import.meta.url));

const FRAMES_OF_FLIGHT = 1500;

const game = await Console.switchOn(await buildRom());
game.play(120);
game.screenshot(path("title.png"));
game.play(2, { start: true });
const pilot = new Pilot(game, { protectsRope: true });
for (let frame = 0; frame < FRAMES_OF_FLIGHT; frame++) pilot.fly(whereToGo(game));
game.screenshot(path("screenshot.png"));
console.log("Updated title.png and screenshot.png");
