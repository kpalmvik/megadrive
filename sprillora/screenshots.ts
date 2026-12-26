import { fileURLToPath } from "node:url";
import { buildRom } from "./build.ts";
import { waitFor } from "./test/audience.ts";
import { Console } from "./test/console.ts";

const path = (relative: string) => fileURLToPath(new URL(relative, import.meta.url));

const TITLE_IS_WRITTEN = 400;
const FINALE = 4250;

const show = await Console.switchOn(await buildRom());
waitFor(show, TITLE_IS_WRITTEN);
show.screenshot(path("title.png"));
waitFor(show, FINALE);
show.screenshot(path("screenshot.png"));
console.log("Updated title.png and screenshot.png");
process.exit();
