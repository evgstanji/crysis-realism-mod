/*************************************************************************
CXP mod: tank aim - the turret catches up with the look (CXP_VEH 12-15, 21.11.2026)
-------------------------------------------------------------------------
- The mouse turns the look at once; the turret and the gun follow it with a
  limited speed and acceleration (cl_cxpTankAimYaw/PitchSpeed/Accel).
- The gun converges on the point under the crosshair; the shell flies along the
  barrel, a "+" shows where the barrel points.
- 1st person: camera above the turret centre (cl_cxpTankAimEyeUp), turning in place, level
  horizon, zoom 1x / 2.5x / 5x on the mouse wheel (the view only narrows).
- 3rd person: own orbit camera around the turret, a ray keeps it out of walls.
- cl_cxpTankAim 0 gives the vanilla controls at once.
Only for the local player in the driver seat of US_tank and Asian_tank.
The turret is driven through the same input as the mouse (eVAI_RotateYaw /
eVAI_RotatePitch), so CryAction keeps its sounds, rotation tests and limits.
*************************************************************************/
#ifndef __CXPTANKAIM_H__
#define __CXPTANKAIM_H__

#pragma once

struct IVehicle;
struct IVehicleSeat;
struct SViewParams;
struct SMovementState;

namespace CXPTankAim
{
	// CVehicleClient::OnAction: true = the action was used by the tank aim, do not pass it to the vehicle.
	// value of eVAI_RotatePitch must already include cl_invertMouse.
	bool OnVehicleAction(IVehicle* pVehicle, EntityId actorId, int actionId, int activationMode, float value);

	// CVehicleClient::PreUpdate (every frame in a vehicle): runs the turret drive.
	// xiYaw / xiPitch - gamepad look of this frame in mouse units (the vanilla PreUpdate values).
	// true = the tank aim is active: the vanilla gamepad turret input must be skipped.
	bool PreUpdate(IVehicle* pVehicle, EntityId actorId, float xiYaw, float xiPitch);

	void OnEnterSeat(IVehicleSeat* pSeat);
	void OnExitSeat(IVehicleSeat* pSeat);

	// CPlayerView::ViewVehicle, after the vehicle has filled viewParams: own camera, zoom, barrel marker
	void UpdateView(IVehicle* pVehicle, EntityId actorId, SViewParams& viewParams);

	// CPlayerMovementController::GetMovementState, after the vehicle seat has filled the state:
	// fire position and direction along the barrel
	void OverrideFireState(IVehicle* pVehicle, EntityId actorId, SMovementState& state);

	bool IsActive(IVehicle* pVehicle, EntityId actorId);

	// CHUDVehicleInterface::Update: true = do not draw the old big sight of the tank (cl_cxpTankHideSight)
	bool HidesVehicleSight(IVehicle* pVehicle);
}

#endif // __CXPTANKAIM_H__
