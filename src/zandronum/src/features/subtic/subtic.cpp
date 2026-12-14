// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Doruk-Aksoy

#include "features/subtic/subtic.h"

#include "actor.h"
#include "c_cvars.h"
#include "d_player.h"
#include "farchive.h"
#include "info.h"
#include "p_pspr.h"
#include "tarray.h"

#include <cstdint>

// [Doruk-Aksoy] Speeds up (above 1) or slows down (below 1) every weapon's Fire, AltFire, Hold and AltHold frames.
CUSTOM_CVAR(Float, sv_fua_weaponanimspeed, 1.f, CVAR_ARCHIVE | CVAR_SERVERINFO | CVAR_GAMEPLAYSETTING)
{
	const float clamped = self < 0.05f ? 0.05f : self > 20.f ? 20.f : (float)self;
	if (clamped != self)
		self = clamped;
}

namespace zx { namespace subtic {

namespace {

// [Doruk-Aksoy] A class's phase table: the frames its known labels point at, sorted.
struct PhaseTable
{
	TArray<PhaseEntry> entries;
};

void AddLabels(PhaseTable &table, const FStateLabels *labels, Phase inherited)
{
	if (labels == NULL)
		return;
	for (int i = 0; i < labels->NumLabels; i++)
	{
		const FStateLabel &label = labels->Labels[i];
		const Phase phase = inherited != PHASE_None ? inherited : ComputeLabelPhase(label.Label.GetChars());
		if (phase == PHASE_None)
			continue;
		if (label.State != NULL)
		{
			PhaseEntry e = { (uintptr_t)label.State, phase };
			table.entries.Push(e);
		}
		AddLabels(table, label.Children, phase);
	}
}

const PhaseTable &PhasesOf(FActorInfo *info)
{
	if (info->FuaPhases == nullptr)
	{
		PhaseTable *table = new PhaseTable;
		AddLabels(*table, info->StateList, PHASE_None);
		ComputeSortPhaseEntries(table->entries.Size() > 0 ? &table->entries[0] : nullptr, table->entries.Size());
		info->FuaPhases = table;
	}
	return *static_cast<const PhaseTable *>(info->FuaPhases);
}

// [Doruk-Aksoy] The carry of each actor that holds one, keyed by the actor, so the actor itself grows by nothing.
TMap<const AActor *, int> g_carries;

} // namespace

void SetActorCarry(AActor *actor, int carry)
{
	if (carry != 0)
	{
		g_carries[actor] = carry;
		actor->ObjectFlags |= OF_FuaSubTicCarry;
	}
	else if (actor->ObjectFlags & OF_FuaSubTicCarry)
	{
		g_carries.Remove(actor);
		actor->ObjectFlags &= ~OF_FuaSubTicCarry;
	}
}

bool ActorNeedsSubTic(const AActor *actor, const FState *state)
{
	return state->TicFrac != 0 || (actor->ObjectFlags & OF_FuaSubTicCarry);
}

int ActorCarry(const AActor *actor)
{
	if (!(actor->ObjectFlags & OF_FuaSubTicCarry))
		return 0;
	const int *carry = g_carries.CheckKey(actor);
	return carry != NULL ? *carry : 0;
}

FrameTics EnterActorFrame(const AActor *actor, const FState *state, int rolledTics)
{
	AActor *const a = const_cast<AActor *>(actor);	// [Doruk-Aksoy] isFast and isSlow only read.
	const int64_t duration = ComputeFastSlowDuration(rolledTics, state->TicFrac, a->isFast() && state->Fast, a->isSlow() && state->Slow);
	return ComputeFrameTics(duration, kOne, ActorCarry(actor));
}

FrameTics EnterLayerFrame(const pspdef_t *psp, const FState *state, int rolledTics, int32_t factor)
{
	return ComputeFrameTics(ComputeRawDuration(rolledTics, state->TicFrac), factor, psp->ticCarry);
}

Phase EnterLayerPhase(const player_t *player, const pspdef_t *psp, int position, const FState *state, bool chainStart, int startedBy)
{
	Phase phase = (Phase)psp->phase;
	if (chainStart && startedBy != position)
	{
		const pspdef_t *starter = player->psprites.Find(startedBy);
		if (starter != NULL)
			phase = (Phase)starter->phase;
	}
	const AActor *owner = psp->pawnOwned ? static_cast<const AActor *>(player->mo) : static_cast<const AActor *>(player->ReadyWeapon);
	if (owner == NULL || state == NULL)
		return phase;
	const PhaseTable &table = PhasesOf(owner->GetClass()->ActorInfo);
	return ComputeEnteredPhase(table.entries.Size() > 0 ? &table.entries[0] : nullptr, table.entries.Size(), (uintptr_t)state, phase);
}

int32_t LayerFactor(Phase phase)
{
	if (!ComputeIsFiringPhase(phase))
		return kOne;
	return ComputeFactorFromSpeed(sv_fua_weaponanimspeed);
}

void FreePhases(FActorInfo *info)
{
	delete static_cast<PhaseTable *>(info->FuaPhases);
	info->FuaPhases = nullptr;
}

void ForgetActor(AActor *actor)
{
	SetActorCarry(actor, 0);
}

void SerializeActor(FArchive &arc, AActor *actor)
{
	int carry = ActorCarry(actor);
	arc << carry;
	if (arc.IsLoading())
	{
		actor->ObjectFlags &= ~OF_FuaSubTicCarry;
		SetActorCarry(actor, carry > 0 && carry < kOne ? carry : 0);
	}
}

void BeginReadyWindow(player_t *player)
{
	player->fua_tickReadyBits = 0;
}

void NoteWeaponSet(player_t *player)
{
	player->fua_weaponSets++;
}

void NoteWeaponFrame(player_t *player, const FState *state, int computedTics, unsigned weaponSetsBefore, unsigned readyMask)
{
	// [Doruk-Aksoy] A code pointer that entered a frame of its own left the flags to that frame.
	if (player->fua_weaponSets != weaponSetsBefore || !ComputeFeedsReadyWindow(state->Tics, state->TicFrac, computedTics))
		return;
	player->fua_tickReadyBits |= player->WeaponState & readyMask;
	player->WeaponState &= ~readyMask;
}

ChecksScope BeginChecks(player_t *player)
{
	ChecksScope scope = { player->WeaponState, player->fua_tickReadyBits, player->fua_weaponSets };
	player->WeaponState |= player->fua_tickReadyBits;
	return scope;
}

void EndChecks(player_t *player, const ChecksScope &scope)
{
	if (scope.tick == 0)
		return;
	player->WeaponState = (WORD)ComputeRestingBits(player->WeaponState, scope.tick, scope.own, player->fua_weaponSets != scope.sets);
}

}} // namespace zx::subtic
