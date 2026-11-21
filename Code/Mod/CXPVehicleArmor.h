/*************************************************************************
CXP mod: vehicle armour (CXP_VEH 18-19, 21.11.2026)
-------------------------------------------------------------------------
For every blast of a known shell or rocket (Scripts/Entities/Vehicles/CXP_VehicleArmor.xml)
the module finds the armour plate that was hit, the angle to it and the effective
thickness, and compares it with the penetration of the ammo at this range: pierced / not
pierced / ricochet. A near miss never pierces the armour of a tank.
g_cxpVehicleArmor: 0 off, 1 log only, 2 apply - a vehicle whose armour stopped the blast
gets the hit type "armor_nopen" (SinglePlayer.lua reads explosion.cxp_armor[i]); in the
vehicle XML the inner parts take 5 % of "explosion", the outer ones (tracks, wheels,
fuel drums) the same as before. The people inside keep the original hit type.
CXP_VEH 31: g_cxpVehiclePlates 1 - the tanks use real plates measured on their models
(slopes, wedge of the turret); 0 - the old box with one thickness per side.
CXP_VEH 32: g_cxpVehicleCrew 1 - a round marked crew="1" (the Gauss) that pierces a vehicle
with people inside does not damage it from outside: its fragments fly on inside and hit
the people in the seats (hit type "armor_spall"); a core through the engine stops it.
2 - the tank shell (crew="2") does the same. 0 - off. g_cxpVehicleCrewThin - the share of the
fragments when the round only went through the thin sheet of an unarmoured vehicle and missed
the engine (1 = all of them, as asked for; 0.03 = the realistic proposal).
g_cxpVehicleCrewDrop - inside a vehicle a fragment loses damage this many times sooner, the
engine block and the walls catch it (1 = open cone, as asked for; 3 = the realistic proposal).
CXP_VEH 33: g_cxpTankAIAim 1 - bots in vehicles aim the cannon at the hull of a vehicle
and not at the ground under it; g_cxpTankAIError - their error, degrees of full width.
Only the server computes damage, so in coop this runs on the host.
Game.log: [CXP_VEH] armor ..., [CXP_VEH] crew ..., [CXP_VEH] ai shot ...
*************************************************************************/
#ifndef __CXPVEHICLEARMOR_H__
#define __CXPVEHICLEARMOR_H__

#pragma once

#include <map>
#include <IScriptSystem.h>

struct ExplosionInfo;
struct IEntity;
struct IEntityClass;
class CGameRules;
class CWeapon;

namespace CXPVehicleArmor
{
	// CGameRules::ClientExplosion, server part: after CommitAffectedEntitiesSet and before the
	// script OnExplosion. affected - the same set (and order) as explosion.AffectedEntities.
	// Always clears explosion.cxp_armor first, so nothing stale is left from the last blast.
	void OnExplosion(CGameRules* pGameRules, const ExplosionInfo &explosionInfo,
		const std::map<IEntity*, float> &affected, SmartScriptTable &scriptExplosionInfo);

	// CGameRules::ClientExplosion, server part, right after the script OnExplosion:
	// the fragments of the rounds that went into a vehicle hit the people inside.
	void AfterExplosion(CGameRules* pGameRules);

	// CSingle::Shoot, right after the firing direction is known: a bot in a vehicle firing a round
	// marked aiAim="1" at a vehicle aims at its hull. dir is changed only for such a shot.
	void CorrectAIShot(CWeapon* pWeapon, IEntityClass* pAmmoClass, const Vec3 &firingPos, Vec3 &dir);
}

#endif // __CXPVEHICLEARMOR_H__
