import { test } from "node:test";
import assert from "node:assert/strict";
import { readWad } from "../src/udmf.mjs";
import { buildVanillaLightWad, compareEachSetting, SETTINGS, MAPINFO } from "../scenarios/vanillalight.mjs";
import { THING } from "../src/doomnums.mjs";

test("MAP01 and MAP02 are the same hall of two lights with its columns, and MAPINFO asks MAP02 for light mode 8", () => {
  const lumps = readWad(buildVanillaLightWad()).map((l) => ({ name: l.name, text: l.data.toString("latin1") }));
  assert.deepEqual(lumps.map((l) => l.name), ["MAP01", "TEXTMAP", "ENDMAP", "MAP02", "TEXTMAP", "ENDMAP", "MAPINFO"]);
  assert.equal(lumps[1].text, lumps[4].text);
  assert.match(lumps[1].text, /lightlevel = 176;/);
  assert.match(lumps[1].text, /lightlevel = 112;/);
  assert.equal((lumps[1].text.match(new RegExp(`type = ${THING.Column};`, "g")) || []).length, 5);
  assert.equal(lumps[6].text, MAPINFO);
  assert.match(MAPINFO, /map MAP02[^{]*\{\s*lightmode = 8\s*\}/);
});

test("every setting runs the comparison unpinned, vanilla and banded among them", async () => {
  const asked = [];
  await compareEachSetting({ name: "vl" }, async (o) => { asked.push(o); return { lines: [], failed: 0 }; });
  assert.deepEqual(asked.map((a) => a.name), ["vl_vanilla", "vl_vanillabanded", "vl_softwarebanded", "vl_vanillalinear"]);
  assert.deepEqual(asked[1].sides.map((s) => s.commands), [["r_lightmode 2", "r_bandedswlight 1"], ["r_lightmode 2", "r_bandedswlight 1"]]);
  assert.ok(asked.every((a) => a.pinTics === false));
  assert.equal(SETTINGS.length, 4);
});
