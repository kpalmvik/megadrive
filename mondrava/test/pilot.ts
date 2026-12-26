import type { Buttons, Console } from "./console.ts";

const FRAMES_AHEAD = 72;
const FRAMES_PER_DECISION = 4;
const SHIP_SPEED = 2;
const FALL_SPEED = 2;
export const LEFTMOST_X = 4;
export const RIGHTMOST_X = 308;
const LINK_LENGTH = 11;
const ENGINE_PUSH = 0.086;
const STIFFNESS = 1 / 4;
const DRAG = 2 / 128;
const ROCK_REACH = 11;
const SPLINTER_REACH = 7;
export const ROCK_COUNT = 16;
const TOWED_MAX = 8;
const TOWED_PARCEL_BYTES = 20;
export const ROCK_BYTES = 16;
const FIX32 = 1024;
const FIX16 = 64;
const GATE_HEIGHT = 24;
const GATE_BYTES = 10;
const SUBPIXELS = 256;
const THING_WIDTH = 8;

type Thing = { x: number; y: number };
type Towed = Thing & { speedX: number; speedY: number };
export type Rock = Thing & { slot: number; isSplinter: boolean; speedX: number; speedY: number };
type Gate = { y: number; openingX: number; openingWidth: number; slideSpeed: number };
type Situation = { ship: Thing; rope: Towed[]; rocks: Rock[]; gate?: Gate };

export function gateOnScreen(game: Console): Gate | undefined {
  const gate = game.behindPointer("probeGate", GATE_BYTES);
  if (gate.readUInt8(8) === 0) return undefined;
  return {
    y: gate.readInt16BE(0),
    openingX: gate.readInt16BE(2),
    openingWidth: gate.readInt16BE(4),
    slideSpeed: gate.readInt16BE(6) / SUBPIXELS,
  };
}

export function rocksInField(game: Console): Rock[] {
  const rocks = game.behindPointer("probeRocks", ROCK_COUNT * ROCK_BYTES);
  return Array.from({ length: ROCK_COUNT }, (_, slot) => ({ slot, at: slot * ROCK_BYTES }))
    .filter(({ at }) => rocks.readUInt8(at + 6) === 0 && rocks.readInt16BE(at + 2) < 224)
    .map(({ slot, at }) => ({
      slot,
      isSplinter: rocks.readUInt8(at + 7) === 1,
      x: rocks.readInt16BE(at) + 4,
      y: rocks.readInt16BE(at + 2) + 4,
      speedX: rocks.readInt16BE(at + 12) / FIX16,
      speedY: rocks.readInt16BE(at + 14) / FIX16,
    }));
}

function look(game: Console): Situation {
  const rope = game.behindPointer("probeRope", TOWED_MAX * TOWED_PARCEL_BYTES);
  const fix32 = (offset: number) => rope.readInt32BE(offset) / FIX32;
  return {
    ship: { x: game.s16("probePlayerX"), y: game.s16("probePlayerY") },
    rope: Array.from({ length: game.u16("probeTowedCount") }, (_, i) => i * TOWED_PARCEL_BYTES).map((at) => ({
      x: fix32(at),
      y: fix32(at + 4),
      speedX: fix32(at + 8),
      speedY: fix32(at + 12),
    })),
    rocks: rocksInField(game),
    gate: gateOnScreen(game),
  };
}

// The same physics as in main.c.
function swing(rope: Towed[], ship: Thing, shipSpeedX: number) {
  let above = { speedX: shipSpeedX, speedY: 0 };
  let neighbour: Towed | undefined;
  for (const parcel of rope) {
    const gainX = (above.speedX - parcel.speedX) * STIFFNESS;
    const gainY = (above.speedY - parcel.speedY) * STIFFNESS;
    above = { speedX: parcel.speedX, speedY: parcel.speedY };
    parcel.speedX += gainX;
    parcel.speedY += gainY;
    if (neighbour) {
      neighbour.speedX -= gainX;
      neighbour.speedY -= gainY;
    }
    neighbour = parcel;
  }
  let hook = ship;
  neighbour = undefined;
  for (const parcel of rope) {
    parcel.speedX -= parcel.speedX * DRAG;
    parcel.speedY += ENGINE_PUSH - parcel.speedY * DRAG;
    parcel.x += parcel.speedX;
    parcel.y += parcel.speedY;
    const [linkX, linkY] = [parcel.x - hook.x, parcel.y - hook.y];
    const length = Math.hypot(linkX, linkY);
    if (length > LINK_LENGTH) {
      const share = 1 - LINK_LENGTH / length;
      parcel.x -= linkX * share;
      parcel.y -= linkY * share;
      parcel.speedX -= linkX * share;
      parcel.speedY -= linkY * share;
      if (neighbour) {
        neighbour.speedX += linkX * share;
        neighbour.speedY += linkY * share;
      }
    }
    hook = neighbour = parcel;
  }
}

