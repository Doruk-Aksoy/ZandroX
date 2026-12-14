// [Doruk-Aksoy] sv_fua_weaponanimspeed (features/subtic): exit 0 when a test gun, fired with the button held for WINDOW tics, shoots exactly
// WINDOW / (CYCLE / speed) times at each speed, its two-frame Fire loop scaled by the speed while its Ready frames stay whole. A build without the
// feature shoots at speed 1 whatever the cvar says.
//
// usage:  node scenarios/subticweapon.mjs
import { UdmfMap, wad, mapLumps, pk3 } from "../src/udmf.mjs";
import { acsScripts, AcsScript, PCD, SCRIPT } from "../src/acs.mjs";
import { runScenarioIfMain, compareEachLaunch, MUTE } from "../src/template.mjs";
import * as cap from "../src/capture.mjs";

// [Doruk-Aksoy] Two 4-tic Fire frames and a 0-tic refire, so a held gun shoots every CYCLE tics at speed 1.
export const CYCLE = 8;
// [Doruk-Aksoy] 320 tics is a whole number of cycles at every speed below (8, 6.4, 10 and 4 tics).
export const WINDOW = 320;
export const SPEEDS = [1, 1.25, 0.8, 2];
export const shotsAt = (speed) => Math.round((WINDOW * speed) / CYCLE);
export const STRINGS = ["sw", " ", "ZxStShot"];
const S = Object.fromEntries(STRINGS.map((s, i) => [s, i]));

export const DECORATE = `actor ZxStShot : Inventory
{
\tInventory.MaxAmount 1000000
}
actor ZxStGun : Weapon
{
\tWeapon.SelectionOrder 1
\tWeapon.AmmoUse 0
\t+WEAPON.NOAUTOFIRE
\t+WEAPON.CHEATNOTWEAPON
\tstates
\t{
\tReady:
\t\tPISG A 1 A_WeaponReady
\t\tloop
\tDeselect:
\t\tPISG A 1 A_Lower
\t\tloop
\tSelect:
\t\tPISG A 1 A_Raise
\t\tloop
\tFire:
\t\tPISG B ${CYCLE / 2} A_GiveInventory("ZxStShot", 1)
\t\tPISG C ${CYCLE / 2}
\t\tPISG A 0 A_ReFire
\t\tgoto Ready
\t}
}`;

const shots = () => [PCD.BEGINPRINT, PCD.PUSHNUMBER, S.sw, PCD.PRINTSTRING, PCD.PUSHNUMBER, S[" "], PCD.PRINTSTRING,
  PCD.PUSHNUMBER, S.ZxStShot, PCD.CHECKINVENTORY, PCD.PRINTNUMBER, PCD.ENDLOG];

// [Doruk-Aksoy] Script 1, puked while the button is held: the shots so far, then again WINDOW tics later.
export const script1 = (at) => new AcsScript().emit(...shots(), PCD.DELAYDIRECT, WINDOW, ...shots(), PCD.TERMINATE).words(at);

export function buildWeaponPk3() {
  const m = new UdmfMap();
  m.room(0, 0, 512, 512, { heightfloor: 0, heightceiling: 256, texturefloor: "FLOOR4_8", textureceiling: "CEIL3_5", lightlevel: 192 },
    () => ({ side: { texturemiddle: "STARTAN2" } }));
  m.thing({ x: 256, y: 64, angle: 90, type: 1 });
  const behavior = acsScripts([{ code: script1, type: SCRIPT.CLOSED, number: 1 }], STRINGS);
  return pk3([{ name: "maps/MAP01.wad", data: wad(mapLumps("MAP01", m, { behavior })) }, { name: "decorate.txt", data: Buffer.from(DECORATE, "latin1") }]);
}

export function readShots(text) {
  return [...String(text).matchAll(/(?:^|\n)sw (\d+)/g)].map((m) => Number(m[1]));
}

export function speedFaults(speed, counts) {
  if (counts.length < 2) return [`logged ${counts.length} shot counts, not 2`];
  const got = counts[1] - counts[0], want = shotsAt(speed);
  return got === want ? [] : [`at speed ${speed} the gun shot ${got} times in ${WINDOW} tics, not ${want}`];
}

async function judgeSpeed(c, label, speed) {
  await cap.exec(c, `sv_fua_weaponanimspeed ${speed}`);
  await cap.exec(c, "give ZxStGun");
  await cap.waitTics(c, 2);
  await cap.exec(c, "use ZxStGun");
  await cap.waitTics(c, 40);
  await cap.exec(c, "+attack");
  // [Doruk-Aksoy] A few cycles first, so the reads fall in a steady refire loop.
  await cap.waitTics(c, 3 * CYCLE * 2);
  const heard = cap.listen(c);
  await cap.exec(c, "puke 1", { quietMs: 60 });
  await cap.waitTics(c, WINDOW + 10);
  heard.off();
  await cap.exec(c, "-attack");
  const faults = speedFaults(speed, readShots(heard.text()));
  return { line: faults.length ? `FAIL ${label}: ${faults.join("; ")}` : `PASS ${label}: at speed ${speed} the held gun shot ${shotsAt(speed)} times in ${WINDOW} tics`, failed: faults.length ? 1 : 0 };
}

// [Doruk-Aksoy] One launch per speed, so each starts its gun from rest.
export async function compareSpeeds(opts) {
  const lines = [];
  let failed = 0;
  for (const speed of SPEEDS) {
    const side = { name: `x${speed}`, launchCvars: { ...MUTE } };
    const r = await compareEachLaunch({ ...opts, name: `subticweapon-${speed}`, wad: buildWeaponPk3(), maps: ["MAP01"], sides: [side], judgeLaunch: (c, inst, label) => judgeSpeed(c, label, speed) });
    lines.push(...r.lines);
    failed += r.failed;
  }
  return { lines, failed };
}

runScenarioIfMain(import.meta.url, () => ({ name: "subticweapon", maps: ["MAP01"] }), compareSpeeds);
