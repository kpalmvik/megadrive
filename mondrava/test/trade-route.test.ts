import { expect, test } from "vitest";
import { buildRom } from "../build.ts";
import { Console } from "./console.ts";
import { catchingNothing, startingWithFlight } from "./play.ts";
import { type Rock, rocksInField } from "./pilot.ts";

const LANE_WIDTH = 64;
const VEHICLE_WIDTH = 16;
const MINUTE = 3600;

async function watch(flight: number) {
  const game = await Console.switchOn(await buildRom((source) => catchingNothing(startingWithFlight(flight)(source))));
  game.leaveTitleScreen(102);
  const seen: Rock[][] = [];
  for (let frame = 0; frame < MINUTE; frame += 4) {
    game.play(4);
    if (game.u32("probeFrame") > 0) seen.push(rocksInField(game).filter(({ isSplinter }) => !isSplinter));
  }
  return seen;
}

const [COURIER, TUG, CONTAINER] = [4, 5, 6];
const keepsToItsLane = ({ kind }: Rock) => kind !== COURIER;
const isFreight = ({ kind }: Rock) => kind === TUG || kind === CONTAINER;
const left = ({ x }: Rock) => x - 4;
const lane = (vehicle: Rock) => Math.floor(left(vehicle) / LANE_WIDTH);
const isInsideItsLane = (vehicle: Rock) => lane(vehicle) === Math.floor((left(vehicle) + VEHICLE_WIDTH - 1) / LANE_WIDTH);

test.each([3, 4])("traffic keeps to its lanes on level %i, except for couriers", async (flight) => {
  const vehicles = (await watch(flight)).flat();
  const inLanes = vehicles.filter(keepsToItsLane);
  expect(inLanes.filter(({ speedX }) => speedX !== 0)).toEqual([]);
  expect(inLanes.filter((vehicle) => !isInsideItsLane(vehicle))).toEqual([]);
  expect(new Set(inLanes.map(lane)).size).toBeGreaterThanOrEqual(4);
  expect(inLanes.length).toBeGreaterThan(vehicles.length / 2);
  expect(inLanes.length).toBeLessThan(vehicles.length);
});

test("oncoming traffic on the left is twice as fast as the freight on the right", async () => {
  const inLanes = (await watch(3)).flat().filter(keepsToItsLane);
  const speeds = (lanes: number[]) => inLanes.filter((vehicle) => lanes.includes(lane(vehicle))).map(({ speedY }) => speedY);
  expect(Math.min(...speeds([0, 1]))).toBeGreaterThanOrEqual(2 * Math.max(...speeds([3, 4])));
});

test("freight comes in convoys, with no room to slip through", async () => {
  const pictures = await watch(3);
  const isCoupled = (vehicle: Rock, field: Rock[]) => field.some((other) => other.x === vehicle.x && other.y === vehicle.y + VEHICLE_WIDTH);
  const longest = Math.max(...pictures.map((field) => field.filter((vehicle) => isFreight(vehicle) && isCoupled(vehicle, field)).length));
  expect(longest).toBeGreaterThanOrEqual(2);
});

const isOvertaking = ({ speedY }: Rock) => speedY < 0;
const BOTTOM = 224;
const LIGHTS_FRAMES = 60;
const AWAY_FROM_THE_MIDDLE_LANE = { left: true };
const FRAMES_UNTIL_DRAWN = 1;
const SCREEN_WIDTH = 320;
const brightness = (game: Console, x: number, y: number) => game.pixels()[(y * SCREEN_WIDTH + x) * 4];

test("overtakers come from behind in the middle lane, after their lights have shown for a second", async () => {
  const game = await Console.switchOn(await buildRom((source) => catchingNothing(startingWithFlight(3)(source))));
  game.leaveTitleScreen(102);
  const framesWithLights: number[] = [];
  const waiting = new Map<number, number>();
  for (let frame = 0; frame < MINUTE; frame++) {
    game.play(1, AWAY_FROM_THE_MIDDLE_LANE);
    if (game.u32("probeFrame") === 0) continue;
    const field = rocksInField(game);
    for (const vehicle of field.filter(isOvertaking)) {
      expect(lane(vehicle)).toBe(2);
      const top = vehicle.y - 4;
      if (top >= BOTTOM) {
        waiting.set(vehicle.slot, (waiting.get(vehicle.slot) ?? 0) + 1);
        const isCovered = field.some((other) => other.slot !== vehicle.slot && other.y > BOTTOM - 40 && Math.abs(other.x - vehicle.x) < 20);
        if (waiting.get(vehicle.slot)! > FRAMES_UNTIL_DRAWN && !isCovered) expect(brightness(game, vehicle.x, BOTTOM - 3)).toBeGreaterThan(200);
      } else if (waiting.has(vehicle.slot)) {
        framesWithLights.push(waiting.get(vehicle.slot)!);
        waiting.delete(vehicle.slot);
      }
    }
  }
  expect(framesWithLights.length).toBeGreaterThan(5);
  expect(Math.min(...framesWithLights)).toBeGreaterThanOrEqual(LIGHTS_FRAMES);
});
