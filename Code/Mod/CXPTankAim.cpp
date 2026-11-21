/*************************************************************************
CXP mod: tank aim - the turret catches up with the look (CXP_VEH 12-15, 21.11.2026)
See CXPTankAim.h. Console:
  cl_cxpTankAim 0/1                    - vanilla / new controls, at once
  cl_cxpTankAimYawSpeed / YawAccel     - turret, deg/s and deg/s^2
  cl_cxpTankAimPitchSpeed / PitchAccel - gun, deg/s and deg/s^2
  cl_cxpTankAimStab 1/0                - the look holds its direction in the world / turns with the hull
  cl_cxpTankAimEyeUp                   - 1st person camera above the turret centre, m (0 = vanilla gun sight)
  cl_cxpTankAim3pDist                  - 3rd person camera distance, m (mouse wheel 5..20)
  cl_cxpTankAimMarker 1/2/0            - "+" where the barrel points and "o" where you look / only "+" / nothing
  cl_cxpTankHideSight 1/0              - hide the old big sight of the tank
  cl_cxpVehicleZoom 1/0                - mouse wheel zoom 1x / 2.5x / 5x in 1st person
  cl_cxpTankDeathCam 1/0               - the driver died in the tank: the camera stays, the old sight stays hidden
Game.log: [CXP_VEH] tankaim ...
*************************************************************************/
#include "StdAfx.h"
#include "CXPTankAim.h"
#include "Game.h"
#include "GameCVars.h"
#include "IActionMapManager.h"
#include "IVehicleSystem.h"
#include "IViewSystem.h"
#include "IMovementController.h"
#include "CoopAgent.h"	// CXP coop: the AI companion drives by a program, not by the look

namespace
{
	// CryAction RotateTurret: one input unit turns a part by 0.002 rad in that frame, not scaled by
	// the frame time (research\07_tank_turret_crew.md, 2.2). The mouse look uses the same unit, so
	// the camera turns exactly as fast as the vanilla turret did.
	const float kUnitRad = 0.002f;
	const float kZoomSteps[3] = { 1.0f, 2.5f, 5.0f };
	const int   kZoomStepCount = 3;
	const float kAimRange = 1500.0f;	// crosshair and barrel rays, m
	const float kPivotUp = 1.6f;			// 3rd person: orbit centre above the turret pivot, m
	const float kCameraUp = 1.0f;			// 3rd person: camera above the orbit line, m
	const float kDistMin = 5.0f;
	const float kDistMax = 20.0f;
	const float kDistStep = 1.5f;
	const float kLookPitchMax = DEG2RAD(80.0f);
	const float kEyeSide = -0.5f;			// 1st person camera left of the turret centre, m

	struct SAxis
	{
		float rate;				// commanded turn rate, rad/s
		float lastStep;		// step sent in the last frame, rad (relative to the hull)
		float lastRel;		// measured angle relative to the hull in the last frame, rad
		int   wrongFrames;	// frames in a row the part moved against the command
		float sign;				// input sign; the self-check flips it if the turret runs away

		void Reset() { rate = 0.0f; lastStep = 0.0f; lastRel = 0.0f; wrongFrames = 0; }
	};

	struct SState
	{
		EntityId vehicleId;
		EntityId actorId;
		bool  active;
		bool  relValid;
		bool  thirdPerson;
		bool  viewKnown;
		int   stabMode;					// cl_cxpTankAimStab the look angles are kept in: 1 world, 0 hull
		float lookYaw;					// 0 = +Y, counter-clockwise positive, rad
		float lookPitch;				// up positive, rad
		SAxis yaw;
		SAxis pitch;
		bool  hasPitchLimits;
		float pitchMin;					// gun limits relative to the hull, rad
		float pitchMax;
		int   zoomStep;
		float zoom;
		float dist3p;
		bool  aimPointValid;
		Vec3  aimPoint;					// world point under the crosshair, from the last view
		float logged[6];				// settings written to the log last time
		// CXP_VEH 34: the last picture; it stays on the screen when the driver dies in the tank
		bool  frozen;
		bool  lastViewValid;
		Vec3  lastViewPos;
		Quat  lastViewRot;
		float lastViewFov;
	};

