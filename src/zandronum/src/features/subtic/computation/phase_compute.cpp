// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Doruk-Aksoy

#include "features/subtic/computation/phase_compute.h"

#include <algorithm>
#include <cctype>
#include <cstring>

namespace zx { namespace subtic {

namespace {

const char *const kPhaseNames[PHASE_Count] = {
	"",
	"Spawn", "Idle", "See", "Melee", "Missile", "Pain", "Death", "XDeath", "Burn", "Ice",
	"Disintegrate", "Raise", "Heal", "Crash", "Crush", "Wound", "Greet",
	"Select", "Deselect", "Ready", "Fire", "AltFire", "Hold", "AltHold", "Reload", "Zoom",
	"User1", "User2", "User3", "User4",
};

// [Doruk-Aksoy] Whether the label's first part, up to a dot or its end, is name, ignoring case.
bool FirstPartIs(const char *label, const char *name)
{
	size_t i = 0;
	for (; name[i] != 0; i++)
	{
		if (std::tolower((unsigned char)label[i]) != std::tolower((unsigned char)name[i]))
			return false;
	}
	return label[i] == 0 || label[i] == '.';
}

} // namespace

Phase ComputeLabelPhase(const char *label)
{
	if (label == nullptr || label[0] == 0)
		return PHASE_None;
	for (int p = PHASE_None + 1; p < PHASE_Count; p++)
	{
		if (FirstPartIs(label, kPhaseNames[p]))
			return (Phase)p;
	}
	return PHASE_None;
}

void ComputeSortPhaseEntries(PhaseEntry *entries, size_t count)
{
	std::sort(entries, entries + count, [](const PhaseEntry &a, const PhaseEntry &b) {
		return a.frame != b.frame ? a.frame < b.frame : a.phase < b.phase;
	});
}

Phase ComputeEnteredPhase(const PhaseEntry *entries, size_t count, uintptr_t frame, Phase current)
{
	const PhaseEntry *end = entries + count;
	const PhaseEntry *it = std::lower_bound(entries, end, frame, [](const PhaseEntry &e, uintptr_t f) { return e.frame < f; });
	return it != end && it->frame == frame ? it->phase : current;
}

bool ComputeIsFiringPhase(Phase phase)
{
	return phase == PHASE_Fire || phase == PHASE_AltFire || phase == PHASE_Hold || phase == PHASE_AltHold;
}

}} // namespace zx::subtic
