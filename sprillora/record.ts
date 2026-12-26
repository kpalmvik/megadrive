import { spawn } from "node:child_process";
import { once } from "node:events";
import { mkdirSync, rmSync, writeFileSync } from "node:fs";
import { fileURLToPath } from "node:url";
import { buildRom } from "./build.ts";
import { Console } from "./test/console.ts";

const FRAMES_PER_SECOND = 59.92;

const path = (relative: string) => fileURLToPath(new URL(relative, import.meta.url));

const [name = "sprillora", seconds = "95", skip = "0"] = process.argv.slice(2);
const show = await Console.switchOn(await buildRom());
mkdirSync(path("recordings"), { recursive: true });
const soundFile = path(`recordings/${name}.pcm`);
const videoFile = path(`recordings/${name}.mp4`);

const silentVideo = path(`recordings/${name}.silent.mp4`);
const encoder = spawn(
  "ffmpeg",
  ["-y", "-loglevel", "error", "-f", "rawvideo", "-pix_fmt", "rgba", "-s", "320x224", "-r", String(FRAMES_PER_SECOND), "-i", "-", "-vf", "scale=960:672:flags=neighbor,format=yuv420p", "-c:v", "libx264", "-crf", "16", silentVideo],
  { stdio: ["pipe", "inherit", "inherit"] },
);
// The console starts in a narrower picture size.
do show.play(1);
while (show.picture().width !== 320);
show.play(Number(skip));
show.takeSound();
const sound: Buffer[] = [];
for (let frame = 0; frame < Number(seconds) * FRAMES_PER_SECOND; frame++) {
  show.play(1);
  if (!encoder.stdin.write(Buffer.from(show.picture().rgba))) await once(encoder.stdin, "drain");
  for (const part of show.takeSound()) sound.push(Buffer.from(part.buffer, part.byteOffset, part.byteLength));
}
encoder.stdin.end();
await once(encoder, "close");

writeFileSync(soundFile, Buffer.concat(sound));
const mixer = spawn(
  "ffmpeg",
  ["-y", "-loglevel", "error", "-i", silentVideo, "-f", "s16le", "-ar", String(Math.round(show.soundRate)), "-ac", "2", "-i", soundFile, "-c:v", "copy", "-c:a", "aac", "-b:a", "192k", "-shortest", videoFile],
  { stdio: "inherit" },
);
await once(mixer, "close");
rmSync(silentVideo);
rmSync(soundFile);
console.log(`Recorded ${videoFile}`);
process.exit();