	SState st;
	bool s_inited = false;

	void ResetSeatState()
	{
		st.active = false;
		st.relValid = false;
		st.viewKnown = false;
		st.thirdPerson = false;
		st.zoomStep = 0;
		st.zoom = 1.0f;
		st.aimPointValid = false;
		st.frozen = false;
		st.lastViewValid = false;
		st.yaw.Reset();
		st.pitch.Reset();
		st.dist3p = CLAMP(g_pGameCVars->cl_cxpTankAim3pDist, kDistMin, kDistMax);
	}

	void InitOnce()
	{
		if (s_inited)
			return;
		s_inited = true;
		st.vehicleId = 0;
		st.actorId = 0;
		st.stabMode = 1;
		st.lookYaw = 0.0f;
		st.lookPitch = 0.0f;
		st.hasPitchLimits = false;
		st.pitchMin = st.pitchMax = 0.0f;
		st.aimPoint.Set(0.0f, 0.0f, 0.0f);
		st.lastViewPos.Set(0.0f, 0.0f, 0.0f);
		st.lastViewRot.SetIdentity();
		st.lastViewFov = 0.0f;
		for (int i = 0; i < 6; ++i)
			st.logged[i] = -1.0f;
		// the sign is a property of the engine: it survives seat changes once the self-check flipped it
		st.yaw.sign = 1.0f;
		st.pitch.sign = 1.0f;
		ResetSeatState();
	}

	float WrapAngle(float a)
	{
		while (a > gf_PI)
			a -= gf_PI2;
		while (a < -gf_PI)
			a += gf_PI2;
		return a;
	}

	float SignOf(float v)
	{
		return v < 0.0f ? -1.0f : 1.0f;
	}

	Vec3 DirFromAngles(float yaw, float pitch)
	{
		const float cp = cos_tpl(pitch);
		return Vec3(-sin_tpl(yaw) * cp, cos_tpl(yaw) * cp, sin_tpl(pitch));
	}

	void AnglesFromDir(const Vec3 &d, float &yaw, float &pitch)
	{
		yaw = atan2_tpl(-d.x, d.y);
		pitch = asin_tpl(CLAMP(d.z, -1.0f, 1.0f));
	}

	struct SParts
	{
		IVehiclePart* pTurret;
		IVehiclePart* pGun;
		IVehicleHelper* pMuzzle;
		IVehicleHelper* pGunBase;
	};

	bool GetParts(IVehicle* pVehicle, SParts &p)
	{
		p.pTurret = pVehicle->GetPart("turret");
		p.pGun = pVehicle->GetPart("cannon_base");
		p.pMuzzle = pVehicle->GetHelper("cannonOut");
		p.pGunBase = pVehicle->GetHelper("cannonBase");
		return p.pTurret && p.pGun && p.pMuzzle;
	}

	bool IsTankClass(IVehicle* pVehicle)
	{
		const char* cls = pVehicle->GetEntity()->GetClass()->GetName();
		return !stricmp(cls, "US_tank") || !stricmp(cls, "Asian_tank");
	}

	IVehicleSeat* GetSeatedDriver(IVehicle* pVehicle, EntityId actorId)
	{
		IVehicleSeat* pSeat = pVehicle->GetSeatForPassenger(actorId);
		if (!pSeat || !pSeat->IsDriver() || pSeat->GetCurrentTransition() != IVehicleSeat::eVT_None)
			return 0;
		return pSeat;
	}

	bool Qualifies(IVehicle* pVehicle, EntityId actorId)
	{
		if (!g_pGameCVars->cl_cxpTankAim || !pVehicle || !actorId)
			return false;
		if (pVehicle->IsDestroyed())
			return false;
		if (actorId != g_pGame->GetIGameFramework()->GetClientActorId() || CoopAgent::IsCompanion())
			return false;
		if (!IsTankClass(pVehicle))
			return false;
		if (!GetSeatedDriver(pVehicle, actorId))
			return false;
		SParts p;
		return GetParts(pVehicle, p);
	}

