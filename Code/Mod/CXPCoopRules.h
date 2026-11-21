// CXP coop: which game rules the player's suit and movement follow.
//
// The co-op mod runs the single player campaign as a network game, so
// gEnv->bMultiplayer is true while playing. The stock code then switches the
// nanosuit and the sprint to their multiplayer rules: one energy recharge time
// for every mode (g_playerSuitEnergyRechargeTimeMultiplayer), the speed mode's
// strength and cost from the *Multiplayer cvars, no recharge delay after
// spending energy... - and CXP's suit, set up in Config/diff_bauer.cfg with
// the single player cvars, did not work at all (2026-11-19, the user's test).
//
// CXP_UseMPSuitRules() is what those places check now instead of
// gEnv->bMultiplayer: the multiplayer rules only in a real multiplayer game,
// the single player rules in a co-op campaign (and in single player).
// The network parts (sending the energy, the speed sound's resync) still check
// gEnv->bMultiplayer itself.
#pragma once

#include "CoopAI.h"

inline bool CXP_UseMPSuitRules()
{
	return gEnv->bMultiplayer && !CoopAI::IsCoopSession();
}

// CXP_IMM (weapon feel, 2026-11-21): the human player of this machine, in single player or a co-op campaign.
// Not a real multiplayer game, not the copies of other players, not the bots and not the AI companion, whose
// aim and reloads are run by a program.
bool CXP_IsOwnHumanPlayer(const IActor *pActor);
