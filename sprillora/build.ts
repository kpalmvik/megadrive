import { execFileSync } from "node:child_process";
import { createHash } from "node:crypto";
import { existsSync } from "node:fs";
import { mkdir, readFile, writeFile } from "node:fs/promises";
import { fileURLToPath } from "node:url";
import { buildGenesisC, finalizeGenesisRom } from "romdev-toolchain-m68k-gcc";

const EMULATOR_URL =
  "https://cdn.jsdelivr.net/gh/arianrhodsandlot/retroarch-emscripten-build@1.22.2/retroarch/genesis_plus_gx_libretro.zip";
const EMULATOR_SHA256 = "7bd0f36eef6f61e63541a0f51c3ccecb8a7139235d9c3734739acd9c4249b3c8";
const SAMPLE_RATE = 13300;
const TITLE = "SPRILLORA";

const path = (relative: string) => fileURLToPath(new URL(relative, import.meta.url));

function wavToC(wav: Buffer, name: string) {
  const format = {
    codec: wav.readUInt16LE(20),
    channels: wav.readUInt16LE(22),
    rate: wav.readUInt32LE(24),
    bits: wav.readUInt16LE(34),
  };
  const isPlainWav = wav.toString("latin1", 0, 4) === "RIFF" && wav.toString("latin1", 36, 40) === "data";
  if (!isPlainWav || format.codec !== 1 || format.channels !== 1 || format.rate !== SAMPLE_RATE || format.bits !== 16)
    throw new Error(`${name}: expected a 16-bit mono ${SAMPLE_RATE} Hz WAV, got ${JSON.stringify(format)}`);

  const pcm = wav.subarray(44, 44 + wav.readUInt32LE(40));
  const samples = Array.from({ length: pcm.length / 2 }, (_, i) => pcm.readInt8(i * 2 + 1));
  // The Z80 sound driver addresses samples in 256-byte blocks.
  while (samples.length % 256) samples.push(0);
  return `const s8 ${name}[${samples.length}] __attribute__((aligned(256))) = {${samples}};\n`;
}

async function resourcesHeader() {
  const lines = (await readFile(path("res/resources.res"), "utf8")).split("\n").filter((line) => line.trim());
  const declarations = lines.map(async (line) => {
    const [, type, name, file] = line.match(/^(\w+)\s+(\w+)\s+"([^"]+)"/) ?? [];
    if (type === "WAV") return wavToC(await readFile(path(`res/${file}`)), name);
    throw new Error(`resources.res: this build only supports WAV, got: ${line}`);
  });
  return `#include <genesis.h>\n${(await Promise.all(declarations)).join("\n")}`;
}

// SGDK's prebuilt header calls every ROM "SAMPLE PROGRAM". The checksum doesn't cover the header.
function withTitle(rom: Buffer) {
  const [domesticName, overseasName, nameLength] = [0x120, 0x150, 48];
  rom.write(TITLE.padEnd(nameLength), domesticName, "latin1");
  rom.write(TITLE.padEnd(nameLength), overseasName, "latin1");
  return rom;
}

export async function buildRom(change = (source: string) => source) {
  const header = await resourcesHeader();
  await writeFile(path("resources.h"), header);
  const result = await buildGenesisC({
    sources: { "main.c": change(await readFile(path("main.c"), "utf8")) },
    headers: {
      "resources.h": header,
      "art.h": await readFile(path("art.h"), "utf8"),
      "show.h": await readFile(path("show.h"), "utf8"),
    },
  });
  if (!result.ok || !result.binary) {
    const errors = result.log.split("\n\nAnalyzing compilation unit")[0];
    throw new Error(`Compiling failed (${result.stage}):\n${errors}`);
  }
  const warnings = result.log.split("\n").filter((line: string) => /(main\.c|show\.h|art\.h):\d+.*warning/.test(line));
  if (warnings.length) console.warn(warnings.join("\n"));
  return { rom: withTitle(Buffer.from(finalizeGenesisRom(result.binary))), symbols: result.symbols as string };
}

async function emulatorCore() {
  const cached = path(`node_modules/.cache/sprillora/${EMULATOR_SHA256}.zip`);
  if (!existsSync(cached)) {
    const response = await fetch(EMULATOR_URL);
    if (!response.ok) throw new Error(`Downloading the emulator failed: HTTP ${response.status}`);
    const zip = Buffer.from(await response.arrayBuffer());
    const sha256 = createHash("sha256").update(zip).digest("hex");
    if (sha256 !== EMULATOR_SHA256) throw new Error(`The emulator download has the wrong checksum: ${sha256}`);
    await mkdir(path("node_modules/.cache/sprillora"), { recursive: true });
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
    const { rom } = await buildRom();
    const page = await renderPage(rom);
    await writeFile(path("sprillora.bin"), rom);
    await writeFile(path("sprillora.html"), page);
    console.log(`Built sprillora.bin (${rom.length / 1024} KB) and sprillora.html`);
  } catch (error) {
    console.error(error instanceof Error ? error.message : error);
    process.exitCode = 1;
  }
}
