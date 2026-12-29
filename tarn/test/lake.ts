import { readFileSync } from "node:fs";

const art = readFileSync(new URL("../art.h", import.meta.url), "utf8");
const constant = (name: string) => Number(art.match(new RegExp(`#define ${name} (\\d+)`))?.[1]);

const FROM_THE_SHORE = 42;

/** The first of the lilies that close when you come by. */
export const LAST_LILIES = Number(art.match(/lastLilies\[\]\[2\] = \{\{(\d+)/)?.[1]);

/** Where the boat lies when it has come home. */
export const MOORING = constant("SHORE_AT_HOME") - FROM_THE_SHORE;
