// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Doruk-Aksoy
//
// [Doruk-Aksoy] Animation phases: what an actor or weapon layer is doing, taken from the last known label it entered, so a speed factor can touch one phase.

#ifndef ZX_SUBTIC_PHASE_COMPUTE_H
#define ZX_SUBTIC_PHASE_COMPUTE_H

#include <cstdint>
#include <cstddef>

namespace zx { namespace subtic {

// [Doruk-Aksoy] The known phases; None is a frame no known label has reached yet.
enum Phase : uint8_t
{
	PHASE_None,
	PHASE_Spawn, PHASE_Idle, PHASE_See, PHASE_Melee, PHASE_Missile, PHASE_Pain, PHASE_Death, PHASE_XDeath, PHASE_Burn, PHASE_Ice,
	PHASE_Disintegrate, PHASE_Raise, PHASE_Heal, PHASE_Crash, PHASE_Crush, PHASE_Wound, PHASE_Greet,
	PHASE_Select, PHASE_Deselect, PHASE_Ready, PHASE_Fire, PHASE_AltFire, PHASE_Hold, PHASE_AltHold, PHASE_Reload, PHASE_Zoom,
	PHASE_User1, PHASE_User2, PHASE_User3, PHASE_User4,
	PHASE_Count,
	PHASE_All = 255,	// [Doruk-Aksoy] "*" in fua_MinAnimTics: every phase
};

// [Doruk-Aksoy] The phase a label sets, by name and ignoring case; a dotted label takes its first part, and any other label sets none.
Phase ComputeLabelPhase(const char *label);

// [Doruk-Aksoy] One frame a label points at, the phase it sets, and the authored length of the run it starts (16.16 tics), sorted by frame.
struct PhaseEntry
{
	uintptr_t frame;
	Phase phase;
	int32_t runLength;
};

// [Doruk-Aksoy] The most frames a run's walk reads before it gives up on finding the run's end.
const int kMaxRunFrames = 256;

// [Doruk-Aksoy] One frame of a run as a walk reads it: its authored duration (16.16, negative for forever), whether a known label points at it, or the chain's end.
struct RunStep
{
	int64_t duration;
	bool labelled;
	bool end;
};

// [Doruk-Aksoy] The authored length of a run from a labelled frame: every frame up to the next labelled one, the chain's end, a forever frame or kMaxRunFrames, saturated to 32 bits.
int32_t ComputeRunLength(RunStep (*step)(void *context, int index), void *context);

// [Doruk-Aksoy] The factor a run of runLength may take so its scaled length stays at least minTics: never past 1, so an author's own short run is never slowed.
int32_t ComputeMinTicsFactor(int32_t factor, int32_t runLength, int32_t minTics);

// [Doruk-Aksoy] The minimum run of a phase no fua_MinAnimTics line names: one tic, so a factor never runs a phase twice in a tic.
const int32_t kDefaultMinAnimTics = 65536;

// [Doruk-Aksoy] One fua_MinAnimTics line: the phase (or PHASE_All) and its minimum run in 16.16 tics.
struct MinTicsEntry
{
	uint8_t phase;
	int32_t minTics;
};

// [Doruk-Aksoy] The minimum a class's lines give phase, its own line before "*", the last line of each winning; false when none applies.
bool ComputeFindMinTics(const MinTicsEntry *entries, size_t count, Phase phase, int32_t *minTics);

// [Doruk-Aksoy] Sorts entries by frame; where several labels point at one frame, the earliest phase in the enum wins.
void ComputeSortPhaseEntries(PhaseEntry *entries, size_t count);

// [Doruk-Aksoy] The phase on entering frame: the phase a label pointing at it sets, else the current one.
Phase ComputeEnteredPhase(const PhaseEntry *entries, size_t count, uintptr_t frame, Phase current);

// [Doruk-Aksoy] Whether a weapon layer in phase is firing, the phases sv_fua_weaponanimspeed scales.
bool ComputeIsFiringPhase(Phase phase);

}} // namespace zx::subtic

#endif