	Vec3 BarrelDir(const SParts &p)
	{
		return p.pMuzzle->GetWorldTM().GetColumn1().GetNormalizedSafe(Vec3(0.0f, 1.0f, 0.0f));
	}

	Vec3 LookDirWorld(const Matrix33 &hull)
	{
		Vec3 d = DirFromAngles(st.lookYaw, st.lookPitch);
		return st.stabMode ? d : hull * d;
	}

	void SetLookFromWorldDir(const Vec3 &dirW, const Matrix33 &hull)
	{
		Vec3 d = st.stabMode ? dirW : hull.GetTransposed() * dirW;
		AnglesFromDir(d.GetNormalizedSafe(Vec3(0.0f, 1.0f, 0.0f)), st.lookYaw, st.lookPitch);
		st.lookPitch = CLAMP(st.lookPitch, -kLookPitchMax, kLookPitchMax);
	}

	// switching cl_cxpTankAimStab keeps the look where it is
	void UpdateStabMode(const Matrix33 &hull)
	{
		const int want = g_pGameCVars->cl_cxpTankAimStab ? 1 : 0;
		if (want == st.stabMode)
			return;
		Vec3 dirW = LookDirWorld(hull);
		st.stabMode = want;
		SetLookFromWorldDir(dirW, hull);
	}

	void LogSettings(IVehicle* pVehicle, const char* reason)
	{
		char limits[64];
		if (st.hasPitchLimits)
			_snprintf(limits, sizeof(limits), "%.0f..%.0f deg", RAD2DEG(st.pitchMin), RAD2DEG(st.pitchMax));
		else
			_snprintf(limits, sizeof(limits), "no limits found");
		limits[sizeof(limits) - 1] = 0;

		CryLogAlways("[CXP_VEH] tankaim 1%s: %s driver, %s, yaw %.0f deg/s accel %.0f, pitch %.0f deg/s accel %.0f, stab %d, eye %.2f m above the turret (0 = gun sight), gun pitch %s, input sign %+.0f/%+.0f",
			reason, pVehicle->GetEntity()->GetClass()->GetName(), st.thirdPerson ? "3rd person" : "1st person",
			g_pGameCVars->cl_cxpTankAimYawSpeed, g_pGameCVars->cl_cxpTankAimYawAccel,
			g_pGameCVars->cl_cxpTankAimPitchSpeed, g_pGameCVars->cl_cxpTankAimPitchAccel,
			g_pGameCVars->cl_cxpTankAimStab, g_pGameCVars->cl_cxpTankAimEyeUp, limits, st.yaw.sign, st.pitch.sign);

		st.logged[0] = g_pGameCVars->cl_cxpTankAimYawSpeed;
		st.logged[1] = g_pGameCVars->cl_cxpTankAimYawAccel;
		st.logged[2] = g_pGameCVars->cl_cxpTankAimPitchSpeed;
		st.logged[3] = g_pGameCVars->cl_cxpTankAimPitchAccel;
		st.logged[4] = (float)g_pGameCVars->cl_cxpTankAimStab;
		st.logged[5] = g_pGameCVars->cl_cxpTankAimEyeUp;
	}

	void CheckSettings(IVehicle* pVehicle)
	{
		if (st.logged[0] != g_pGameCVars->cl_cxpTankAimYawSpeed || st.logged[1] != g_pGameCVars->cl_cxpTankAimYawAccel ||
			st.logged[2] != g_pGameCVars->cl_cxpTankAimPitchSpeed || st.logged[3] != g_pGameCVars->cl_cxpTankAimPitchAccel ||
			st.logged[4] != (float)g_pGameCVars->cl_cxpTankAimStab || st.logged[5] != g_pGameCVars->cl_cxpTankAimEyeUp)
			LogSettings(pVehicle, " (settings changed)");
	}

