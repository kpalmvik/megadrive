import { writeFileSync } from "node:fs";
import { core } from "romdev-core-gpgx";
import { LibretroHost } from "romdev-core-host";
import { buildRom } from "../build.ts";

export type Buttons = { left?: boolean; right?: boolean; start?: boolean; a?: boolean; b?: boolean; c?: boolean };
type Game = Awaited<ReturnType<typeof buildRom>>;

export class Console {
  private readonly addresses = new Map<string, number>();
  private readonly host: LibretroHost;
  private readonly symbols: string;

  private constructor(host: LibretroHost, symbols: string) {
    this.host = host;
    this.symbols = symbols;
  }

  static async switchOn({ rom, symbols }: Game) {
    const host = new LibretroHost({ log() {} });
    await host.loadCore(core.jsPath, core.wasmPath);
    await host.loadMedia({ platform: "genesis", bytes: rom, name: "game.md" });
    return new Console(host, symbols);
  }

  play(frames: number, buttons: Buttons = {}) {
    const { a, b, c, ...others } = buttons;
    this.host.setInput({ ports: [{ ...others, y: a, b, a: c }] });
    this.host.stepFrames(frames);
  }

  leaveTitleScreen(framesOnTitleScreen = 100) {
    this.play(framesOnTitleScreen);
    this.play(2, { start: true });
  }

  u16(variable: string) {
    return this.read(variable, 2).readUInt16BE();
  }

  s16(variable: string) {
    return this.read(variable, 2).readInt16BE();
  }

  u32(variable: string) {
    return this.read(variable, 4).readUInt32BE();
  }

  behindPointer(variable: string, bytes: number) {
    return Buffer.from(this.host.readMemory("system_ram", this.u32(variable) & 0xffff, bytes));
  }

  saveState(): Uint8Array {
    return this.host.serializeState();
  }

  loadState(state: Uint8Array) {
    this.host.unserializeState(state);
  }

  pixels(): Uint8Array {
    return this.host.screenshotRgba().rgba;
  }

  screenshot(file: string) {
    writeFileSync(file, Buffer.from(this.host.screenshot().pngBase64, "base64"));
  }

  private read(variable: string, bytes: number) {
    return Buffer.from(this.host.readMemory("system_ram", this.address(variable) & 0xffff, bytes));
  }

  private address(variable: string) {
    let address = this.addresses.get(variable);
    if (address === undefined) {
      const line = this.symbols.match(new RegExp(`0x0*([0-9a-f]+)\\s+${variable}\\s*\\n`));
      if (!line) throw new Error(`There is no variable called ${variable} in the ROM`);
      address = Number.parseInt(line[1], 16);
      this.addresses.set(variable, address);
    }
    return address;
  }
}
