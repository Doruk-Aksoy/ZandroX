# Sub-tic frame durations

A DECORATE frame can last a fraction of a tic: `TNT1 A 0.5`, or `TNT1 A fua_Seconds(0.1)` in seconds. The game stays at 35 tics a
second; each actor and weapon layer keeps a carry, how far its last frame ran into the time of the next, so a chain of frames
keeps its exact time. A frame whose time is already spent when it is entered is passed through in the same tic, as a 0-tic frame
is, and its code pointer runs. A frame with whole tics and no carry takes the old path, so mods that do not use the feature run
exactly as before.

- `computation/subtic_compute.*`: the timing formula (`ComputeFrameTics`), parsing (`ComputeDurationFromTics`,
  `ComputeDurationFromSeconds`), Fast and Slow on a fractional frame, and the weapon ready window's masks.
- `subtic.*`: the glue. An actor's carry lives in a table keyed by the actor, flagged by `OF_FuaSubTicCarry`, so the actor grows
  by nothing. A weapon layer's carry is `pspdef_t::ticCarry`.

A code pointer that jumps (A_Jump, A_ReFire) leaves its frame at once, so the next frame starts where the jumping one started:
a frame's carry is kept only once its code pointer ran without jumping.

Phases: each weapon layer keeps the phase of the last known label it entered (Ready, Fire, AltFire, Hold, AltHold, Select, ...,
a dotted label taking its first part), carried into frames no known label names. A layer started by another layer's code
pointer, such as a Fire's flash, takes that layer's phase. `sv_fua_weaponanimspeed` (server, 0.05 to 20, default 1) speeds up
every weapon's Fire, AltFire, Hold and AltHold frames: 2 halves their time. `computation/phase_compute.*` holds the label
lookup; the table of each class's labelled frames is made at first use and kept on `FActorInfo::FuaPhases`.

Minimum runs: a speed factor never makes a run shorter than its minimum, so a weapon is never fired more than once a tic by a
speed alone. A run is a phase's frames from the frame its label points at up to the next labelled frame, the chain's end, a
forever frame or 256 frames (`ComputeRunLength`, kept with the phase table). The minimum is one tic, or what the class or an
ancestor sets with `fua_MinAnimTics "Fire", 4` (a phase, or `"*"` for every phase; a phase's own line beats `"*"`). It only
holds a factor back (`ComputeMinTicsFactor`), never past 1, so a run its author wrote shorter than the minimum keeps its time.

Rules: durations are 16.16 fixed point, rounded to 1/65536 tic. A positive frame lasts at least 1/64 tic, so a loop of tiny
frames runs at most 64 times a tic. `-1` is forever; other negative durations are load errors. DEHACKED stays whole tics.

The ready window: a weapon frame that was authored to rest but was passed through puts its `A_WeaponReady` flags into
`player_t::fua_tickReadyBits`, which the fire, switch and button checks see for that tic only. A jump in the same tic no longer
erases them, and a busy frame that follows does not keep them.

Hooks:
- `info.h`: `FState::TicFrac`, `FActorInfo::FuaPhases` and `FActorInfo::FuaMinAnimTics`.
- `thingdef/thingdef_properties.cpp`: `fua_MinAnimTics`.
- `thingdef/thingdef_states.cpp`: decimal durations and `fua_Seconds(...)`.
- `d_dehacked.cpp`: a DEHACKED `Duration` clears the fraction.
- `p_mobj.cpp`: `AActor::SetState`, the spawn frame in `P_SpawnMobj`, `AActor::Destroy` and `AActor::Serialize` (from save 4580).
- `p_pspr.cpp`: `P_SetPsprite` (carry, phase, factor), `P_MovePsprites` (the ready window) and the layer's save (from 4580).
- `p_pspr.h`: `pspdef_t::ticCarry`, `pspdef_t::phase` and `pspdef_t::runLength`.
- `dobjtype.cpp`, `p_states.cpp`: the phase table is freed with its class, and when the class's labels are made again.
- `d_player.h`, `p_user.cpp`: the ready window's player fields.
- `dobject.h`: `OF_FuaSubTicCarry`, a runtime bit that is neither saved nor sent.

Scenarios: `tools/fuactl/scenarios/subtictiming.mjs` (exact frame counts) and `subticweapon.mjs` (shots at four speeds, the minimum runs and an author's half-tic loop).