	void Activate(IVehicle* pVehicle, EntityId actorId)
	{
		SParts p;
		GetParts(pVehicle, p);

		ResetSeatState();
		st.vehicleId = pVehicle->GetEntity()->GetId();
		st.actorId = actorId;
		st.active = true;

		// start with the look where the barrel points: nothing jumps
		Matrix33 hull(pVehicle->GetEntity()->GetWorldTM());
		st.stabMode = g_pGameCVars->cl_cxpTankAimStab ? 1 : 0;
		SetLookFromWorldDir(BarrelDir(p), hull);

		// gun limits; CryAction keeps them in radians - a number above pi would mean degrees
		float mn = 0.0f, mx = 0.0f;
		st.hasPitchLimits = p.pGun->GetRotationLimits(0, mn, mx) && mx > mn;
		if (st.hasPitchLimits)
		{
			if (max(fabsf(mn), fabsf(mx)) > 3.2f)
			{
				mn = DEG2RAD(mn);
				mx = DEG2RAD(mx);
			}
			st.pitchMin = mn;
			st.pitchMax = mx;
		}

		IVehicleSeat* pSeat = GetSeatedDriver(pVehicle, actorId);
		IVehicleView* pView = pSeat ? pSeat->GetView(pSeat->GetCurrentView()) : 0;
		st.thirdPerson = pView && pView->IsThirdPerson();
		st.viewKnown = true;

		LogSettings(pVehicle, "");
	}

	void Deactivate(const char* why)
	{
		if (st.active)
			CryLogAlways("[CXP_VEH] tankaim 0 (%s)", why);
		ResetSeatState();
	}

	// CXP_VEH 34 (21.11.2026): the tank blew up or the driver died in it
	bool DiedInSeat(IVehicle* pVehicle, EntityId actorId)
	{
		if (pVehicle->IsDestroyed())
			return true;
		IActor* pActor = g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(actorId);
		return pActor && pActor->GetHealth() <= 0;
	}

	// the vanilla view of a dead seat hangs at the gun of the wreck and brings the old sight back:
	// the camera stays where it was until the game fades out and loads
	void CheckDeath(IVehicle* pVehicle, EntityId actorId)
	{
		if (!st.active || st.frozen || !st.lastViewValid || !g_pGameCVars->cl_cxpTankDeathCam)
			return;
		if (st.vehicleId != pVehicle->GetEntity()->GetId() || st.actorId != actorId || !DiedInSeat(pVehicle, actorId))
			return;
		st.frozen = true;
		st.active = false;
		CryLogAlways("[CXP_VEH] tankaim death camera: the view stays, the old sight stays hidden");
	}

	// rate limiter: full speed far from the target, braking in time near it (v <= sqrt(2 a |e|)),
	// acceleration limited both ways
	float Limit(SAxis &a, float err, float vmax, float amax, float dt)
	{
		const float ae = fabsf(err);
		const float deadBand = DEG2RAD(0.02f);
		float want = 0.0f;
		if (ae > deadBand)
			want = SignOf(err) * min(vmax, sqrt_tpl(2.0f * amax * ae));

		const float maxDv = amax * dt;
		a.rate += CLAMP(want - a.rate, -maxDv, maxDv);

		float step = a.rate * dt;
		if (ae <= deadBand && step * err <= 0.0f)
		{
			// on the target: stop (CryAction stops the part at once when no input comes)
			a.rate = 0.0f;
			return 0.0f;
		}
		if (step * err > 0.0f && fabsf(step) > 0.5f * ae)
		{
			// final approach: half of what is left per frame - no overshoot even if the engine turned
			// the part up to twice the commanded angle
			step = 0.5f * err;
			a.rate = (dt > 0.0f) ? step / dt : 0.0f;
		}
		if (fabsf(step) < 1e-6f)
			step = 0.0f;
		return step;
	}

