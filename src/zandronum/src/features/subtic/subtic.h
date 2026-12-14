// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Doruk-Aksoy
//
// [Doruk-Aksoy] Sub-tic frame durations' engine glue: each actor's carry, kept off the actor, and each weapon layer's.

#ifndef ZX_SUBTIC_H
#define ZX_SUBTIC_H

#include "features/subtic/computation/subtic_compute.h"
#include "features/subtic/computation/phase_compute.h"

#include <cstdint>

class AActor;
class FArchive;
struct FActorInfo;
struct FState;
struct pspdef_t;
class player_t;

namespace zx { namespace subtic {

// [Doruk-Aksoy] Whether entering state needs the sub-tic path for this actor: a fractional frame, or a carry it still holds.
bool ActorNeedsSubTic(const AActor *actor, const FState *state);

// [Doruk-Aksoy] The tics actor rests in state, rolled to rolledTics, after Fast, Slow and its carry, and the carry to keep once its code pointer did not jump.
FrameTics EnterActorFrame(const AActor *actor, const FState *state, int rolledTics);

// [Doruk-Aksoy] Keeps the actor's carry, after the frame's code pointer ran without jumping.
void SetActorCarry(AActor *actor, int carry);

// [Doruk-Aksoy] The tics a weapon layer rests in state, rolled to rolledTics, under factor and after its carry, and the carry to keep once its code pointer did not jump.
FrameTics EnterLayerFrame(const pspdef_t *psp, const FState *state, int rolledTics, int32_t factor);

// [Doruk-Aksoy] Sets a weapon layer's phase and run length on entering state: a new chain started by another layer's code pointer takes that layer's, then a known label's.
void EnterLayerPhase(const player_t *player, pspdef_t *psp, int position, const FState *state, bool chainStart, int startedBy);

// [Doruk-Aksoy] The speed factor of a weapon layer: sv_fua_weaponanimspeed while firing, held so the run lasts its class's fua_MinAnimTics, else 1.
int32_t LayerFactor(const player_t *player, const pspdef_t *psp);

// [Doruk-Aksoy] fua_MinAnimTics: adds a class's minimum run for a phase name or "*"; false for an unknown phase or a negative time.
bool AddMinAnimTics(FActorInfo *info, const char *phaseName, double tics);

// [Doruk-Aksoy] Frees the class's phase table, as its labels change.
void FreePhases(FActorInfo *info);

// [Doruk-Aksoy] Frees everything the feature keeps on the class, as the class goes.
void FreeClass(FActorInfo *info);

// [Doruk-Aksoy] The actor's carry in 1/65536 tic, 0 for none.
int ActorCarry(const AActor *actor);

// [Doruk-Aksoy] Drops the actor's carry, as it is destroyed or a server forces its state.
void ForgetActor(AActor *actor);

// [Doruk-Aksoy] Saves or loads the actor's carry.
void SerializeActor(FArchive &arc, AActor *actor);

// [Doruk-Aksoy] The ready window: clears it as a tic's layers start ticking.
void BeginReadyWindow(player_t *player);

// [Doruk-Aksoy] After a weapon frame's code pointer ran: a frame passed through moves its ready flags into this tic's window.
void NoteWeaponFrame(player_t *player, const FState *state, int computedTics, unsigned weaponSetsBefore, unsigned readyMask);

// [Doruk-Aksoy] Counts a weapon-layer frame change, so the window knows when a check entered a new frame.
void NoteWeaponSet(player_t *player);

// [Doruk-Aksoy] Merges the window into the ready flags for the tic's checks, returning what to pass to EndChecks.
struct ChecksScope
{
	unsigned own;
	unsigned tick;
	unsigned sets;
};
ChecksScope BeginChecks(player_t *player);

// [Doruk-Aksoy] Takes the window's flags off again once the checks ran.
void EndChecks(player_t *player, const ChecksScope &scope);

}} // namespace zx::subtic

#endif
