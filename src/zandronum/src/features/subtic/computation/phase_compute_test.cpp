// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Doruk-Aksoy

#include "features/subtic/computation/phase_compute.h"

#include <gtest/gtest.h>
#include <cstdint>
#include <vector>

using namespace zx::subtic;

TEST(SubTicPhase, KnownLabels)
{
	EXPECT_EQ(PHASE_Spawn, ComputeLabelPhase("Spawn"));
	EXPECT_EQ(PHASE_Missile, ComputeLabelPhase("missile"));
	EXPECT_EQ(PHASE_Fire, ComputeLabelPhase("Fire"));
	EXPECT_EQ(PHASE_AltFire, ComputeLabelPhase("AltFire"));
	EXPECT_EQ(PHASE_Hold, ComputeLabelPhase("HOLD"));
	EXPECT_EQ(PHASE_AltHold, ComputeLabelPhase("AltHold"));
	EXPECT_EQ(PHASE_XDeath, ComputeLabelPhase("XDeath"));
	EXPECT_EQ(PHASE_Death, ComputeLabelPhase("Death"));
	EXPECT_EQ(PHASE_Ice, ComputeLabelPhase("Ice"));
	EXPECT_EQ(PHASE_Idle, ComputeLabelPhase("Idle"));
	EXPECT_EQ(PHASE_See, ComputeLabelPhase("See"));
	EXPECT_EQ(PHASE_Select, ComputeLabelPhase("Select"));
	EXPECT_EQ(PHASE_Crush, ComputeLabelPhase("Crush"));
	EXPECT_EQ(PHASE_Crash, ComputeLabelPhase("Crash"));
	EXPECT_EQ(PHASE_User4, ComputeLabelPhase("User4"));
}

TEST(SubTicPhase, DottedLabelsTakeTheirFirstPart)
{
	EXPECT_EQ(PHASE_Death, ComputeLabelPhase("Death.Fire"));
	EXPECT_EQ(PHASE_Pain, ComputeLabelPhase("Pain.Electric"));
	EXPECT_EQ(PHASE_None, ComputeLabelPhase("Custom.Fire"));
}

TEST(SubTicPhase, OtherLabelsSetNone)
{
	EXPECT_EQ(PHASE_None, ComputeLabelPhase("ChargeUp"));
	EXPECT_EQ(PHASE_None, ComputeLabelPhase("Flash"));
	EXPECT_EQ(PHASE_None, ComputeLabelPhase("Fired"));
	EXPECT_EQ(PHASE_None, ComputeLabelPhase("Se"));
	EXPECT_EQ(PHASE_None, ComputeLabelPhase(""));
	EXPECT_EQ(PHASE_None, ComputeLabelPhase(nullptr));
}

TEST(SubTicPhase, EnteredPhase)
{
	std::vector<PhaseEntry> e = { { 300, PHASE_Missile }, { 100, PHASE_Spawn }, { 200, PHASE_See }, { 300, PHASE_Melee } };
	ComputeSortPhaseEntries(e.data(), e.size());
	EXPECT_EQ(100u, e[0].frame);
	// [Doruk-Aksoy] Two labels on one frame: the earlier phase in the enum comes first.
	EXPECT_EQ(PHASE_Melee, e[2].phase);
	EXPECT_EQ(PHASE_Missile, e[3].phase);

	EXPECT_EQ(PHASE_See, ComputeEnteredPhase(e.data(), e.size(), 200, PHASE_Spawn));
	EXPECT_EQ(PHASE_Melee, ComputeEnteredPhase(e.data(), e.size(), 300, PHASE_See));
	// [Doruk-Aksoy] A frame no label points at keeps the phase it was entered from.
	EXPECT_EQ(PHASE_Missile, ComputeEnteredPhase(e.data(), e.size(), 250, PHASE_Missile));
	EXPECT_EQ(PHASE_See, ComputeEnteredPhase(e.data(), e.size(), 50, PHASE_See));
	EXPECT_EQ(PHASE_See, ComputeEnteredPhase(e.data(), e.size(), 400, PHASE_See));
	EXPECT_EQ(PHASE_Pain, ComputeEnteredPhase(nullptr, 0, 400, PHASE_Pain));
}

TEST(SubTicPhase, FiringPhases)
{
	EXPECT_TRUE(ComputeIsFiringPhase(PHASE_Fire));
	EXPECT_TRUE(ComputeIsFiringPhase(PHASE_AltFire));
	EXPECT_TRUE(ComputeIsFiringPhase(PHASE_Hold));
	EXPECT_TRUE(ComputeIsFiringPhase(PHASE_AltHold));
	EXPECT_FALSE(ComputeIsFiringPhase(PHASE_Ready));
	EXPECT_FALSE(ComputeIsFiringPhase(PHASE_None));
	EXPECT_FALSE(ComputeIsFiringPhase(PHASE_Missile));
}

namespace {

// [Doruk-Aksoy] A chain of frames for the run walk: each frame's duration and whether a label points at it, ending after the last.
struct Chain
{
	std::vector<RunStep> frames;
	int loopTo = -1;
};

RunStep StepOf(void *context, int index)
{
	const Chain &c = *static_cast<const Chain *>(context);
	if (index < (int)c.frames.size())
		return c.frames[index];
	if (c.loopTo < 0)
		return RunStep{ 0, false, true };
	return c.frames[c.loopTo + (index - (int)c.frames.size()) % ((int)c.frames.size() - c.loopTo)];
}

const int64_t T = 65536;

} // namespace