	// if the part keeps turning against the command, the input sign is the other way round
	void SelfCheck(SAxis &a, float measured, const char* name)
	{
		if (fabsf(a.lastStep) < DEG2RAD(0.03f) || fabsf(measured) < DEG2RAD(0.01f))
			return;
		if (measured * a.lastStep < 0.0f)
		{
			if (++a.wrongFrames >= 8)
			{
				a.sign = -a.sign;
				a.wrongFrames = 0;
				a.rate = 0.0f;
				CryLogAlways("[CXP_VEH] tankaim: %s input sign flipped to %+.0f - the turret moved against the command", name, a.sign);
			}
		}
		else
			a.wrongFrames = 0;
	}

	void Drive(IVehicle* pVehicle, EntityId actorId, float dt)
	{
		SParts p;
		if (!GetParts(pVehicle, p))
			return;

		Matrix33 hull(pVehicle->GetEntity()->GetWorldTM());
		Matrix33 hullT = hull.GetTransposed();

		float relYaw, relPitch;
		AnglesFromDir(hullT * BarrelDir(p), relYaw, relPitch);

		// where the gun should point: at the point under the crosshair (converge), else along the look
		Vec3 wantW = LookDirWorld(hull);
		if (st.aimPointValid)
		{
			Vec3 pivot = p.pGunBase ? p.pGunBase->GetWorldTM().GetTranslation() : p.pMuzzle->GetWorldTM().GetTranslation();
			Vec3 toAim = st.aimPoint - pivot;
			if (toAim.GetLengthSquared() > 16.0f)
				wantW = toAim.GetNormalized();
		}
		float wantYaw, wantPitch;
		AnglesFromDir(hullT * wantW, wantYaw, wantPitch);
		if (st.hasPitchLimits)
			wantPitch = CLAMP(wantPitch, st.pitchMin, st.pitchMax);

		if (st.relValid)
		{
			SelfCheck(st.yaw, WrapAngle(relYaw - st.yaw.lastRel), "yaw");
			SelfCheck(st.pitch, relPitch - st.pitch.lastRel, "pitch");
		}
		st.yaw.lastRel = relYaw;
		st.pitch.lastRel = relPitch;
		st.relValid = true;

		const float stepYaw = Limit(st.yaw, WrapAngle(wantYaw - relYaw),
			DEG2RAD(max(1.0f, g_pGameCVars->cl_cxpTankAimYawSpeed)), DEG2RAD(max(1.0f, g_pGameCVars->cl_cxpTankAimYawAccel)), dt);
		const float stepPitch = Limit(st.pitch, wantPitch - relPitch,
			DEG2RAD(max(1.0f, g_pGameCVars->cl_cxpTankAimPitchSpeed)), DEG2RAD(max(1.0f, g_pGameCVars->cl_cxpTankAimPitchAccel)), dt);
		st.yaw.lastStep = stepYaw;
		st.pitch.lastStep = stepPitch;

		// the same input the mouse gives: CryAction turns the part by -value * 0.002 rad
		if (stepYaw != 0.0f)
			pVehicle->OnAction(eVAI_RotateYaw, eAAM_OnPress, -stepYaw / kUnitRad * st.yaw.sign, actorId);
		if (stepPitch != 0.0f)
			pVehicle->OnAction(eVAI_RotatePitch, eAAM_OnPress, -stepPitch / kUnitRad * st.pitch.sign, actorId);
	}

	int CollectSkip(IVehicle* pVehicle, EntityId actorId, IPhysicalEntity** pSkip)
	{
		int n = 0;
		if (IPhysicalEntity* pPhys = pVehicle->GetEntity()->GetPhysics())
			pSkip[n++] = pPhys;
		if (IEntity* pActorEntity = gEnv->pEntitySystem->GetEntity(actorId))
			if (IPhysicalEntity* pPhys = pActorEntity->GetPhysics())
				pSkip[n++] = pPhys;
		return n;
	}

	const unsigned int kRayFlags = rwi_stop_at_pierceable | rwi_colltype_any;
	const int kRayObjects = ent_static | ent_terrain | ent_rigid | ent_sleeping_rigid | ent_living;
}

//------------------------------------------------------------------------
bool CXPTankAim::IsActive(IVehicle* pVehicle, EntityId actorId)
{
	return s_inited && st.active && pVehicle && g_pGameCVars->cl_cxpTankAim &&
		st.vehicleId == pVehicle->GetEntity()->GetId() && st.actorId == actorId;
}

