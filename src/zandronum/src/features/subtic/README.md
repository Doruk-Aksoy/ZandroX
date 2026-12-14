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

Rules: durations are 16.16 fixed point, rounded to 1/65536 tic. A positive frame lasts at least 1/64 tic, so a loop of tiny
frames runs at most 64 times a tic. `-1` is forever; other negative durations are load errors. DEHACKED stays whole tics.

The ready window: a weapon frame that was authored to rest but was passed through puts its `A_WeaponReady` flags into
`player_t::fua_tickReadyBits`, which the fire, switch and button checks see for that tic only. A jump in the same tic no longer
erases them, and a busy frame that follows does not keep them.

Hooks:
- `info.h`: `FState::TicFrac`.
- `thingdef/thingdef_states.cpp`: decimal durations and `fua_Seconds(...)`.
- `d_dehacked.cpp`: a DEHACKED `Duration` clears the fraction.
- `p_mobj.cpp`: `AActor::SetState`, the spawn frame in `P_SpawnMobj`, `AActor::Destroy` and `AActor::Serialize` (from save 4580).
- `p_pspr.cpp`: `P_SetPsprite`, `P_MovePsprites` (the ready window) and the layer's save (from 4580).
- `d_player.h`, `p_user.cpp`: the ready window's player fields.
- `dobject.h`: `OF_FuaSubTicCarry`, a runtime bit that is neither saved nor sent.

Scenario: `tools/fuactl/scenarios/subtictiming.mjs`.
