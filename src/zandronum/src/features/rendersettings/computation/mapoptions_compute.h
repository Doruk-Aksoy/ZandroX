// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 rc4l
//
// [rc4l] MAPINFO's gl_renderer options against the player's settings, as GL resolved them at level start and on gl_resetmap.

#ifndef ZX_MAPOPTIONS_COMPUTE_H
#define ZX_MAPOPTIONS_COMPUTE_H

namespace zx { namespace rendersettings {

// [Doruk-Aksoy] Whether a map's MAPINFO light mode is one it may force, 0 to 4: UZDoom leaves 8 and 16 to the player's choice.
bool ComputeLightmodeValid(int mapLightmode);

// [Doruk-Aksoy] r_lightmode as it may be set, UZDoom's gl_lightmode: 0 classic, 1 software, 2 vanilla, anything else 2.
int ComputeLightmodeSetting(int value);

// [Doruk-Aksoy] r_maplightmode as it may be set, UZDoom's gl_maplightmode: -1 off or a map's light mode 0 to 4, anything else -1.
int ComputeMapLightmodeSetting(int value);

// [Doruk-Aksoy] The light mode the player's choice draws with: 2 (Doom) for classic, 8 for software, 16 for vanilla.
int ComputeChosenLightmode(int choice);

// [Doruk-Aksoy] The light mode a level draws with, UZDoom's getRealLightmode: the map's valid choice, else r_maplightmode's, else the player's (its default while the server forces the video defaults).
int ComputeRealLightmode(int mapLightmode, int mapOverride, int choice, int choiceDefault, bool forced);

// [rc4l] A map's MAPINFO options, -1 where it leaves the setting to the player.
struct MapRenderOptions
{
	int lightmode;
	int brightfog;
	int nocoloredspritelighting;
	int notexturefill;
};

// [Doruk-Aksoy] The player's settings for them (r_lightmode's choice, its default and r_maplightmode), and whether the server forces the video defaults.
struct PlayerRenderSettings
{
	int lightmode;
	int lightmodeDefault;
	int mapLightmode;
	bool brightfog;
	bool nocoloredspritelighting;
	bool notexturefill;
	bool forced;
};

struct ResolvedRenderSettings
{
	int lightmode;
	bool brightfog;
	bool nocoloredspritelighting;
	bool notexturefill;
};

// [rc4l] What the level draws with: the map's choice where it makes one, else the player's (the light mode's default while forced).
ResolvedRenderSettings ComputeMapRenderSettings(const MapRenderOptions &map, const PlayerRenderSettings &player);

// [rc4l] The SetGlobalFogParameter special: type 0 sets the fog density and 1 the outside fog's, both halved, and 2 the sky's fog; false for any other type.
bool ComputeGlobalFogParameter(int type, int value, int &fogDensity, int &outsideFogDensity, int &skyFog);

}} // namespace zx::rendersettings

#endif // ZX_MAPOPTIONS_COMPUTE_H
