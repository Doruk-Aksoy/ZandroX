// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 rc4l

#include "features/rendersettings/computation/mapoptions_compute.h"

namespace zx { namespace rendersettings {

bool ComputeLightmodeValid(int mapLightmode)
{
	return mapLightmode >= 0 && mapLightmode <= 4;
}

int ComputeLightmodeSetting(int value)
{
	return (value < 0 || value > 2) ? 2 : value;
}

int ComputeMapLightmodeSetting(int value)
{
	return ComputeLightmodeValid(value) ? value : -1;
}

int ComputeChosenLightmode(int choice)
{
	static const int kModes[] = { 2, 8, 16 };
	return kModes[ComputeLightmodeSetting(choice)];
}

int ComputeRealLightmode(int mapLightmode, int mapOverride, int choice, int choiceDefault, bool forced)
{
	if (ComputeLightmodeValid(mapLightmode)) return mapLightmode;
	if (ComputeLightmodeValid(mapOverride)) return mapOverride;
	return ComputeChosenLightmode(forced ? choiceDefault : choice);
}

namespace {

bool MapOrPlayer(int map, bool player)
{
	return map == -1 ? player : map != 0;
}

} // namespace

ResolvedRenderSettings ComputeMapRenderSettings(const MapRenderOptions &map, const PlayerRenderSettings &player)
{
	ResolvedRenderSettings r;
	r.lightmode = ComputeRealLightmode(map.lightmode, player.mapLightmode, player.lightmode, player.lightmodeDefault, player.forced);
	r.brightfog = MapOrPlayer(map.brightfog, player.brightfog);
	r.nocoloredspritelighting = MapOrPlayer(map.nocoloredspritelighting, player.nocoloredspritelighting);
	r.notexturefill = MapOrPlayer(map.notexturefill, player.notexturefill);
	return r;
}

bool ComputeGlobalFogParameter(int type, int value, int &fogDensity, int &outsideFogDensity, int &skyFog)
{
	switch (type)
	{
	case 0: fogDensity = value >> 1; return true;
	case 1: outsideFogDensity = value >> 1; return true;
	case 2: skyFog = value; return true;
	default: return false;
	}
}

}} // namespace zx::rendersettings
