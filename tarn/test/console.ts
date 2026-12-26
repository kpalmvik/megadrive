import { writeFileSync } from "node:fs";
import { core } from "romdev-core-gpgx";
import { LibretroHost } from "romdev-core-host";
import type { buildRom } from "../build.ts";

export type Buttons = { left?: boolean; right?: boolean; up?: boolean; down?: boolean; a?: boolean; start?: boolean };
type Game = Awaited<ReturnType<typeof buildRom>>;
type VideoMemory = "video_ram" | "genesis_cram" | "genesis_vdp_regs";

const REGIONS = 0x1f0;

// The emulator picks a console from the regions the cartridge says it's made for.
function inEurope(rom: Buffer) {
  const copy = Buffer.from(rom);
  copy.write("E  ", REGIONS, "latin1");
  return copy;
}

export class Console {
  readonly host: LibretroHost;
  private readonly addresses = new Map<string, number>();
  private readonly symbols: string;

  private constructor(host: LibretroHost, symbols: string) {
    this.host = host;
    this.symbols = symbols;
  }

  static async switchOn({ rom, symbols }: Game, { european = false } = {}) {
    if (european) rom = inEurope(rom);
    const host = new LibretroHost({ log() {} });
    await host.loadCore(core.jsPath, core.wasmPath);
    await host.loadMedia({ platform: "genesis", bytes: rom, name: "tarn.md" });
    return new Console(host, symbols);
  }

  play(frames: number, buttons: Buttons = {}) {
    this.host.setInput({ ports: [buttons] });
    this.host.stepFrames(frames);
  }

  u16(variable: string) {
    return this.read(variable, 2).readUInt16BE();
  }

  videoMemory(region: VideoMemory, offset: number, bytes: number) {
    return Buffer.from(this.host.readMemory(region, offset, bytes));
  }

  picture(): { width: number; height: number; rgba: Uint8Array } {
    return this.host.screenshotRgba();
  }

  takeSound(): Int16Array[] {
    return this.host.state.audioRing.splice(0).map((part: Int16Array) => part.slice());
  }

  get soundRate(): number {
    return this.host.status.audioSampleRate;
  }

  screenshot(file: string) {
    writeFileSync(file, Buffer.from(this.host.screenshot().pngBase64, "base64"));
  }

  private read(variable: string, bytes: number) {
    return Buffer.from(this.host.readMemory("system_ram", this.address(variable) & 0xffff, bytes));
  }

  address(name: string) {
    let address = this.addresses.get(name);
    if (address === undefined) {
      const line = this.symbols.match(new RegExp(`0x0*([0-9a-f]+)\\s+${name}\\s*\\n`));
      if (!line) throw new Error(`There is nothing called ${name} in the ROM`);
      address = Number.parseInt(line[1], 16);
      this.addresses.set(name, address);
    }
    return address;
  }
}
