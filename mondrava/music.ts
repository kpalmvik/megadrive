import { execFileSync } from "node:child_process";
import { existsSync } from "node:fs";
import { mkdir, rename, rm } from "node:fs/promises";
import { fileURLToPath } from "node:url";

const CTRMML_URL = "https://github.com/superctr/ctrmml.git";
const CTRMML_COMMIT = "ca87769a5e73d69a514401e15a8d8bb193a3c0ef";

const path = (relative: string) => fileURLToPath(new URL(relative, import.meta.url));

async function musicCompiler() {
  const cached = path(`node_modules/.cache/mondrava/ctrmml-${CTRMML_COMMIT}`);
  if (!existsSync(`${cached}/mmlc`)) {
    console.log("Building the music compiler, once");
    const building = `${cached}.building`;
    await rm(building, { recursive: true, force: true });
    await mkdir(building, { recursive: true });
    const run = (command: string, ...args: string[]) =>
      execFileSync(command, args, { cwd: building, stdio: ["ignore", "ignore", "pipe"] });
    run("git", "init", "--quiet", "--object-format=sha1");
    run("git", "fetch", "--quiet", "--depth=1", CTRMML_URL, CTRMML_COMMIT);
    run("git", "checkout", "--quiet", "FETCH_HEAD");
    run("make", "mmlc");
    await rm(cached, { recursive: true, force: true });
    await rename(building, cached);
  }
  return `${cached}/mmlc`;
}

try {
  const tune = process.argv[2];
  if (!tune || !existsSync(path(`res/${tune}.mml`)))
    throw new Error("Say which tune to compile, by its file name in res/: npm run music title");
  const compiler = await musicCompiler();
  execFileSync(compiler, ["-o", path(`res/${tune}.vgm`), path(`res/${tune}.mml`)], { stdio: ["ignore", "ignore", "inherit"] });
  console.log(`Wrote res/${tune}.vgm. Run npm run build to put it in the game`);
} catch (error) {
  console.error(error instanceof Error ? error.message : error);
  process.exitCode = 1;
}