//------------------------------------------------------------------------
bool CXPTankAim::OnVehicleAction(IVehicle* pVehicle, EntityId actorId, int actionId, int activationMode, float value)
{
	if (!IsActive(pVehicle, actorId) || !Qualifies(pVehicle, actorId))
		return false;

	const float sens = 1.0f / max(1.0f, st.zoom);
	switch (actionId)
	{
	case eVAI_RotateYaw:
		st.lookYaw = WrapAngle(st.lookYaw - value * kUnitRad * sens);
		return true;

	case eVAI_RotatePitch:
		st.lookPitch = CLAMP(st.lookPitch - value * kUnitRad * sens, -kLookPitchMax, kLookPitchMax);
		return true;

	case eVAI_ZoomIn:
	case eVAI_ZoomOut:
		if (activationMode == eAAM_OnPress)
		{
			const bool zoomIn = (actionId == eVAI_ZoomIn);
			if (st.thirdPerson)
			{
				st.dist3p = CLAMP(st.dist3p + (zoomIn ? -kDistStep : kDistStep), kDistMin, kDistMax);
				CryLogAlways("[CXP_VEH] tankaim 3rd person distance %.1f m", st.dist3p);
			}
			else if (g_pGameCVars->cl_cxpVehicleZoom)
			{
				const int step = CLAMP(st.zoomStep + (zoomIn ? 1 : -1), 0, kZoomStepCount - 1);
				if (step != st.zoomStep)
				{
					st.zoomStep = step;
					CryLogAlways("[CXP_VEH] tankaim zoom %.1fx", kZoomSteps[step]);
				}
			}
		}
		return true;
	}

	return false;
}

//------------------------------------------------------------------------
bool CXPTankAim::PreUpdate(IVehicle* pVehicle, EntityId actorId, float xiYaw, float xiPitch)
{
	InitOnce();
	CheckDeath(pVehicle, actorId);	// CXP_VEH 34

	if (!Qualifies(pVehicle, actorId))
	{
		if (st.active)
			Deactivate(!g_pGameCVars->cl_cxpTankAim ? "cl_cxpTankAim 0" : "not in the driver seat of a tank");
		return false;
	}

	if (!st.active || st.vehicleId != pVehicle->GetEntity()->GetId() || st.actorId != actorId)
		Activate(pVehicle, actorId);

	float dt = gEnv->pTimer->GetFrameTime();
	if (dt <= 0.0f)
		return true;
	dt = min(dt, 0.1f);

	Matrix33 hull(pVehicle->GetEntity()->GetWorldTM());
	UpdateStabMode(hull);

	// gamepad look: the same units the vanilla code sends to the turret
	const float sens = 1.0f / max(1.0f, st.zoom);
	if (fabsf(xiYaw) > 0.001f)
		st.lookYaw = WrapAngle(st.lookYaw - xiYaw * kUnitRad * sens);
	if (fabsf(xiPitch) > 0.001f)
		st.lookPitch = CLAMP(st.lookPitch - xiPitch * kUnitRad * sens, -kLookPitchMax, kLookPitchMax);

	CheckSettings(pVehicle);
	Drive(pVehicle, actorId, dt);
	return true;
}

//------------------------------------------------------------------------
void CXPTankAim::OnEnterSeat(IVehicleSeat* pSeat)
{
	InitOnce();
	if (st.active)
		Deactivate("changed seat");
	ResetSeatState();
}

//------------------------------------------------------------------------
void CXPTankAim::OnExitSeat(IVehicleSeat* pSeat)
{
	InitOnce();
	Deactivate("left the seat");
}