const clamp = (value: number, low: number, high: number) => Math.min(high, Math.max(low, value));

const danger = (thing: Thing, rock: Thing, margin: number, reach: number) => {
  const distance = Math.hypot(thing.x - rock.x, thing.y - rock.y);
  if (distance < reach) return 1000;
  return distance < reach + margin ? reach + margin - distance : 0;
};

function dangerOfGate(thing: Thing, gate: Gate, frame: number) {
  const y = gate.y + frame * FALL_SPEED;
  if (thing.y + THING_WIDTH < y || thing.y > y + GATE_HEIGHT) return 0;
  const openingX = gate.openingX + frame * gate.slideSpeed;
  const room = Math.min(thing.x - openingX, openingX + gate.openingWidth - THING_WIDTH - thing.x);
  if (room < 0) return 1000 - room;
  return Math.max(0, 4 - room);
}

function costOfFlyingTo(x: number, situation: Situation, protectsRope: boolean) {
  const ship = { ...situation.ship };
  const rope = situation.rope.map((parcel) => ({ ...parcel }));
  let cost = 0;
  for (let frame = 1; frame <= FRAMES_AHEAD; frame++) {
    const shipSpeedX = clamp(x - ship.x, -SHIP_SPEED, SHIP_SPEED);
    ship.x += shipSpeedX;
    swing(rope, ship, shipSpeedX);
    if (situation.gate) {
      cost += dangerOfGate(ship, situation.gate, frame);
      if (protectsRope) for (const parcel of rope) cost += dangerOfGate(parcel, situation.gate, frame);
    }
    for (const rock of situation.rocks) {
      const fallen = { x: rock.x + frame * rock.speedX, y: rock.y + frame * rock.speedY };
      if (fallen.y < ship.y - 24 || fallen.y > ship.y + 110) continue;
      const reach = rock.isSplinter ? SPLINTER_REACH : ROCK_REACH;
      cost += danger(ship, fallen, 4, reach);
      if (protectsRope) for (const parcel of rope) cost += danger(parcel, fallen, 4, reach);
    }
  }
  return cost;
}

export class Pilot {
  private goal = 152;
  private framesUntilDecision = 0;
  private readonly game: Console;
  private readonly protectsRope: boolean;

  constructor(game: Console, { protectsRope }: { protectsRope: boolean }) {
    this.game = game;
    this.protectsRope = protectsRope;
  }

  fly(towards: number) {
    if (this.framesUntilDecision-- <= 0) {
      this.framesUntilDecision = FRAMES_PER_DECISION - 1;
      this.goal = this.decide(towards);
    }
    this.game.play(1, this.steer());
  }

  private steer(): Buttons {
    const x = this.game.s16("probePlayerX");
    return { left: this.goal < x - 1, right: this.goal > x + 1 };
  }

  private decide(towards: number) {
    const situation = look(this.game);
    const { x } = situation.ship;
    const goals = [towards, x, ...[8, 16, 32, 56, 88, 128].flatMap((step) => [x - step, x + step])];
    const costs = goals
      .map((goal) => clamp(goal, LEFTMOST_X, RIGHTMOST_X))
      .map((goal) => ({
        goal,
        cost: costOfFlyingTo(goal, situation, this.protectsRope) + Math.abs(goal - towards) / 10,
      }));
    return costs.reduce((best, next) => (next.cost < best.cost ? next : best)).goal;
  }
}
