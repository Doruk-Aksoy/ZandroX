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
	PHASE_Count
};

// [Doruk-Aksoy] The phase a label sets, by name and ignoring case; a dotted label takes its first part, and any other label sets none.
Phase ComputeLabelPhase(const char *label);

// [Doruk-Aksoy] One frame a label points at, and the phase it sets, sorted by frame.
struct PhaseEntry
{
	uintptr_t frame;
	Phase phase;
};

// [Doruk-Aksoy] Sorts entries by frame; where several labels point at one frame, the earliest phase in the enum wins.
void ComputeSortPhaseEntries(PhaseEntry *entries, size_t count);

// [Doruk-Aksoy] The phase on entering frame: the phase a label pointing at it sets, else the current one.
Phase ComputeEnteredPhase(const PhaseEntry *entries, size_t count, uintptr_t frame, Phase current);

// [Doruk-Aksoy] Whether a weapon layer in phase is firing, the phases sv_fua_weaponanimspeed scales.
bool ComputeIsFiringPhase(Phase phase);

}} // namespace zx::subtic

#endif
