// [Doruk-Aksoy] UZDoom's vanilla light mode (r_lightmode 2) and banded software light (r_bandedswlight) on a long hall's walls, flats and a row of columns, under radial and linear fog, and a map whose MAPINFO asks for light mode 8, which leaves the choice to the player: exit 0 when ours lights each as UZDoom does.
//
// usage:  node scenarios/vanillalight.mjs [port]
import { UdmfMap, wad, mapLumps } from "../src/udmf.mjs";
import { runScenarioIfMain, compareUnderSettings } from "../src/template.mjs";
import { THING } from "../src/doomnums.mjs";

const flats = { heightfloor: 0, heightceiling: 192, texturefloor: "FLOOR4_8", textureceiling: "CEIL3_5" };

// [Doruk-Aksoy] A 512-wide hall 3072 deep, its far half a dimmer sector, so the ramp runs over distance and over two light levels, with columns down its middle.
export function buildHall() {
  const m = new UdmfMap();
  const hall = m.room(0, 0, 512, 3072, { ...flats, lightlevel: 176 }, () => ({ side: { texturemiddle: "STARTAN2" } }));
  m.block(0, 1536, 512, 3072, { ...flats, lightlevel: 112 }, hall, () => ({}), () => ({}));
  for (const y of [512, 1024, 1536, 2048, 2560]) m.thing({ x: 256, y, angle: 90, type: THING.Column });
  m.thing({ x: 256, y: 64, angle: 90, type: 1 });
  return m;
}

// [Doruk-Aksoy] MAP02 is MAP01 under a MAPINFO lightmode 8, which UZDoom takes as not set.
export const MAPINFO = "map MAP02 \"Hall\"\n{\n\tlightmode = 8\n}\n";

export function buildVanillaLightWad() {
  const hall = buildHall();
  return wad([...mapLumps("MAP01", hall), ...mapLumps("MAP02", hall), { name: "MAPINFO", data: MAPINFO }]);
}

// [Doruk-Aksoy] Down the hall, the walls seen edge-on and the columns at every distance; and across it from a corner, the walls more nearly face-on.
export const VANTAGES = [
  { name: "down", at: { x: 256, y: 64, z: 0, angle: 90, pitch: 0 } },
  { name: "across", at: { x: 32, y: 700, z: 0, angle: 45, pitch: 0 } },
];

// [Doruk-Aksoy] Judged per pixel, since banding off reads 0.56 against on, and ours reads 0.02 against UZDoom.
const VIEW = { box: [0, 0.02, 1, 0.98], block: 1, ceiling: 0.25 };
export const BOXES = { MAP01: { view: VIEW }, MAP02: { view: VIEW } };

// [Doruk-Aksoy] Each setting both sides take once the level is up.
export const SETTINGS = [
  { name: "vanilla", commands: ["r_lightmode 2"] },
  { name: "vanilla banded", commands: ["r_lightmode 2", "r_bandedswlight 1"] },
  { name: "software banded", commands: ["r_bandedswlight 1"] },
  { name: "vanilla linear", commands: ["r_lightmode 2", "r_fogmode 1"] },
];

// [Doruk-Aksoy] Nothing in the hall moves, so neither side is pinned to the other's tic.
export const compareEachSetting = compareUnderSettings(SETTINGS);

runScenarioIfMain(import.meta.url, () => ({ name: "vanillalight", wad: buildVanillaLightWad(), maps: ["MAP01", "MAP02"], vantages: VANTAGES, boxes: BOXES }),
  compareEachSetting);
