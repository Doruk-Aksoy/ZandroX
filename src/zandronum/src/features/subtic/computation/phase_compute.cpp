// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Doruk-Aksoy

#include "features/subtic/computation/phase_compute.h"

#include <algorithm>
#include <climits>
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

int32_t ComputeRunLength(RunStep (*step)(void *context, int index), void *context)
{
	int64_t total = 0;
	for (int i = 0; i < kMaxRunFrames; i++)
	{
		const RunStep s = step(context, i);
		if (s.end || s.duration < 0 || (i > 0 && s.labelled))
			break;
		total += s.duration;
		if (total > INT32_MAX)
			return INT32_MAX;
	}
	return (int32_t)total;
}

int32_t ComputeMinTicsFactor(int32_t factor, int32_t runLength, int32_t minTics)
{
	if (factor >= 65536 || runLength <= 0 || minTics <= 0)
		return factor;
	if ((((int64_t)runLength * factor) >> 16) >= minTics)
		return factor;
	const int64_t needed = ((int64_t)minTics * 65536 + runLength - 1) / runLength;
	return needed >= 65536 ? 65536 : (int32_t)needed;
}

bool ComputeFindMinTics(const MinTicsEntry *entries, size_t count, Phase phase, int32_t *minTics)
{
	bool own = false, any = false;
	for (size_t i = 0; i < count; i++)
	{
		if (entries[i].phase == phase)
		{
			*minTics = entries[i].minTics;
			own = any = true;
		}
		else if (entries[i].phase == PHASE_All && !own)
		{
			*minTics = entries[i].minTics;
			any = true;
		}
	}
	return any;
}

bool ComputeIsFiringPhase(Phase phase)
{
	return phase == PHASE_Fire || phase == PHASE_AltFire || phase == PHASE_Hold || phase == PHASE_AltHold;
}

}} // namespace zx::subtic
