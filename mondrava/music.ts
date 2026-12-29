import { execFileSync } from "node:child_process";
import { existsSync } from "node:fs";
import { mkdir, readdir, readFile, rename, rm, writeFile } from "node:fs/promises";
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

const originalOf = (mml: string) => mml.match(/^#like (\w+)$/m)?.[1];

// A track or macro is named at the start of its line, and indented lines continue it.
function definitions(mml: string) {
  const blocks = new Map<string, string>();
  let name = "";
  for (const line of mml.split("\n")) {
    if (/^[^\s;]/.test(line)) name = line.split(/\s/)[0];
    blocks.set(name, `${blocks.get(name) ?? ""}${line}\n`);
  }
  return blocks;
}

async function wholeTune(tune: string) {
  const mml = await readFile(path(`res/${tune}.mml`), "utf8");
  const original = originalOf(mml);
  if (!original) return mml;
  const changes = definitions(mml);
  changes.delete("#like");
  return [...new Map([...definitions(await wholeTune(original)), ...changes]).values()].join("");
}

async function versionsOf(tune: string) {
  const others = (await readdir(path("res"))).filter((file) => file.endsWith(".mml")).map((file) => file.replace(".mml", ""));
  const isVersion = await Promise.all(others.map(async (other) => originalOf(await readFile(path(`res/${other}.mml`), "utf8")) === tune));
  return [tune, ...others.filter((_, i) => isVersion[i])];
}

async function compile(compiler: string, tune: string) {
  // The compiler looks for the samples next to the tune.
  const whole = path(`res/${tune}.whole.mml`);
  await writeFile(whole, await wholeTune(tune));
  try {
    execFileSync(compiler, ["-o", path(`res/${tune}.vgm`), whole], { stdio: ["ignore", "ignore", "inherit"] });
  } finally {
    await rm(whole);
  }
  console.log(`Wrote res/${tune}.vgm`);
}

try {
  const tune = process.argv[2];
  if (!tune || !existsSync(path(`res/${tune}.mml`)))
    throw new Error("Say which tune to compile, by its file name in res/: npm run music title");
  const compiler = await musicCompiler();
  for (const version of await versionsOf(tune)) await compile(compiler, version);
  console.log("Run npm run build to put it in the game");
} catch (error) {
  console.error(error instanceof Error ? error.message : error);
  process.exitCode = 1;
}
