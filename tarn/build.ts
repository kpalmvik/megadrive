import { execFileSync } from "node:child_process";
import { createHash } from "node:crypto";
import { existsSync } from "node:fs";
import { mkdir, readFile, writeFile } from "node:fs/promises";
import { fileURLToPath } from "node:url";
import { buildGenesisC, finalizeGenesisRom } from "romdev-toolchain-m68k-gcc";

const EMULATOR_URL =
  "https://cdn.jsdelivr.net/gh/arianrhodsandlot/retroarch-emscripten-build@1.22.2/retroarch/genesis_plus_gx_libretro.zip";
const EMULATOR_SHA256 = "7bd0f36eef6f61e63541a0f51c3ccecb8a7139235d9c3734739acd9c4249b3c8";
const TITLE = "TARN";

const path = (relative: string) => fileURLToPath(new URL(relative, import.meta.url));

// SGDK's prebuilt header calls every ROM "SAMPLE PROGRAM". The checksum doesn't cover the header.
function withTitle(rom: Buffer) {
  const [domesticName, overseasName, nameLength] = [0x120, 0x150, 48];
  rom.write(TITLE.padEnd(nameLength), domesticName, "latin1");
  rom.write(TITLE.padEnd(nameLength), overseasName, "latin1");
  return rom;
}

export async function buildRom(change = (source: string) => source) {
  const result = await buildGenesisC({
    sources: { "main.c": change(await readFile(path("main.c"), "utf8")) },
    headers: { "art.h": await readFile(path("art.h"), "utf8") },
  });
  if (!result.ok || !result.binary) {
    const errors = result.log.split("Analyzing compilation unit")[0];
    throw new Error(`Compiling failed (${result.stage}):\n${errors}`);
  }
  const warnings = result.log.split("\n").filter((line: string) => /(main\.c|art\.h):\d+.*warning/.test(line));
  if (warnings.length) console.warn(warnings.join("\n"));
  return { rom: withTitle(Buffer.from(finalizeGenesisRom(result.binary))), symbols: result.symbols as string };
}

async function emulatorCore() {
  const cached = path(`node_modules/.cache/tarn/${EMULATOR_SHA256}.zip`);
  if (!existsSync(cached)) {
    const response = await fetch(EMULATOR_URL);
    if (!response.ok) throw new Error(`Downloading the emulator failed: HTTP ${response.status}`);
    const zip = Buffer.from(await response.arrayBuffer());
    const sha256 = createHash("sha256").update(zip).digest("hex");
    if (sha256 !== EMULATOR_SHA256) throw new Error(`The emulator download has the wrong checksum: ${sha256}`);
    await mkdir(path("node_modules/.cache/tarn"), { recursive: true });
    await writeFile(cached, zip);
  }
  const extract = (file: string) => execFileSync("unzip", ["-p", cached, file], { maxBuffer: 32 * 1024 * 1024 });
  return { js: extract("genesis_plus_gx_libretro.js"), wasm: extract("genesis_plus_gx_libretro.wasm") };
}

export async function renderPage(rom: Buffer) {
  const core = await emulatorCore();
  const nostalgist = await readFile(path("node_modules/nostalgist/dist/nostalgist.umd.js"), "utf8");
  const values: Record<string, string> = {
    nostalgist: nostalgist.replaceAll("</script", "<\\/script"),
    coreJs: core.js.toString("base64"),
    coreWasm: core.wasm.toString("base64"),
    rom: rom.toString("base64"),
  };
  const template = await readFile(path("page.html"), "utf8");
  return template.replace(/\{\{(nostalgist|coreJs|coreWasm|rom)\}\}/g, (_, key) => values[key]);
}

if (import.meta.main) {
  try {
    // For trying other timings: `npm run build 2` makes the water start to clear after two seconds.
    const [blindSeconds] = process.argv.slice(2);
    const { rom } = await buildRom((source) =>
      blindSeconds ? source.replace(/#define BLIND_SECONDS .+/, `#define BLIND_SECONDS ${Number(blindSeconds)}`) : source,
    );
    const page = await renderPage(rom);
    await writeFile(path("tarn.bin"), rom);
    await writeFile(path("tarn.html"), page);
    console.log(`Built tarn.bin (${rom.length / 1024} KB) and tarn.html`);
  } catch (error) {
    console.error(error instanceof Error ? error.message : error);
    process.exitCode = 1;
  }
}
