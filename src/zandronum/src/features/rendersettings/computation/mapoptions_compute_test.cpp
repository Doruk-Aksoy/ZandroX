// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 rc4l

#include "features/rendersettings/computation/mapoptions_compute.h"

#include <gtest/gtest.h>

using namespace zx::rendersettings;

namespace {

const MapRenderOptions kMapLeavesAll = { -1, -1, -1, -1 };
const PlayerRenderSettings kPlayer = { 0, 1, -1, true, true, false, false };

} // namespace

// [Doruk-Aksoy] UZDoom's MAPINFO lightmode: 8 and 16 leave the mode to the player, as anything outside 0 to 4 does.
TEST(MapOptions, AMapForcesOnlyTheOldModes)
{
	for (int m : { 0, 1, 2, 3, 4 }) EXPECT_TRUE(ComputeLightmodeValid(m)) << m;
	for (int m : { -1, 5, 8, 16 }) EXPECT_FALSE(ComputeLightmodeValid(m)) << m;
}

// [Doruk-Aksoy] UZDoom's gl_lightmode and gl_maplightmode callbacks.
TEST(MapOptions, TheSettingsKeepToTheirRanges)
{
	for (int v : { 0, 1, 2 }) EXPECT_EQ(v, ComputeLightmodeSetting(v)) << v;
	for (int v : { -1, 3, 8 }) EXPECT_EQ(2, ComputeLightmodeSetting(v)) << v;
	for (int v : { -1, 0, 4 }) EXPECT_EQ(v, ComputeMapLightmodeSetting(v)) << v;
	for (int v : { -2, 5, 8 }) EXPECT_EQ(-1, ComputeMapLightmodeSetting(v)) << v;
}

TEST(MapOptions, TheChoicesDrawDoomSoftwareAndVanilla)
{
	EXPECT_EQ(2, ComputeChosenLightmode(0));
	EXPECT_EQ(8, ComputeChosenLightmode(1));
	EXPECT_EQ(16, ComputeChosenLightmode(2));
	EXPECT_EQ(16, ComputeChosenLightmode(7));
}

// [Doruk-Aksoy] The map first, then r_maplightmode, then the player's choice or, forced, its default.
TEST(MapOptions, TheRealLightModeTakesTheMapThenTheOverrideThenTheChoice)
{
	EXPECT_EQ(3, ComputeRealLightmode(3, 0, 2, 1, false));
	EXPECT_EQ(0, ComputeRealLightmode(8, 0, 2, 1, false));
	EXPECT_EQ(16, ComputeRealLightmode(-1, -1, 2, 1, false));
	EXPECT_EQ(8, ComputeRealLightmode(-1, -1, 2, 1, true));
	EXPECT_EQ(4, ComputeRealLightmode(4, -1, 0, 1, true));
}

TEST(MapOptions, AMapThatSetsNothingTakesThePlayersSettings)
{
	const ResolvedRenderSettings r = ComputeMapRenderSettings(kMapLeavesAll, kPlayer);
	EXPECT_EQ(2, r.lightmode);
	EXPECT_TRUE(r.brightfog);
	EXPECT_TRUE(r.nocoloredspritelighting);
	EXPECT_FALSE(r.notexturefill);
}

TEST(MapOptions, TheMapsChoicesWin)
{
	const MapRenderOptions map = { 3, 0, 0, 1 };
	const ResolvedRenderSettings r = ComputeMapRenderSettings(map, kPlayer);
	EXPECT_EQ(3, r.lightmode);
	EXPECT_FALSE(r.brightfog);
	EXPECT_FALSE(r.nocoloredspritelighting);
	EXPECT_TRUE(r.notexturefill);
}

// [rc4l] A forced server reads the light mode's default where the map does not choose one.
TEST(MapOptions, ForcedDefaultsReplaceThePlayersLightMode)
{
	PlayerRenderSettings forced = kPlayer;
	forced.forced = true;
	EXPECT_EQ(8, ComputeMapRenderSettings(kMapLeavesAll, forced).lightmode);
	const MapRenderOptions map = { 4, -1, -1, -1 };
	EXPECT_EQ(4, ComputeMapRenderSettings(map, forced).lightmode);
}

// [rc4l] The special halves the two densities, sets the sky's fog as given, and refuses any other type.
TEST(MapOptions, TheFogSpecialSetsOneParameterByType)
{
	int fog = 1, outside = 2, sky = 3;
	EXPECT_TRUE(ComputeGlobalFogParameter(0, 64, fog, outside, sky));
	EXPECT_EQ(32, fog);
	EXPECT_TRUE(ComputeGlobalFogParameter(1, 100, fog, outside, sky));
	EXPECT_EQ(50, outside);
	EXPECT_TRUE(ComputeGlobalFogParameter(2, 7, fog, outside, sky));
	EXPECT_EQ(7, sky);
	EXPECT_FALSE(ComputeGlobalFogParameter(3, 9, fog, outside, sky));
	EXPECT_EQ(32, fog); EXPECT_EQ(50, outside); EXPECT_EQ(7, sky);
}
