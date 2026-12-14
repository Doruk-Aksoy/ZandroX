// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Doruk-Aksoy
//
// [Doruk-Aksoy] Sub-tic frame durations: frames lasting a fraction of a tic, and speed factors that stretch them, all in integer 16.16 so every machine agrees.

#ifndef ZX_SUBTIC_COMPUTE_H
#define ZX_SUBTIC_COMPUTE_H

#include <cstdint>

namespace zx { namespace subtic {

// [Doruk-Aksoy] One tic in the 16.16 units durations, fractions, carries and factors are kept in.
const int32_t kOne = 65536;
// [Doruk-Aksoy] The shortest a frame with a positive authored duration lasts after scaling, so a loop of tiny frames runs at most 64 times a tic.
const int32_t kMinScaled = kOne / 64;
// [Doruk-Aksoy] The range a speed factor is clamped to, 0.05 to 20.
const int32_t kMinFactor = 3277;
const int32_t kMaxFactor = 20 * kOne;
// [Doruk-Aksoy] The longest a duration can be authored, as FState keeps whole tics in a SWORD.
const int kMaxWholeTics = 32767;

// [Doruk-Aksoy] How many tics a frame rests, and how far into the next frame's time it ran.
struct FrameTics
{
	int tics;
	int carry;
};

// [Doruk-Aksoy] A frame of duration (16.16 tics, negative for forever) under factor, entered carry into its time; a result of 0 tics passes it through.
FrameTics ComputeFrameTics(int64_t duration, int32_t factor, int carry);

// [Doruk-Aksoy] Whole tics and a fraction as one 16.16 duration, -1 staying negative.
int64_t ComputeRawDuration(int wholeTics, int frac);

// [Doruk-Aksoy] Whether entering a frame needs ComputeFrameTics, or today's whole tics are exact.
bool ComputeNeedsSubTic(int frac, int32_t factor, int carry);

// [Doruk-Aksoy] An authored duration: whole tics and a fraction, or refused.
struct Duration
{
	int tics;
	int frac;
	bool ok;
};

// [Doruk-Aksoy] A decimal duration in tics, rounded to 1/65536 tic and clamped to kMaxWholeTics; -1 is forever, other negatives are refused.
Duration ComputeDurationFromTics(double tics);

// [Doruk-Aksoy] A duration in seconds at 35 tics a second, as ComputeDurationFromTics.
Duration ComputeDurationFromSeconds(double seconds);

// [Doruk-Aksoy] A frame's duration in 16.16 after Fast and Slow: a whole frame halves as today (rounding up), a fractional one halves or doubles exactly.
int64_t ComputeFastSlowDuration(int wholeTics, int frac, bool fast, bool slow);

// [Doruk-Aksoy] A factor clamped to kMinFactor..kMaxFactor.
int32_t ComputeClampFactor(int64_t factor);

// [Doruk-Aksoy] The duration factor of an animation speed: 2 halves every frame's time, 0.5 doubles it.
int32_t ComputeFactorFromSpeed(double speed);

// [Doruk-Aksoy] Whether a weapon frame's ready flags count for this tic only: it was authored to rest but its fraction or factor passed it through.
bool ComputeFeedsReadyWindow(int authoredTics, int authoredFrac, int computedTics);

// [Doruk-Aksoy] The ready flags left once the tic's checks ran: those only the passed-through frames set are taken off, unless the checks entered a new frame.
unsigned ComputeRestingBits(unsigned afterChecks, unsigned tickBits, unsigned ownBits, bool weaponSetDuringChecks);

// [Doruk-Aksoy] fua_SetAnimSpeed and fua_GetAnimSpeed's numbers, and FUA_ANIM_HANDLE, which names the actor by a handle.
enum { kSetAnimSpeed = 24120, kGetAnimSpeed = 24121, kSetMinAnimTics = 24122, kGetMinAnimTics = 24123, kAnimHandle = 1 };

// [Doruk-Aksoy] The actor an ACS animation-speed call names: its id (a tid, 0 the activator, when not a handle) at args[idArg], its flags after it, then a weapon class's string to name that weapon in its inventory.
struct AnimTarget
{
	int id;
	bool byHandle;
	bool hasWeapon;
	int weapon;
};
AnimTarget ComputeAnimTarget(const int *args, int argCount, int idArg);

// [Doruk-Aksoy] A factor as the 16.16 speed it plays at, rounded.
int32_t ComputeFixedSpeed(int32_t factor);

}} // namespace zx::subtic

#endif
