// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Doruk-Aksoy

#include "features/subtic/computation/phase_compute.h"

#include <gtest/gtest.h>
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