TEST(SubTicPhase, RunLength)
{
	// [Doruk-Aksoy] Fire: 4, 4, a 0-tic refire, then Ready's labelled frame.
	Chain fire;
	fire.frames = { { 4 * T, true, false }, { 4 * T, false, false }, { 0, false, false }, { T, true, false } };
	EXPECT_EQ(8 * T, ComputeRunLength(StepOf, &fire));

	// [Doruk-Aksoy] A run that ends in a stop, and one that ends in a forever frame.
	Chain stop;
	stop.frames = { { 3 * T, true, false }, { T / 2, false, false } };
	EXPECT_EQ(3 * T + T / 2, ComputeRunLength(StepOf, &stop));
	Chain forever;
	forever.frames = { { 3 * T, true, false }, { -T, false, false }, { 5 * T, false, false } };
	EXPECT_EQ(3 * T, ComputeRunLength(StepOf, &forever));

	// [Doruk-Aksoy] A loop back to the start ends the run at the start's label.
	Chain loop;
	loop.frames = { { 2 * T, true, false }, { 2 * T, false, false } };
	loop.loopTo = 0;
	EXPECT_EQ(4 * T, ComputeRunLength(StepOf, &loop));

	// [Doruk-Aksoy] A loop with no label in it stops after kMaxRunFrames frames.
	Chain spin;
	spin.frames = { { T, true, false }, { T, false, false } };
	spin.loopTo = 1;
	EXPECT_EQ(kMaxRunFrames * T, ComputeRunLength(StepOf, &spin));

	// [Doruk-Aksoy] A long run saturates at 32 bits.
	Chain huge;
	huge.frames = { { 32767 * T, true, false }, { 32767 * T, false, false } };
	EXPECT_EQ(INT32_MAX, ComputeRunLength(StepOf, &huge));
}

TEST(SubTicPhase, MinTicsFactor)
{
	// [Doruk-Aksoy] An 8-tic run at speed 20 (factor 0.05) is held at 1 tic, factor 1/8.
	EXPECT_EQ(8192, ComputeMinTicsFactor(3277, 8 * T, kDefaultMinAnimTics));
	// [Doruk-Aksoy] At speed 4 it already lasts 2 tics.
	EXPECT_EQ(16384, ComputeMinTicsFactor(16384, 8 * T, kDefaultMinAnimTics));
	// [Doruk-Aksoy] A minimum of 3 tics: factor 3/8.
	EXPECT_EQ(24576, ComputeMinTicsFactor(3277, 8 * T, 3 * T));
	// [Doruk-Aksoy] An author's own half-tic run is never slowed past factor 1.
	EXPECT_EQ(65536, ComputeMinTicsFactor(3277, T / 2, kDefaultMinAnimTics));
	// [Doruk-Aksoy] Slowing, an unknown run and no minimum leave the factor alone.
	EXPECT_EQ(2 * T, ComputeMinTicsFactor(2 * T, T / 2, kDefaultMinAnimTics));
	EXPECT_EQ(3277, ComputeMinTicsFactor(3277, 0, kDefaultMinAnimTics));
	EXPECT_EQ(3277, ComputeMinTicsFactor(3277, 8 * T, 0));
	// [Doruk-Aksoy] The clamped factor's scaled run is never under the minimum.
	for (int32_t run = 1; run < 20 * T; run += 7919)
	{
		const int32_t f = ComputeMinTicsFactor(3277, run, kDefaultMinAnimTics);
		EXPECT_TRUE(f == 65536 || (((int64_t)run * f) >> 16) >= kDefaultMinAnimTics) << run;
	}
}

TEST(SubTicPhase, FindMinTics)
{
	int32_t m = -1;
	EXPECT_FALSE(ComputeFindMinTics(nullptr, 0, PHASE_Fire, &m));
	EXPECT_EQ(-1, m);

	const MinTicsEntry all[] = { { PHASE_All, 2 * (int32_t)T } };
	EXPECT_TRUE(ComputeFindMinTics(all, 1, PHASE_Fire, &m));
	EXPECT_EQ(2 * T, m);

	// [Doruk-Aksoy] A phase's own line beats "*" in either order; the last of each wins.
	const MinTicsEntry mixed[] = { { PHASE_Fire, 3 * (int32_t)T }, { PHASE_All, 2 * (int32_t)T }, { PHASE_Fire, 4 * (int32_t)T } };
	EXPECT_TRUE(ComputeFindMinTics(mixed, 3, PHASE_Fire, &m));
	EXPECT_EQ(4 * T, m);
	EXPECT_TRUE(ComputeFindMinTics(mixed, 3, PHASE_Hold, &m));
	EXPECT_EQ(2 * T, m);
	const MinTicsEntry onlyFire[] = { { PHASE_Fire, 3 * (int32_t)T } };
	EXPECT_FALSE(ComputeFindMinTics(onlyFire, 1, PHASE_Hold, &m));
}