//------------------------------------------------------------------------
void CXPTankAim::UpdateView(IVehicle* pVehicle, EntityId actorId, SViewParams &viewParams)
{
	if (!s_inited)
		return;

	// CXP_VEH 34: the driver died in the tank - the last picture stays
	CheckDeath(pVehicle, actorId);
	if (st.frozen)
	{
		if (g_pGameCVars->cl_cxpTankDeathCam && st.vehicleId == pVehicle->GetEntity()->GetId() && st.actorId == actorId && DiedInSeat(pVehicle, actorId))
		{
			viewParams.position = st.lastViewPos;
			viewParams.rotation = st.lastViewRot;
			viewParams.fov = st.lastViewFov;
			return;
		}
		st.frozen = false;
		st.lastViewValid = false;
	}

	if (!IsActive(pVehicle, actorId))
		return;

	SParts p;
	IVehicleSeat* pSeat = GetSeatedDriver(pVehicle, actorId);
	if (!pSeat || !GetParts(pVehicle, p))
		return;

	IVehicleView* pView = pSeat->GetView(pSeat->GetCurrentView());
	const bool third = pView && pView->IsThirdPerson();
	if (!st.viewKnown || third != st.thirdPerson)
	{
		st.thirdPerson = third;
		st.viewKnown = true;
		if (third)
			CryLogAlways("[CXP_VEH] tankaim view: 3rd person, distance %.1f m", st.dist3p);
		else
			CryLogAlways("[CXP_VEH] tankaim view: 1st person, zoom %.1fx", kZoomSteps[st.zoomStep]);
	}

	const float dt = CLAMP(gEnv->pTimer->GetFrameTime(), 0.0f, 0.1f);
	Matrix33 hull(pVehicle->GetEntity()->GetWorldTM());
	const Vec3 lookW = LookDirWorld(hull).GetNormalizedSafe(Vec3(0.0f, 1.0f, 0.0f));
	const Quat rot = Quat::CreateRotationVDir(lookW);	// no roll: the horizon stays level

	IPhysicalEntity* pSkip[2];
	const int nSkip = CollectSkip(pVehicle, actorId, pSkip);

	if (!third)
	{
		// zoom only narrows the view; a quick blend, the camera itself never lags
		const float target = kZoomSteps[g_pGameCVars->cl_cxpVehicleZoom ? st.zoomStep : 0];
		st.zoom += (target - st.zoom) * min(1.0f, dt * 15.0f);
		if (fabsf(st.zoom - target) < 0.01f)
			st.zoom = target;

		// the camera turns in place above the turret centre (a sight on the roof), 0.5 m left of it - away
		// from the machine gun hatch on the right; cl_cxpTankAimEyeUp 0 keeps the vanilla gun sight place
		if (g_pGameCVars->cl_cxpTankAimEyeUp > 0.0f)
		{
			IVehicleHelper* pTurretPos = pVehicle->GetHelper("turretPos");
			const Matrix34 &ttm = pTurretPos ? pTurretPos->GetWorldTM() : p.pTurret->GetWorldTM();
			viewParams.position = ttm * Vec3(kEyeSide, 0.0f, g_pGameCVars->cl_cxpTankAimEyeUp);
		}
		viewParams.rotation = rot;
		if (st.zoom > 1.001f && viewParams.fov > 0.0f)
			viewParams.fov = 2.0f * atan_tpl(tan_tpl(viewParams.fov * 0.5f) / st.zoom);
	}
	else
	{
		st.zoom = 1.0f;

		const Vec3 pivot = p.pTurret->GetWorldTM().GetTranslation() + Vec3(0.0f, 0.0f, kPivotUp);
		Vec3 cam = pivot - lookW * st.dist3p + Vec3(0.0f, 0.0f, kCameraUp);

		// keep the camera out of walls, trees and the ground
		ray_hit hit;
		const Vec3 delta = cam - pivot;
		const float len = delta.GetLength();
		if (len > 0.01f && gEnv->pPhysicalWorld->RayWorldIntersection(pivot, delta, ent_static | ent_terrain | ent_rigid | ent_sleeping_rigid,
			kRayFlags, &hit, 1, pSkip, nSkip))
		{
			cam = pivot + delta * (max(0.0f, hit.dist - 0.3f) / len);
		}
		const float ground = gEnv->p3DEngine->GetTerrainElevation(cam.x, cam.y) + 0.5f;
		if (cam.z < ground)
			cam.z = ground;

		viewParams.position = cam;
		viewParams.rotation = rot;
	}

	// the point under the crosshair: the gun converges on it in the next frames
	ray_hit aimHit;
	const Vec3 aimRay = lookW * kAimRange;
	if (gEnv->pPhysicalWorld->RayWorldIntersection(viewParams.position, aimRay, kRayObjects, kRayFlags, &aimHit, 1, pSkip, nSkip))
		st.aimPoint = aimHit.pt;
	else
		st.aimPoint = viewParams.position + aimRay;
	st.aimPointValid = true;

	// CXP_VEH 34: remembered for the moment the driver dies
	st.lastViewPos = viewParams.position;
	st.lastViewRot = viewParams.rotation;
	st.lastViewFov = viewParams.fov;
	st.lastViewValid = true;

	// "+" where the barrel points (green when it is on the crosshair point)
	if (g_pGameCVars->cl_cxpTankAimMarker)
	{
		const Matrix34 &mtm = p.pMuzzle->GetWorldTM();
		const Vec3 muzzle = mtm.GetTranslation();
		const Vec3 barrel = mtm.GetColumn1().GetNormalizedSafe(lookW);

		Vec3 mark = muzzle + barrel * kAimRange;
		ray_hit markHit;
		if (gEnv->pPhysicalWorld->RayWorldIntersection(muzzle, barrel * kAimRange, kRayObjects, kRayFlags, &markHit, 1, pSkip, nSkip))
			mark = markHit.pt;

		const Vec3 toAim = (st.aimPoint - muzzle).GetNormalizedSafe(barrel);
		const bool onTarget = toAim.Dot(barrel) > cos_tpl(DEG2RAD(0.5f));
		float colOn[4] = { 0.55f, 1.0f, 0.55f, 0.9f };
		float colOff[4] = { 1.0f, 1.0f, 1.0f, 0.85f };
		gEnv->pRenderer->DrawLabelEx(mark, 1.8f, onTarget ? colOn : colOff, true, true, "+");

		// CXP_VEH 25: without the old sight nothing marks where you look; a faint "o" there only while the
		// barrel is still catching up (cl_cxpTankAimMarker 2 = only the "+")
		if (!onTarget && g_pGameCVars->cl_cxpTankAimMarker != 2)
		{
			float colLook[4] = { 1.0f, 1.0f, 1.0f, 0.45f };
			gEnv->pRenderer->DrawLabelEx(st.aimPoint, 1.2f, colLook, true, true, "o");
		}
	}
}

