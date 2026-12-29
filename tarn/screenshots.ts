import { fileURLToPath } from "node:url";
import { buildRom } from "./build.ts";
import { Console } from "./test/console.ts";
import { right, Rower } from "./test/rower.ts";

const path = (relative: string) => fileURLToPath(new URL(relative, import.meta.url));

const game = await buildRom();
const beginning = new Rower(await Console.switchOn(game));
beginning.wait(1);
beginning.console.screenshot(path("title.png"));

const underWay = new Rower(await Console.switchOn(game));
for (let i = 0; i < 9; i++) underWay.follow();
underWay.console.play(50, right);
underWay.console.screenshot(path("screenshot.png"));
console.log("Updated title.png and screenshot.png");
process.exit();
