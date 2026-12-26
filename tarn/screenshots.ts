import { fileURLToPath } from "node:url";
import { buildRom } from "./build.ts";
import { Console } from "./test/console.ts";
import { Rower } from "./test/rower.ts";

const path = (relative: string) => fileURLToPath(new URL(relative, import.meta.url));

const game = await buildRom();
const beginning = new Rower(await Console.switchOn(game));
beginning.wait(1);
beginning.console.screenshot(path("title.png"));

const underWay = new Rower(await Console.switchOn(game));
for (let i = 0; i < 15; i++) underWay.stroke({ right: true }, 2.8);
underWay.wait(2);
underWay.console.screenshot(path("screenshot.png"));
console.log("Updated title.png and screenshot.png");
process.exit();
