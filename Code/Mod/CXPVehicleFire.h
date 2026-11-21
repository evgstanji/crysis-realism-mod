/*************************************************************************
CXP mod: vehicle fire and ammunition (CXP_VEH 35-38, 21.11.2026)
-------------------------------------------------------------------------
The owner's rule: a round that pierces a vehicle does not blow it up. What destroys it:
- the ammunition: a round whose line crosses the ammo rack sets it off at once;
- fire: a blast that reaches a fuel tank, a round through an inner fuel tank, repeated
  rounds through the engine, the third pierce of an armoured vehicle.
A fire burns the modules it touches (never past 60 %), may reach the engine (a chance per
second, per class), then the vehicle burns down. The main tank of a truck burns it down
for sure. A fire that did not reach the engine dies out and leaves the vehicle damaged.
The bots inside bail out one by one (the vanilla signal EXIT_VEHICLE_STAND).
Numbers and places of the tanks and racks: Scripts/Entities/Vehicles/CXP_VehicleArmor.xml, <Fire>.
g_cxpVehicleFire: 1 on, 0 = fuel tanks work as in vanilla. Only the server computes it.
Game.log: [CXP_VEH] fire ...
CXP_VEH 39-44 (package 06):
- out of action: a vehicle that had a crew counts as destroyed for the missions when nobody is
  alive inside, the crew bails out, the engine burns or the ammunition burns (g_cxpVehicleOut);
- the fire grows: outer tank, inner tanks, ammunition, then a stronger fire (g_cxpVehicleFireStages);
- the ammunition burns with a column of flame from the hatches or blows up (g_cxpVehicleCookoff);
  the blast is an ammo class of its own with <explosion> and <fragments>; it throws the turret (g_cxpVehicleToss);
- US_tank: the rack goes out through the blow-out panels, the tank is knocked out (g_cxpVehiclePanels).
*************************************************************************/
#ifndef __CXPVEHICLEFIRE_H__
#define __CXPVEHICLEFIRE_H__

#pragma once

#include <map>
#include <ISerialize.h>

struct ExplosionInfo;
struct IEntity;
struct IVehicle;
struct IVehicleComponent;

namespace CXPVehicleFire
{
	// new level or a loaded save: nothing burns; after a load the vehicles the save counts as destroyed stay so
	void Reset(bool afterLoad = false);

	// CGameRules::FullSerialize: which vehicles the missions already count as destroyed
	void Serialize(TSerialize ser);

	// CGameRules::Update, server part
	void Update();

	// CVehicleDamageBehaviorBurn: a component with this behaviour reached its damage ratio.
	// true = it is a fuel tank and the fire module took it, the vanilla burn must not start.
	bool OnFuelBurning(IVehicle* pVehicle, IVehicleComponent* pComponent, EntityId shooterId);

	// CGameRules::ClientExplosion, server part, after the script: a blast may reach the thin inner tank of a car
	void OnExplosion(const ExplosionInfo &explosionInfo, const std::map<IEntity*, float> &affected);

	// CXPVehicleArmor: a round pierced this vehicle and flies along this line (world)
	void OnPierced(IVehicle* pVehicle, const Vec3 &fromW, const Vec3 &dirW, EntityId shooterId, bool armoured, bool throughEngine);

	// CXPVehicleArmor: before a round hits the people inside: this vehicle had a crew
	void NoteCrew(IVehicle* pVehicle);

	// damage to the module at this point, without touching the hull
	void HitModule(IVehicle* pVehicle, EntityId shooterId, float damage, const Vec3 &worldPos);
}

#endif // __CXPVEHICLEFIRE_H__