//------------------------------------------------------------------------
bool CXPTankAim::HidesVehicleSight(IVehicle* pVehicle)
{
	if (!g_pGameCVars->cl_cxpTankHideSight || !pVehicle)
		return false;
	const EntityId clientId = g_pGame->GetIGameFramework()->GetClientActorId();
	if (s_inited && st.frozen && st.vehicleId == pVehicle->GetEntity()->GetId() && st.actorId == clientId)	// CXP_VEH 34
		return true;
	return IsActive(pVehicle, clientId);
}

//------------------------------------------------------------------------
void CXPTankAim::OverrideFireState(IVehicle* pVehicle, EntityId actorId, SMovementState &state)
{
	if (!IsActive(pVehicle, actorId))
		return;

	IVehicleHelper* pMuzzle = pVehicle->GetHelper("cannonOut");
	if (!pMuzzle)
		return;

	// the shot goes along the barrel: CSingle::GetProbableHit casts its ray from weaponPosition along
	// fireDirection, and the vehicle weapon aims from its muzzle at that point
	const Matrix34 &tm = pMuzzle->GetWorldTM();
	const Vec3 dir = tm.GetColumn1().GetNormalizedSafe(Vec3(0.0f, 1.0f, 0.0f));
	state.weaponPosition = tm.GetTranslation();
	state.fireDirection = dir;
	state.fireTarget = state.weaponPosition + dir * kAimRange;
}
