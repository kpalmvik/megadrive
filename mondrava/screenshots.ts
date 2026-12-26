import { fileURLToPath } from "node:url";
import { buildRom } from "./build.ts";
import { type Buttons, Console } from "./test/console.ts";

const path = (relative: string) => fileURLToPath(new URL(relative, import.meta.url));

const flight: [frames: number, buttons: Buttons][] = [
  [398, {}],
  [43, { right: true }],
  [33, {}],
  [22, { left: true }],
  [18, { right: true }],
  [16, { left: true }],
  [60, { right: true }],
];

const game = await Console.switchOn(await buildRom());
game.play(120);
game.screenshot(path("title.png"));
game.play(2, { start: true });
for (const [frames, buttons] of flight) game.play(frames, buttons);
game.screenshot(path("screenshot.png"));
console.log("Updated title.png and screenshot.png");
