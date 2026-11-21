/*************************************************************************
CXP mod: vehicle fire and ammunition (CXP_VEH 35-38, 21.11.2026), see CXPVehicleFire.h
CXP_VEH 39-44 (package 06): out of action, fire stages, cook-off, blow-out panels.
*************************************************************************/
#include "StdAfx.h"
#include "CXPVehicleFire.h"
#include "Actor.h"
#include "Game.h"
#include "GameCVars.h"
#include "GameRules.h"
#include "IAgent.h"
#include "IEntityProxy.h"
#include "IFlowSystem.h"
#include "IVehicleSystem.h"
#include "Projectile.h"
#include "WeaponSystem.h"
#include <list>
#include <set>
#include <vector>

namespace
{
	const char* kFile = "Scripts/Entities/Vehicles/CXP_VehicleArmor.xml";
	const char* kFireEffect = "vehicle_fx.chinese_truck.fuel_tank_jeep";	// the flames the game uses on fuel tanks, about 7 s long
	// CXP_VEH 40: the flames of the stages; these effects are continuous and burn until switched off
	const char* kInnerEffect = "smoke_and_fire.Vehicle_fires.medium";
	const char* kRackEffect = "explosions.burning_tank.a";	// a burning tank, with the looped sound of the fire (vehicle_burn)
	const char* kInfernoEffect = "smoke_and_fire.Vehicle_fires.large2";
	const char* kJetEffect = "smoke_and_fire.Vehicle_fires.burning_jet";
	const char* kPopEffect = "explosions.tank_explosion.cookoff";	// a round going off: a short burst of sparks
	const char* kFireHit = "armor_spall";		// not in any vehicle XML, so x1 on every module
	const char* kBurnOutComponent = "cxpBurnOut";	// CXP_VEH 42: far below the vehicle, its group destroys it without the vanilla blast
	const char* kPieceClass = "VehiclePartDetached";	// what SpawnDebris makes of turret_debris_1 and cannon_debris_1
	const char* kDamageNode = "Vehicle:VehicleDamage";

	const float kTick = 1.0f;								// the fire works once a second
	const float kReach = 1.6f;							// it touches the modules this close, m
	const float kTickRatio = 0.04f;					// a touched module loses this share of its health per second
	const float kModuleCap = 0.6f;					// the fire alone takes a module no further (the engine: until it burns)
	const float kInsideSpread = 2.5f;				// a fire inside the hull reaches the engine this many times sooner
	const float kEngineFire = 0.75f;				// an engine shot up to this ratio catches fire
	const float kEngineBurning = 0.8f;			// the ratio of an engine that burns: it stops and smokes hard
	const float kEmitPeriod = 5.0f;					// a new emitter before the old one ends
	const float kEmitLife = 12.0f;					// an old emitter is freed after this, s
	const float kExitFirst = 0.7f;					// the first of the crew moves after this, s
	const float kExitNext = 0.7f;						// and the others one by one
	const float kDangerRadius = 4.0f;				// bots keep this far from a burning vehicle, m
	const float kLineRange = 15.0f;					// how far the line of a round is followed inside, m
	const int   kPiercesToFire = 3;					// an armoured vehicle pierced this many times burns for sure (through the engine counts twice)
	const int   kMaxEmitters = 12;
	const float kFlameFade = 9.0f;					// a switched off flame is freed after its last particles
	const float kCrewCheck = 0.5f;					// the hits on the crew have landed by then, s
	const float kRackFireDamage = 60.0f;		// per second to everyone inside while the ammunition burns
	const float kBarrelChance = 0.3f;				// the breech was open: the flame also goes out of the barrel
	const float kBarrelSize = 0.16f;				// the jet effect is made for a VTOL engine
	const float kPieceRange = 12.0f;				// the pieces of this vehicle lie this close, m
	const Vec2  kJetTime(7.0f, 13.0f);			// the column of flame from the hatches, s
	const Vec2  kVentTime(8.0f, 14.0f);			// the jet through the blow-out panels, s
	const Vec2  kWreckBurn(25.0f, 45.0f);		// the wreck keeps burning, s

	enum EFireStage { eStage_Outer = 0, eStage_Inner, eStage_Ammo, eStage_Inferno };
	enum EFlame { eFlame_OneShot = 0, eFlame_Body, eFlame_Jet };
	enum ENodeOp { eNode_Fire = 0, eNode_Silence, eNode_Restore };

	struct SBox
	{
		Vec3 min, max;
		bool turret;					// in turret axes around the pivot, else in vehicle axes
	};

	struct SFireClass
	{
		bool  mainFuel;				// its fuel tank is the main one: the vehicle burns down for sure
		bool  thin;						// no armour: a blast reaches the inner tank through the sheet metal
		float spread;					// chance per second that the fire reaches the engine
		Vec2  life;						// a fire that did not reach the engine dies out after, s
		Vec2  burn;						// from the engine catching fire to the end of the vehicle, s
		Vec3  pivot;					// the turret axis in vehicle axes
		std::vector<SBox> ammo;
		std::vector<SBox> fuel;
		// CXP_VEH 40-44
		bool  panels;					// blow-out panels: the rack burns out upward, no blast
		float toInner;				// chance per second that an outer fire reaches the inner tanks
		float toAmmo;					// chance per second that a fire inside reaches the ammunition
		float rackBlow;				// a round through the rack sets it off at once with this chance, else the powder burns
		float cookoff;				// burning ammunition ends in a blast with this chance
		Vec2  cookoffDelay;		// after this long, s
		Vec2  toss;						// the speed the turret leaves with, m/s
		float jetSize;				// size of the column of flame
		int   blastDamage;
		string blastAmmo;			// the ammo class of the blast: its <explosion> and <fragments>
		string gunAmmo;				// what the panels leave at zero
		std::vector<Vec3> hatchTurret;	// where the flame comes out, turret axes around pivot
		std::vector<Vec3> hatchHull;		// the same, vehicle axes

		SFireClass() : mainFuel(false), thin(false), spread(0.03f), life(18.0f, 28.0f), burn(15.0f, 25.0f), pivot(ZERO),
			panels(false), toInner(0.0f), toAmmo(0.0f), rackBlow(1.0f), cookoff(0.0f), cookoffDelay(5.0f, 14.0f), toss(0.0f, 0.0f),
			jetSize(0.5f), blastDamage(0) {}
	};

	struct SFire
	{
		EntityId vehicleId;
		EntityId shooterId;
		const SFireClass* pClass;
		Vec3  localPos;				// the seat of the fire, vehicle axes
		Vec3  flamePos;				// where the main flame stands
		Vec3  enginePos;			// where the flames come out when the engine burns
		float age;
		float life;
		float burnAt;					// age when the vehicle burns down, < 0 = not decided
		float spread;
		float nextTick;
		float nextEmit;
		float nextExit;
		int   exitSeat;
		bool  engine;
		bool  over;						// the fire has ended, waiting only for the flames to fade
		int   stage;					// EFireStage
		float jetEnd;					// age when the column of flame ends, < 0 = none
		float nextPop;				// the next round to go off in the fire
		float detonateAt;			// age when the ammunition blows up, < 0 = it will not
		bool  vented;					// the rack went out through the blow-out panels
		int   slot[kMaxEmitters];
		int   slotKind[kMaxEmitters];
		float slotOff[kMaxEmitters];		// age to switch this emitter off, < 0 = not decided
		float slotFree[kMaxEmitters];		// age to free it, < 0 = not decided
	};

	// CXP_VEH 43: a blown up vehicle: the blast and the launch of its turret come a moment after the wreck appears
	struct SToss
	{
		EntityId vehicleId;
		EntityId shooterId;
		EntityId weaponId;
		const SFireClass* pClass;
		Vec3  blastPos;
		float wait;
		bool  blast;
		bool  blasted;
		std::set<EntityId> before;	// the pieces that lay here before
	};

	typedef std::map<string, SFireClass> TClasses;

	TClasses s_classes;
	std::list<SFire> s_fires;
	std::map<EntityId, int> s_pierces;
	std::set<std::pair<EntityId, IVehicleComponent*> > s_burntTanks;	// a tank burns once
	std::list<SToss> s_tosses;
	std::set<EntityId> s_crewed;		// CXP_VEH 39: had a living crew when it was hit
	std::set<EntityId> s_out;				// CXP_VEH 39: the mission was told it is destroyed, its damage nodes are silent
	std::set<EntityId> s_savedOut;	// the same, read from a save, until PostSerialize
	std::set<EntityId> s_vented;		// CXP_VEH 44: the rack is gone
	std::map<EntityId, float> s_crewChecks;	// when to look whether anyone is alive inside
	float s_pierceChance = 0.6f;
	float s_blastChance = 0.6f;
	bool s_loaded = false;

	string Lower(const char* str)
	{
		string r(str ? str : "");
		r.MakeLower();
		return r;
	}

	float RandomIn(const Vec2 &range)
	{
		return range.x + cry_frand() * (range.y - range.x);
	}

	void LoadBoxes(const XmlNodeRef &v, SFireClass &c, const char* cls)
	{
		for (int i = 0; i < v->getChildCount(); ++i)
		{
			XmlNodeRef node = v->getChild(i);
			if (!node)
				continue;
			if (node->isTag("Hatch"))
			{
				Vec3 pos;
				if (node->getAttr("pos", pos))
				{
					const char* hatchPart = node->getAttr("part");
					((hatchPart && !stricmp(hatchPart, "turret")) ? c.hatchTurret : c.hatchHull).push_back(pos);
				}
				continue;
			}
			const bool isAmmo = node->isTag("Ammo");
			if (!isAmmo && !node->isTag("Fuel"))
				continue;
			SBox b;
			if (!node->getAttr("min", b.min) || !node->getAttr("max", b.max))
			{
				CryLogAlways("[CXP_VEH] fire: %s: a box without min or max is skipped", cls);
				continue;
			}
			const char* part = node->getAttr("part");
			b.turret = part && !stricmp(part, "turret");
			(isAmmo ? c.ammo : c.fuel).push_back(b);
		}
	}

	void Load()
	{
		s_loaded = true;
		s_classes.clear();

		XmlNodeRef root = gEnv->pSystem->LoadXmlFile(kFile);
		if (!root)
			return;
		XmlNodeRef fire = root->findChild("Fire");
		if (!fire)
		{
			CryLogAlways("[CXP_VEH] fire: no <Fire> block in %s - vehicles do not burn", kFile);
			return;
		}
		fire->getAttr("pierceChance", s_pierceChance);
		fire->getAttr("blastChance", s_blastChance);

		for (int i = 0; i < fire->getChildCount(); ++i)
		{
			XmlNodeRef v = fire->getChild(i);
			if (!v || !v->isTag("Vehicle"))
				continue;
			const char* cls = v->getAttr("class");
			if (!cls || !cls[0])
				continue;
			SFireClass c;
			int flag = 0;
			if (v->getAttr("main", flag))
				c.mainFuel = flag != 0;
			flag = 0;
			if (v->getAttr("thin", flag))
				c.thin = flag != 0;
			v->getAttr("spread", c.spread);
			v->getAttr("life", c.life);
			v->getAttr("burn", c.burn);
			v->getAttr("pivot", c.pivot);
			flag = 0;
			if (v->getAttr("panels", flag))
				c.panels = flag != 0;
			v->getAttr("toInner", c.toInner);
			v->getAttr("toAmmo", c.toAmmo);
			v->getAttr("rackBlow", c.rackBlow);
			v->getAttr("cookoff", c.cookoff);
			v->getAttr("cookoffDelay", c.cookoffDelay);
			v->getAttr("toss", c.toss);
			v->getAttr("jetSize", c.jetSize);
			v->getAttr("blastDamage", c.blastDamage);
			if (const char* blast = v->getAttr("blast"))
				c.blastAmmo = blast;
			if (const char* gun = v->getAttr("gunAmmo"))
				c.gunAmmo = gun;
			LoadBoxes(v, c, cls);
			s_classes[Lower(cls)] = c;
		}
		CryLogAlways("[CXP_VEH] fire: %d vehicle classes loaded from %s", (int)s_classes.size(), kFile);
	}

	const SFireClass* GetClass(IVehicle* pVehicle)
	{
		if (!s_loaded)
			Load();
		TClasses::const_iterator it = s_classes.find(Lower(pVehicle->GetEntity()->GetClass()->GetName()));
		return it != s_classes.end() ? &it->second : 0;
	}

	SFire* FindFire(EntityId id)
	{
		for (std::list<SFire>::iterator it = s_fires.begin(); it != s_fires.end(); ++it)
			if (it->vehicleId == id)
				return &(*it);
		return 0;
	}

	IVehicleComponent* FindComponent(IVehicle* pVehicle, const char* name)
	{
		const int count = pVehicle->GetComponentCount();
		for (int i = 0; i < count; ++i)
		{
			IVehicleComponent* pComp = pVehicle->GetComponent(i);
			if (pComp && !stricmp(pComp->GetComponentName(), name))
				return pComp;
		}
		return 0;
	}

	// the line from + t * dir, 0 <= t <= kLineRange, in vehicle axes, against a box of a tank or a rack
	bool LineCrossesBox(const SBox &b, IVehicle* pVehicle, const Vec3 &pivot, const Vec3 &fromL, const Vec3 &dirL)
	{
		Vec3 p = fromL, d = dirL;
		if (b.turret)
		{
			IVehiclePart* pTurret = pVehicle->GetPart("turret");
			if (!pTurret)
				return false;
			const Matrix33 hullRot(pVehicle->GetEntity()->GetWorldTM());
			const Matrix33 turretRot(pTurret->GetWorldTM());
			const Matrix33 toTurret = turretRot.GetTransposed() * hullRot;
			p = toTurret * (fromL - pivot);
			d = toTurret * dirL;
		}
		float t0 = 0.0f, t1 = kLineRange;
		for (int a = 0; a < 3; ++a)
		{
			if (fabsf(d[a]) < 1e-6f)
			{
				if (p[a] < b.min[a] || p[a] > b.max[a])
					return false;
				continue;
			}
			float near_ = (b.min[a] - p[a]) / d[a];
			float far_ = (b.max[a] - p[a]) / d[a];
			if (near_ > far_)
				std::swap(near_, far_);
			t0 = max(t0, near_);
			t1 = min(t1, far_);
			if (t0 > t1)
				return false;
		}
		return true;
	}

	// a point in turret axes, in vehicle axes
	Vec3 TurretPoint(IVehicle* pVehicle, const Vec3 &pivot, const Vec3 &p)
	{
		IVehiclePart* pTurret = pVehicle->GetPart("turret");
		if (!pTurret)
			return p + pivot;
		const Matrix33 hullRot(pVehicle->GetEntity()->GetWorldTM());
		const Matrix33 turretRot(pTurret->GetWorldTM());
		return hullRot.GetTransposed() * turretRot * p + pivot;
	}

	// the middle of a box in vehicle axes
	Vec3 BoxCentre(const SBox &b, IVehicle* pVehicle, const Vec3 &pivot)
	{
		const Vec3 c = (b.min + b.max) * 0.5f;
		return b.turret ? TurretPoint(pVehicle, pivot, c) : c;
	}

	// a blast at the very place that kills the hull: the vehicle's own "Destroy" group then gives the
	// explosion, the wreck and the fire. Small radius: the damage to people comes from that group.
	void KillVehicle(IVehicle* pVehicle, const Vec3 &localPos, EntityId shooterId)
	{
		CGameRules* pGameRules = g_pGame->GetGameRules();
		if (!pGameRules || pVehicle->IsDestroyed())
			return;
		IVehicleComponent* pHull = FindComponent(pVehicle, "hull");
		const float hullHealth = (pHull && pHull->GetMaxDamage() > 0.0f) ? pHull->GetMaxDamage() : 1000.0f;
		const EntityId id = pVehicle->GetEntity()->GetId();
		const Vec3 pos = pVehicle->GetEntity()->GetWorldTM() * localPos;
		ExplosionInfo info(shooterId, id, hullHealth * 20.0f, pos, Vec3(0.0f, 0.0f, 1.0f), 0.5f, 1.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0);
		info.SetImpact(Vec3(0.0f, 0.0f, 1.0f), Vec3(0.0f, 0.0f, -1.0f), id);
		pGameRules->ServerExplosion(info);
	}

	// CXP_VEH 42: the wreck without the vanilla blast and its fireball: a hit on a module placed far below the vehicle,
	// whose group holds only Destroy, SpawnDebris and the burning of the wreck. CVehicle::OnHit ignores a destroyed vehicle.
	bool DestroyQuietly(IVehicle* pVehicle, EntityId shooterId)
	{
		IVehicleComponent* pComp = FindComponent(pVehicle, kBurnOutComponent);
		if (!pComp || pComp->GetMaxDamage() <= 0.0f || pVehicle->IsDestroyed())
			return false;
		const Vec3 pos = pVehicle->GetEntity()->GetWorldTM() * pComp->GetBounds().GetCenter();
		pVehicle->OnHit(pVehicle->GetEntity()->GetId(), shooterId, pComp->GetMaxDamage() * 4.0f, pos, 0.0f, kFireHit, false);
		return pVehicle->IsDestroyed();
	}

	// CXP_VEH 40: every flame points along its emitter Y, so Y goes up (in package 05 it lay along the vehicle)
	void Emit(SFire &f, IEntity* pEntity, const char* name, const Vec3 &localPos, const Vec3 &dir, float size, int kind)
	{
		IParticleEffect* pEffect = gEnv->p3DEngine->FindParticleEffect(name, "CXPVehicleFire");
		if (!pEffect)
			return;
		for (int k = 0; k < kMaxEmitters; ++k)
		{
			if (f.slot[k] >= 0)
				continue;
			SpawnParams params;
			params.fSizeScale = size;
			const int slot = pEntity->LoadParticleEmitter(-1, pEffect, &params);
			if (slot >= 0)
			{
				Matrix34 tm(Matrix33::CreateRotationVDir(dir.GetNormalized()));
				tm.SetTranslation(localPos);
				pEntity->SetSlotLocalTM(slot, tm);
				f.slot[k] = slot;
				f.slotKind[k] = kind;
				f.slotOff[k] = -1.0f;
				f.slotFree[k] = (kind == eFlame_OneShot) ? f.age + kEmitLife : -1.0f;
			}
			return;
		}
	}

	void FreeEmitter(SFire &f, IEntity* pEntity, int k)
	{
		if (pEntity && pEntity->IsSlotValid(f.slot[k]) && pEntity->GetParticleEmitter(f.slot[k]))
			pEntity->FreeSlot(f.slot[k]);
		f.slot[k] = -1;
	}

	void UpdateEmitters(SFire &f, IEntity* pEntity)
	{
		for (int k = 0; k < kMaxEmitters; ++k)
		{
			if (f.slot[k] < 0)
				continue;
			if (f.slotOff[k] >= 0.0f && f.age >= f.slotOff[k])
			{
				f.slotOff[k] = -1.0f;
				if (pEntity->IsSlotValid(f.slot[k]))
					if (IParticleEmitter* pEmitter = pEntity->GetParticleEmitter(f.slot[k]))
						pEmitter->Activate(false);
			}
			if (f.slotFree[k] >= 0.0f && f.age >= f.slotFree[k])
				FreeEmitter(f, pEntity, k);
		}
	}

	// the flames of this kind go out after this many seconds
	void StopFlames(SFire &f, int kind, float after)
	{
		for (int k = 0; k < kMaxEmitters; ++k)
		{
			if (f.slot[k] < 0 || f.slotKind[k] != kind || f.slotFree[k] >= 0.0f)
				continue;
			f.slotOff[k] = f.age + after;
			f.slotFree[k] = f.slotOff[k] + kFlameFade;
		}
	}

	void StartBody(SFire &f, IEntity* pEntity, const char* name)
	{
		StopFlames(f, eFlame_Body, 0.0f);
		Emit(f, pEntity, name, f.flamePos, Vec3(0.0f, 0.0f, 1.0f), 1.0f, eFlame_Body);
		if (f.engine)
			Emit(f, pEntity, kInnerEffect, f.enginePos, Vec3(0.0f, 0.0f, 1.0f), 1.0f, eFlame_Body);
	}

	// bots keep away from a burning vehicle (as the vanilla burn does)
	void SetDanger(IEntity* pEntity, bool on)
	{
		if (!gEnv->pAISystem)
			return;
		if (on)
			gEnv->pAISystem->RegisterDamageRegion(pEntity, Sphere(pEntity->GetWorldPos(), kDangerRadius));
		else
		{
			gEnv->pAISystem->RegisterDamageRegion(pEntity, Sphere(ZERO, -1.0f));
			gEnv->pAISystem->ModifySmartObjectStates(pEntity, "-Exploding");
		}
	}

	Vec3 EngineVent(IVehicle* pVehicle, IVehicleComponent* pEngine, const Vec3 &fallback)
	{
		if (IVehicleHelper* pHelper = pVehicle->GetHelper("engineSmokeOut"))
			return pHelper->GetVehicleTM().GetTranslation();
		if (pEngine)
		{
			const AABB &b = pEngine->GetBounds();
			return Vec3((b.min.x + b.max.x) * 0.5f, (b.min.y + b.max.y) * 0.5f, b.max.z);
		}
		return fallback;
	}

	void LogFire(const SFire &f, IVehicle* pVehicle, const char* what)
	{
		IEntity* pEntity = pVehicle->GetEntity();
		CryLogAlways("[CXP_VEH] fire %s (%s): %s, %.0f s after it started", pEntity->GetName(), pEntity->GetClass()->GetName(), what, f.age);
	}

	//----------------------------------------------------------------------
	// CXP_VEH 39: out of action

	int LivingCrew(IVehicle* pVehicle, bool* pPlayerInside = 0)
	{
		IActorSystem* pActors = g_pGame->GetIGameFramework()->GetIActorSystem();
		const int seats = (int)pVehicle->GetSeatCount();
		int living = 0;
		for (int i = 1; i <= seats; ++i)
		{
			IVehicleSeat* pSeat = pVehicle->GetSeatById(i);
			const EntityId id = pSeat ? pSeat->GetPassenger() : 0;
			IActor* pActor = id ? pActors->GetActor(id) : 0;
			if (!pActor)
				continue;
			if (pPlayerInside && pActor->IsPlayer())
				*pPlayerInside = true;
			if (pActor->GetHealth() > 0)
				++living;
		}
		return living;
	}

	// The level logic waits for the output Destroyed of Vehicle:VehicleDamage. A broadcast of eVE_Destroyed is not an
	// option: every seat would then kill its living passenger. So the output is fired on these nodes only, and they
	// stop listening to this vehicle: 34 of the 180 links in the campaign would run twice on a second Destroyed.
	int VisitDamageNodes(IVehicle* pVehicle, int op)
	{
		const EntityId vehicleId = pVehicle->GetEntity()->GetId();
		int done = 0;
		IEntityItPtr pIt = gEnv->pEntitySystem->GetEntityIterator();
		pIt->MoveFirst();
		while (IEntity* pGraphEntity = pIt->Next())
		{
			IEntityFlowGraphProxy* pProxy = static_cast<IEntityFlowGraphProxy*>(pGraphEntity->GetProxy(ENTITY_PROXY_FLOWGRAPH));
			IFlowGraph* pGraph = pProxy ? pProxy->GetFlowGraph() : 0;
			if (!pGraph)
				continue;
			IFlowNodeIteratorPtr pNodes = pGraph->CreateNodeIterator();
			TFlowNodeId nodeId;
			while (IFlowNodeData* pData = pNodes->Next(nodeId))
			{
				const char* type = pGraph->GetNodeTypeName(nodeId);
				if (!type || stricmp(type, kDamageNode))
					continue;
				EntityId target = pGraph->GetEntityId(nodeId);
				if (target == (EntityId)EFLOWNODE_ENTITY_ID_GRAPH1)
					target = pGraph->GetGraphEntity(0);
				else if (target == (EntityId)EFLOWNODE_ENTITY_ID_GRAPH2)
					target = pGraph->GetGraphEntity(1);
				if (target != vehicleId)
					continue;
				IVehicleEventListener* pListener = dynamic_cast<IVehicleEventListener*>(pData->GetNode());
				if (!pListener)
					continue;
				if (op == eNode_Restore)
				{
					pVehicle->RegisterVehicleEventListener(pListener, "CXPVehicleOut");
					++done;
					continue;
				}
				if (op == eNode_Fire)
				{
					SFlowNodeConfig config;
					pData->GetConfiguration(config);
					for (int p = 0; config.pOutputPorts && config.pOutputPorts[p].name; ++p)
					{
						if (stricmp(config.pOutputPorts[p].name, "Destroyed"))
							continue;
						pGraph->ActivatePort(SFlowAddress(nodeId, (TFlowPortId)p, true), true);
						break;
					}
				}
				pVehicle->UnregisterVehicleEventListener(pListener);
				++done;
			}
		}
		return done;
	}

	// a vehicle that had a crew and is finished: the missions count it as destroyed. Not with the player inside.
	void MarkOut(IVehicle* pVehicle, const char* why)
	{
		if (!g_pGameCVars->g_cxpVehicleOut || pVehicle->IsDestroyed())
			return;
		IEntity* pEntity = pVehicle->GetEntity();
		const EntityId id = pEntity->GetId();
		if (s_crewed.find(id) == s_crewed.end() || s_out.find(id) != s_out.end())
			return;
		bool player = false;
		LivingCrew(pVehicle, &player);
		if (player)
			return;
		s_out.insert(id);
		const int nodes = VisitDamageNodes(pVehicle, eNode_Fire);
		CryLogAlways("[CXP_VEH] out of action %s (%s): %s; mission nodes told it is destroyed: %d", pEntity->GetName(), pEntity->GetClass()->GetName(), why, nodes);
	}

	void UpdateCrewChecks()
	{
		const float now = gEnv->pTimer->GetCurrTime();
		IVehicleSystem* pVehicles = g_pGame->GetIGameFramework()->GetIVehicleSystem();
		for (std::map<EntityId, float>::iterator it = s_crewChecks.begin(); it != s_crewChecks.end();)
		{
			if (now < it->second)
			{
				++it;
				continue;
			}
			IVehicle* pVehicle = pVehicles->GetVehicle(it->first);
			if (pVehicle && !pVehicle->IsDestroyed() && LivingCrew(pVehicle) == 0)
				MarkOut(pVehicle, "nobody is alive inside");
			s_crewChecks.erase(it++);
		}
	}

	//----------------------------------------------------------------------
	// CXP_VEH 43: the blast of the ammunition and the turret

	void CollectPieces(std::set<EntityId> &out)
	{
		IEntityClass* pPiece = gEnv->pEntitySystem->GetClassRegistry()->FindClass(kPieceClass);
		if (!pPiece)
			return;
		IEntityItPtr pIt = gEnv->pEntitySystem->GetEntityIterator();
		pIt->MoveFirst();
		while (IEntity* pEntity = pIt->Next())
			if (pEntity->GetClass() == pPiece)
				out.insert(pEntity->GetId());
	}

	// the vanilla SpawnDebris has already made the turret and the gun separate bodies; they get one common launch
	void TossPieces(const SToss &t, IVehicle* pVehicle)
	{
		IEntityClass* pPiece = gEnv->pEntitySystem->GetClassRegistry()->FindClass(kPieceClass);
		if (!pPiece || t.pClass->toss.y <= 0.0f)
			return;
		const Vec3 centre = pVehicle->GetEntity()->GetWorldPos();
		const float up = RandomIn(t.pClass->toss);
		const float lean = up * (0.06f + 0.16f * cry_frand());
		const float heading = cry_frand() * gf_PI2;
		const Vec3 v(cos_tpl(heading) * lean, sin_tpl(heading) * lean, up);
		const Vec3 spin = Vec3(cry_frand() - 0.5f, cry_frand() - 0.5f, cry_frand() - 0.5f).GetNormalized() * (0.8f + 1.2f * cry_frand());

		int pieces = 0;
		IEntityItPtr pIt = gEnv->pEntitySystem->GetEntityIterator();
		pIt->MoveFirst();
		while (IEntity* pEntity = pIt->Next())
		{
			if (pEntity->GetClass() != pPiece || t.before.find(pEntity->GetId()) != t.before.end())
				continue;
			if ((pEntity->GetWorldPos() - centre).GetLengthSquared() > kPieceRange * kPieceRange)
				continue;
			IPhysicalEntity* pPhysics = pEntity->GetPhysics();
			if (!pPhysics)
				continue;
			pe_action_awake awake;
			awake.bAwake = 1;
			pPhysics->Action(&awake);
			pe_action_set_velocity velocity;
			velocity.v = v + Vec3(cry_frand() - 0.5f, cry_frand() - 0.5f, cry_frand() - 0.5f);
			velocity.w = spin * (0.8f + 0.4f * cry_frand());
			pPhysics->Action(&velocity);
			++pieces;
		}
		CryLogAlways("[CXP_VEH] fire %s: the turret goes up at %.1f m/s (about %.0f m), pieces launched: %d", pVehicle->GetEntity()->GetName(), up, up * up / 19.6f, pieces);
	}

	// through a projectile of its own class: the blast and the fragments work as for any other ammunition
	void Blast(const SToss &t)
	{
		const SFireClass &c = *t.pClass;
		IEntityClass* pAmmo = c.blastAmmo.empty() ? 0 : gEnv->pEntitySystem->GetClassRegistry()->FindClass(c.blastAmmo.c_str());
		CProjectile* pBlast = pAmmo ? g_pGame->GetWeaponSystem()->SpawnAmmo(pAmmo, false) : 0;
		if (pBlast)
		{
			// the weapon is the gun of the vehicle: the hit script reads hit.weapon.weapon when a helmet takes a fragment
			pBlast->SetParams(t.shooterId, 0, t.weaponId, 0, c.blastDamage, 0);
			pBlast->Explode(true, false, t.blastPos, Vec3(0.0f, 0.0f, -1.0f));
			return;
		}
		CryLogAlways("[CXP_VEH] fire: blast ammo '%s' not found - the numbers of the vanilla tank blast are used", c.blastAmmo.c_str());
		if (CGameRules* pGameRules = g_pGame->GetGameRules())
		{
			ExplosionInfo info(t.shooterId, t.vehicleId, 500.0f, t.blastPos, Vec3(0.0f, 0.0f, 1.0f), 5.0f, 10.0f, 2.2f, 3.0f, 0.0f, 4000.0f, 0.0f, 0);
			pGameRules->ServerExplosion(info);
		}
	}

	void UpdateTosses(float dt)
	{
		IVehicleSystem* pVehicles = g_pGame->GetIGameFramework()->GetIVehicleSystem();
		for (std::list<SToss>::iterator it = s_tosses.begin(); it != s_tosses.end();)
		{
			it->wait -= dt;
			if (it->wait > 0.0f)
			{
				++it;
				continue;
			}
			IVehicle* pVehicle = pVehicles->GetVehicle(it->vehicleId);
			if (!pVehicle || it->wait < -2.0f)
			{
				it = s_tosses.erase(it);
				continue;
			}
			if (!pVehicle->IsDestroyed())
			{
				++it;			// the blast of KillVehicle is queued
				continue;
			}
			if (it->blast && !it->blasted)
			{
				it->blasted = true;
				Blast(*it);
				it->wait = 0.08f;	// the launch comes after the push of the blast and replaces it
				++it;
				continue;
			}
			if (g_pGameCVars->g_cxpVehicleToss)
				TossPieces(*it, pVehicle);
			it = s_tosses.erase(it);
		}
	}

	//----------------------------------------------------------------------
	// CXP_VEH 40-41, 44: the stages

	void EndFire(SFire &f, IEntity* pEntity, bool wreck)
	{
		f.over = true;
		SetDanger(pEntity, false);
		StopFlames(f, eFlame_Jet, 0.0f);
		if (!wreck)
		{
			StopFlames(f, eFlame_Body, 0.0f);
			return;
		}
		// a wreck made without the vanilla fireball keeps burning
		bool burning = false;
		for (int k = 0; k < kMaxEmitters; ++k)
			burning = burning || (f.slot[k] >= 0 && f.slotKind[k] == eFlame_Body && f.slotFree[k] < 0.0f);
		if (!burning)
			Emit(f, pEntity, kRackEffect, f.flamePos, Vec3(0.0f, 0.0f, 1.0f), 1.0f, eFlame_Body);
		StopFlames(f, eFlame_Body, RandomIn(kWreckBurn));
	}

	// a round going off in the fire: a burst of sparks out of a hatch
	void CookoffPop(const SFire &f, IVehicle* pVehicle, float scale)
	{
		IParticleEffect* pEffect = gEnv->p3DEngine->FindParticleEffect(kPopEffect, "CXPVehicleFire");
		if (!pEffect)
			return;
		const SFireClass &c = *f.pClass;
		Vec3 local = f.flamePos;
		const int hatches = (int)(c.hatchTurret.size() + c.hatchHull.size());
		if (hatches > 0)
		{
			const int i = min(hatches - 1, (int)(cry_frand() * hatches));
			local = (i < (int)c.hatchTurret.size()) ? TurretPoint(pVehicle, c.pivot, c.hatchTurret[i]) : c.hatchHull[i - c.hatchTurret.size()];
		}
		const Matrix34 &tm = pVehicle->GetEntity()->GetWorldTM();
		pEffect->Spawn(true, IParticleEffect::ParticleLoc(tm * local, tm.GetColumn2(), scale));
	}

	void Detonate(SFire &f, IVehicle* pVehicle, IEntity* pEntity)
	{
		const SFireClass &c = *f.pClass;
		CookoffPop(f, pVehicle, 1.3f);
		SToss t;
		t.vehicleId = pEntity->GetId();
		t.shooterId = f.shooterId;
		t.weaponId = pVehicle->GetWeaponCount() > 0 ? pVehicle->GetWeaponId(0) : 0;
		t.pClass = &c;
		t.wait = 0.0f;
		t.blasted = false;
		CollectPieces(t.before);

		// over the roof above the rack: inside the hull the blast would be stopped by the hull itself
		AABB bounds;
		pEntity->GetLocalBounds(bounds);
		Vec3 centre = c.ammo.empty() ? f.localPos : BoxCentre(c.ammo[0], pVehicle, c.pivot);
		centre.z = bounds.max.z + 0.2f;
		t.blastPos = pEntity->GetWorldTM() * centre;

		t.blast = DestroyQuietly(pVehicle, f.shooterId);
		if (!t.blast)
			KillVehicle(pVehicle, f.localPos, f.shooterId);
		s_tosses.push_back(t);

		LogFire(f, pVehicle, t.blast ? "THE AMMUNITION BLEW UP" : "the ammunition blew up with the vanilla blast (no cxpBurnOut module)");
		StartBody(f, pEntity, kInfernoEffect);
		EndFire(f, pEntity, true);
	}

	void KnockOut(IVehicle* pVehicle, const SFireClass &c)
	{
		if (IVehicleMovement* pMovement = pVehicle->GetMovement())
			pMovement->DisableEngine(true);
		if (!c.gunAmmo.empty())
			if (IEntityClass* pAmmo = gEnv->pEntitySystem->GetClassRegistry()->FindClass(c.gunAmmo.c_str()))
				pVehicle->SetAmmoCount(pAmmo, 0);
	}

	void EnterInner(SFire &f, IVehicle* pVehicle, IEntity* pEntity)
	{
		const SFireClass &c = *f.pClass;
		f.stage = eStage_Inner;
		// the flames come out above the nearest inner tank
		const SBox* pBest = 0;
		float bestDist = 1e9f;
		for (size_t i = 0; i < c.fuel.size(); ++i)
		{
			const float dist = (BoxCentre(c.fuel[i], pVehicle, c.pivot) - f.localPos).GetLengthSquared();
			if (dist < bestDist)
			{
				bestDist = dist;
				pBest = &c.fuel[i];
			}
		}
		if (pBest)
		{
			f.localPos = BoxCentre(*pBest, pVehicle, c.pivot);
			f.localPos.z = max(f.localPos.z, pBest->max.z + 0.35f);
			f.flamePos = f.localPos;
		}
		f.life = max(f.life, f.age + RandomIn(c.life));
		StartBody(f, pEntity, kInnerEffect);
		LogFire(f, pVehicle, "the fire is at the inner fuel tanks, the flames grow");
	}

	void EnterAmmo(SFire &f, IVehicle* pVehicle, IEntity* pEntity)
	{
		const SFireClass &c = *f.pClass;
		f.stage = eStage_Ammo;
		const Vec3 up(0.0f, 0.0f, 1.0f);

		// the flame goes out where the armour has holes: the hatches, or the panels over the rack
		for (size_t i = 0; i < c.hatchTurret.size(); ++i)
			Emit(f, pEntity, kJetEffect, TurretPoint(pVehicle, c.pivot, c.hatchTurret[i]), up, c.jetSize, eFlame_Jet);
		for (size_t i = 0; i < c.hatchHull.size(); ++i)
			Emit(f, pEntity, kJetEffect, c.hatchHull[i], up, c.jetSize, eFlame_Jet);
		if (!c.ammo.empty())
		{
			const SBox &b = c.ammo[0];
			const Vec3 top((b.min.x + b.max.x) * 0.5f, (b.min.y + b.max.y) * 0.5f, b.max.z + (b.turret ? 0.1f : 0.7f));
			f.flamePos = b.turret ? TurretPoint(pVehicle, c.pivot, top) : top;
			if (c.hatchTurret.empty() && c.hatchHull.empty())
				Emit(f, pEntity, kJetEffect, f.flamePos, up, c.jetSize, eFlame_Jet);
		}

		if (c.panels && g_pGameCVars->g_cxpVehiclePanels)
		{
			f.vented = true;
			s_vented.insert(pEntity->GetId());
			f.jetEnd = f.age + RandomIn(kVentTime);
			f.detonateAt = -1.0f;
			KnockOut(pVehicle, c);
			LogFire(f, pVehicle, "the ammunition goes out through the blow-out panels, the tank is knocked out");
			MarkOut(pVehicle, "the ammunition burned out through the panels");
			return;
		}

		StartBody(f, pEntity, kRackEffect);
		if (cry_frand() < kBarrelChance)
		{
			if (IVehicleHelper* pMuzzle = pVehicle->GetHelper("cannonOut"))
			{
				const Matrix34 tm = pMuzzle->GetVehicleTM();
				Emit(f, pEntity, kJetEffect, tm.GetTranslation(), tm.GetColumn1(), kBarrelSize, eFlame_Jet);
			}
		}
		f.jetEnd = f.age + RandomIn(kJetTime);
		f.detonateAt = (cry_frand() < c.cookoff) ? f.age + RandomIn(c.cookoffDelay) : -1.0f;
		if (f.burnAt < 0.0f)
			f.burnAt = f.age + RandomIn(c.burn);
		if (f.detonateAt >= 0.0f)
			f.burnAt = max(f.burnAt, f.detonateAt + 0.5f);
		CryLogAlways("[CXP_VEH] fire %s (%s): THE AMMUNITION BURNS, %s, it burns down in %.0f s", pEntity->GetName(), pEntity->GetClass()->GetName(),
			f.detonateAt >= 0.0f ? "it will blow up" : "it will not blow up", f.burnAt - f.age);
		MarkOut(pVehicle, "the ammunition is burning");
	}

	void RaiseStage(SFire &f, IVehicle* pVehicle, IEntity* pEntity, int stage)
	{
		if (!g_pGameCVars->g_cxpVehicleFireStages)
			return;
		// the rack of a tank with panels is walled off from the hull: its fire does not start in the fuel
		const bool panels = f.pClass->panels && g_pGameCVars->g_cxpVehiclePanels;
		if (stage >= eStage_Inner && f.stage < eStage_Inner && !(panels && stage >= eStage_Ammo))
			EnterInner(f, pVehicle, pEntity);
		if (stage >= eStage_Ammo && f.stage < eStage_Ammo)
			EnterAmmo(f, pVehicle, pEntity);
	}

	SFire* Ignite(IVehicle* pVehicle, const SFireClass &c, const Vec3 &localPos, EntityId shooterId, const char* why, bool sure, float spreadScale, float firstEmit, int stage)
	{
		if (pVehicle->IsDestroyed())
			return 0;
		IEntity* pEntity = pVehicle->GetEntity();
		const EntityId id = pEntity->GetId();
		if (LivingCrew(pVehicle) > 0)
			s_crewed.insert(id);

		SFire* pFire = FindFire(id);
		if (pFire && !pFire->over)
		{
			// it burns already: a worse cause can only make it worse
			pFire->spread = max(pFire->spread, c.spread * spreadScale);
			if (sure && pFire->burnAt < 0.0f)
			{
				pFire->burnAt = pFire->age + RandomIn(c.burn);
				CryLogAlways("[CXP_VEH] fire %s (%s): %s, it will burn down in %.0f s", pEntity->GetName(), pEntity->GetClass()->GetName(), why, pFire->burnAt - pFire->age);
			}
			RaiseStage(*pFire, pVehicle, pEntity, stage);
			return pFire;
		}

		if (!pFire)
		{
			s_fires.push_back(SFire());
			pFire = &s_fires.back();
			for (int k = 0; k < kMaxEmitters; ++k)
			{
				pFire->slot[k] = -1;
				pFire->slotKind[k] = eFlame_OneShot;
				pFire->slotOff[k] = -1.0f;
				pFire->slotFree[k] = -1.0f;
			}
			pFire->age = 0.0f;
		}
		SFire &f = *pFire;
		const float start = f.age;	// an old fire that is fading keeps its clock for the emitters
		f.vehicleId = id;
		f.shooterId = shooterId;
		f.pClass = &c;
		f.localPos = localPos;
		f.flamePos = localPos;
		f.enginePos = localPos;
		f.life = start + RandomIn(c.life);
		f.burnAt = (sure || c.mainFuel) ? start + RandomIn(c.burn) : -1.0f;
		f.spread = c.spread * spreadScale;
		f.nextTick = start + kTick;
		f.nextEmit = start + firstEmit;
		f.nextExit = start + kExitFirst + cry_frand() * 0.6f;
		f.exitSeat = 1;
		f.engine = false;
		f.over = false;
		f.stage = eStage_Outer;
		f.jetEnd = -1.0f;
		f.nextPop = 0.0f;
		f.detonateAt = -1.0f;
		f.vented = false;

		if (gEnv->pAISystem && !pVehicle->IsFlipped())
			gEnv->pAISystem->ModifySmartObjectStates(pEntity, "Exploding");
		SetDanger(pEntity, true);

		if (f.burnAt >= 0.0f)
			CryLogAlways("[CXP_VEH] fire %s (%s): %s at %.1f,%.1f,%.1f, it will burn down in %.0f s", pEntity->GetName(), pEntity->GetClass()->GetName(), why, localPos.x, localPos.y, localPos.z, f.burnAt - start);
		else
			CryLogAlways("[CXP_VEH] fire %s (%s): %s at %.1f,%.1f,%.1f, burns for %.0f s unless it reaches the engine (%.0f%% per second)", pEntity->GetName(), pEntity->GetClass()->GetName(), why, localPos.x, localPos.y, localPos.z, f.life - start, f.spread * 100.0f);

		RaiseStage(f, pVehicle, pEntity, stage);
		return pFire;
	}

	// the fire touches the modules around it; the hull is the vehicle itself and goes with the burn-down
	void BurnModules(SFire &f, IVehicle* pVehicle)
	{
		const Matrix34 &tm = pVehicle->GetEntity()->GetWorldTM();
		const int count = pVehicle->GetComponentCount();
		for (int i = 0; i < count; ++i)
		{
			IVehicleComponent* pComp = pVehicle->GetComponent(i);
			if (!pComp || pComp->GetMaxDamage() <= 0.0f)
				continue;
			const char* name = pComp->GetComponentName();
			if (!stricmp(name, "hull"))
				continue;
			const AABB &b = pComp->GetBounds();
			if ((b.max - b.min).GetLengthSquared() < 0.01f || b.GetDistanceSqr(f.localPos) > kReach * kReach)
				continue;
			const float cap = (f.engine && !stricmp(name, "engine")) ? 1.0f : kModuleCap;
			if (pComp->GetDamageRatio() >= cap)
				continue;
			CXPVehicleFire::HitModule(pVehicle, f.shooterId, pComp->GetMaxDamage() * kTickRatio, tm * b.GetCenter());
		}
	}

	void ReachEngine(SFire &f, IVehicle* pVehicle, IEntity* pEntity)
	{
		f.engine = true;
		if (f.burnAt < 0.0f)
			f.burnAt = f.age + RandomIn(f.pClass->burn);
		IVehicleComponent* pEngine = FindComponent(pVehicle, "engine");
		f.enginePos = EngineVent(pVehicle, pEngine, f.localPos);
		if (pEngine && pEngine->GetMaxDamage() > 0.0f && pEngine->GetDamageRatio() < kEngineBurning)
		{
			CXPVehicleFire::HitModule(pVehicle, f.shooterId, (kEngineBurning - pEngine->GetDamageRatio()) * pEngine->GetMaxDamage(),
				pVehicle->GetEntity()->GetWorldTM() * pEngine->GetBounds().GetCenter());
		}
		if (pEngine)
			f.localPos = pEngine->GetBounds().GetCenter();
		if (f.stage != eStage_Outer)
			Emit(f, pEntity, kInnerEffect, f.enginePos, Vec3(0.0f, 0.0f, 1.0f), 1.0f, eFlame_Body);
		LogFire(f, pVehicle, "the fire reached the engine");
		MarkOut(pVehicle, "the engine is on fire");
	}

	// the bots inside get out one by one, by the same signal the vanilla tank AI uses
	void BailOutNext(SFire &f, IVehicle* pVehicle)
	{
		IActorSystem* pActors = g_pGame->GetIGameFramework()->GetIActorSystem();
		const int seats = (int)pVehicle->GetSeatCount();
		while (f.exitSeat <= seats)
		{
			IVehicleSeat* pSeat = pVehicle->GetSeatById(f.exitSeat++);
			const EntityId id = pSeat ? pSeat->GetPassenger() : 0;
			CActor* pActor = id ? static_cast<CActor*>(pActors->GetActor(id)) : 0;
			if (!pActor || pActor->IsPlayer() || pActor->GetHealth() <= 0)
				continue;
			IAIObject* pAI = pActor->GetEntity()->GetAI();
			if (!pAI || !gEnv->pAISystem)
				continue;
			gEnv->pAISystem->SendSignal(SIGNALFILTER_SENDER, 1, "EXIT_VEHICLE_STAND", pAI);
			CryLogAlways("[CXP_VEH] fire %s: %s bails out", pVehicle->GetEntity()->GetName(), pActor->GetEntity()->GetName());
			MarkOut(pVehicle, "the crew is getting out");
			return;
		}
	}

	// not an explosion and not "fire": CVehicleSeat::ProcessPassengerDamage lets it through to closed seats.
	// No shooter: this is the fire, and SinglePlayer.lua only knocks down a friend of the shooter.
	void BurnCrew(IVehicle* pVehicle)
	{
		CGameRules* pGameRules = g_pGame->GetGameRules();
		const int type = pGameRules ? pGameRules->GetHitTypeId(kFireHit) : 0;
		if (!type)
			return;
		IActorSystem* pActors = g_pGame->GetIGameFramework()->GetIActorSystem();
		const int seats = (int)pVehicle->GetSeatCount();
		for (int i = 1; i <= seats; ++i)
		{
			IVehicleSeat* pSeat = pVehicle->GetSeatById(i);
			const EntityId id = pSeat ? pSeat->GetPassenger() : 0;
			IActor* pActor = id ? pActors->GetActor(id) : 0;
			if (!pActor || pActor->GetHealth() <= 0)
				continue;
			HitInfo hit(0, id, 0, -1, 0.0f, -1, -1, type, pActor->GetEntity()->GetWorldPos(), Vec3(0.0f, 0.0f, 1.0f), Vec3(0.0f, 0.0f, -1.0f));
			hit.damage = kRackFireDamage;
			pGameRules->ServerHit(hit);
		}
	}

	// true = this fire is over and all its flames have faded
	bool UpdateFire(SFire &f, IVehicle* pVehicle, IEntity* pEntity, float dt)
	{
		f.age += dt;
		UpdateEmitters(f, pEntity);

		if (!f.over && pVehicle->IsDestroyed())
			EndFire(f, pEntity, false);	// something else finished it, with the vanilla blast and fireball

		if (!f.over)
		{
			const SFireClass &c = *f.pClass;
			if (f.stage == eStage_Outer && f.age >= f.nextEmit)
			{
				f.nextEmit = f.age + kEmitPeriod;
				Emit(f, pEntity, kFireEffect, f.localPos, Vec3(0.0f, 0.0f, 1.0f), 1.0f, eFlame_OneShot);
				if (f.engine)
					Emit(f, pEntity, kFireEffect, f.enginePos, Vec3(0.0f, 0.0f, 1.0f), 1.0f, eFlame_OneShot);
			}
			if (f.age >= f.nextExit)
			{
				f.nextExit = f.age + kExitNext;
				BailOutNext(f, pVehicle);
			}
			if (f.age >= f.nextTick)
			{
				f.nextTick += kTick;
				SetDanger(pEntity, true);
				BurnModules(f, pVehicle);
				// a rack that vented through its panels burns behind an armoured door and does not reach the engine
				if (!f.engine && !f.vented && cry_frand() < f.spread)
					ReachEngine(f, pVehicle, pEntity);
				if (g_pGameCVars->g_cxpVehicleFireStages)
				{
					if (f.stage == eStage_Outer && !c.fuel.empty() && cry_frand() < c.toInner)
						EnterInner(f, pVehicle, pEntity);
					else if (f.stage == eStage_Inner && !c.ammo.empty() && g_pGameCVars->g_cxpVehicleCookoff
						&& s_vented.find(f.vehicleId) == s_vented.end() && cry_frand() < c.toAmmo)
						EnterAmmo(f, pVehicle, pEntity);
				}
				if (f.stage >= eStage_Ammo && !f.vented)
					BurnCrew(pVehicle);
			}
			if (f.jetEnd >= 0.0f && f.age >= f.nextPop)
			{
				f.nextPop = f.age + 0.8f + cry_frand() * 2.4f;
				CookoffPop(f, pVehicle, 0.6f);
			}
			if (f.jetEnd >= 0.0f && f.age >= f.jetEnd)
			{
				f.jetEnd = -1.0f;
				StopFlames(f, eFlame_Jet, 0.0f);
				if (f.vented)
				{
					// the rack is empty; what is left burns on only if the engine caught fire
					if (f.burnAt < 0.0f)
						f.life = f.age;
				}
				else
				{
					f.stage = eStage_Inferno;
					Emit(f, pEntity, kInfernoEffect, f.flamePos, Vec3(0.0f, 0.0f, 1.0f), 1.0f, eFlame_Body);
					LogFire(f, pVehicle, "the column of flame is over, the whole vehicle burns harder");
				}
			}
			if (f.detonateAt >= 0.0f && f.age >= f.detonateAt)
			{
				f.detonateAt = -1.0f;
				Detonate(f, pVehicle, pEntity);
			}
			else if (f.burnAt >= 0.0f && f.age >= f.burnAt)
			{
				LogFire(f, pVehicle, "burned down");
				// a vehicle with ammunition that did not blow up leaves no blast; a truck's main fuel tank does
				const bool quiet = !c.ammo.empty() && g_pGameCVars->g_cxpVehicleCookoff && DestroyQuietly(pVehicle, f.shooterId);
				if (!quiet)
					KillVehicle(pVehicle, f.localPos, f.shooterId);
				EndFire(f, pEntity, quiet);
			}
			else if (f.burnAt < 0.0f && f.age >= f.life)
			{
				EndFire(f, pEntity, false);
				LogFire(f, pVehicle, "the fire died out, the vehicle survived");
			}
		}

		if (!f.over)
			return false;
		for (int k = 0; k < kMaxEmitters; ++k)
			if (f.slot[k] >= 0)
				return false;
		return true;
	}
}

//------------------------------------------------------------------------
void CXPVehicleFire::Reset(bool afterLoad)
{
	IVehicleSystem* pVehicles = g_pGame->GetIGameFramework()->GetIVehicleSystem();
	for (std::list<SFire>::iterator it = s_fires.begin(); it != s_fires.end(); ++it)
	{
		IEntity* pEntity = gEnv->pEntitySystem->GetEntity(it->vehicleId);
		if (pEntity && pVehicles && pVehicles->GetVehicle(it->vehicleId))
		{
			for (int k = 0; k < kMaxEmitters; ++k)
				if (it->slot[k] >= 0)
					FreeEmitter(*it, pEntity, k);
			SetDanger(pEntity, false);
		}
	}
	s_fires.clear();
	s_pierces.clear();
	s_burntTanks.clear();
	s_tosses.clear();
	s_crewed.clear();
	s_vented.clear();
	s_crewChecks.clear();

	if (!afterLoad)
	{
		s_out.clear();
		s_savedOut.clear();
		return;
	}

	// a loaded save: the vehicles silenced before it are back in play, those silenced in it stay silent
	if (pVehicles)
	{
		for (std::set<EntityId>::const_iterator it = s_out.begin(); it != s_out.end(); ++it)
			if (IVehicle* pVehicle = pVehicles->GetVehicle(*it))
				VisitDamageNodes(pVehicle, eNode_Restore);
		for (std::set<EntityId>::const_iterator it = s_savedOut.begin(); it != s_savedOut.end(); ++it)
			if (IVehicle* pVehicle = pVehicles->GetVehicle(*it))
				VisitDamageNodes(pVehicle, eNode_Silence);
	}
	s_out = s_savedOut;
	s_savedOut.clear();
}

//------------------------------------------------------------------------
void CXPVehicleFire::Serialize(TSerialize ser)
{
	if (!ser.BeginOptionalGroup("CXPVehicleOut", true))
		return;		// a save made before this package
	int count = (int)s_out.size();
	ser.Value("count", count);
	if (ser.IsWriting())
	{
		int i = 0;
		for (std::set<EntityId>::const_iterator it = s_out.begin(); it != s_out.end(); ++it, ++i)
		{
			char key[16];
			_snprintf(key, sizeof(key), "id%d", i);
			key[sizeof(key) - 1] = 0;
			EntityId id = *it;
			ser.Value(key, id);
		}
	}
	else
	{
		s_savedOut.clear();
		for (int i = 0; i < count; ++i)
		{
			char key[16];
			_snprintf(key, sizeof(key), "id%d", i);
			key[sizeof(key) - 1] = 0;
			EntityId id = 0;
			ser.Value(key, id);
			if (id)
				s_savedOut.insert(id);
		}
	}
	ser.EndGroup();
}

//------------------------------------------------------------------------
void CXPVehicleFire::Update()
{
	if (!gEnv->bServer)
		return;

	const float dt = gEnv->pTimer->GetFrameTime();
	if (!s_crewChecks.empty())
		UpdateCrewChecks();
	if (!s_tosses.empty())
		UpdateTosses(dt);
	if (s_fires.empty())
		return;

	IVehicleSystem* pVehicles = g_pGame->GetIGameFramework()->GetIVehicleSystem();
	for (std::list<SFire>::iterator it = s_fires.begin(); it != s_fires.end();)
	{
		IEntity* pEntity = gEnv->pEntitySystem->GetEntity(it->vehicleId);
		IVehicle* pVehicle = pEntity ? pVehicles->GetVehicle(it->vehicleId) : 0;
		if (!pVehicle || UpdateFire(*it, pVehicle, pEntity, dt))
			it = s_fires.erase(it);
		else
			++it;
	}
}

//------------------------------------------------------------------------
void CXPVehicleFire::NoteCrew(IVehicle* pVehicle)
{
	if (!pVehicle || !gEnv->bServer || LivingCrew(pVehicle) <= 0)
		return;
	const EntityId id = pVehicle->GetEntity()->GetId();
	s_crewed.insert(id);
	s_crewChecks[id] = gEnv->pTimer->GetCurrTime() + kCrewCheck;
}

//------------------------------------------------------------------------
void CXPVehicleFire::HitModule(IVehicle* pVehicle, EntityId shooterId, float damage, const Vec3 &worldPos)
{
	// CVehicle::OnHit lands on every module whose box holds the point, the hull too, and the turret and the tracks pass
	// a share to the hull. The hull is the life of the whole vehicle: it does not pay for a module, and in parts small
	// enough that its Destroy group cannot fire on the way.
	IVehicleComponent* pHull = FindComponent(pVehicle, "hull");
	if (pHull && pHull->GetMaxDamage() <= 0.0f)
		pHull = 0;
	const float hullRatio = pHull ? pHull->GetDamageRatio() : 0.0f;
	const int parts = pHull ? max(1, (int)ceilf(damage * 2.0f / (pHull->GetMaxDamage() * 0.9f))) : 1;
	const EntityId id = pVehicle->GetEntity()->GetId();
	for (int i = 0; i < parts && !pVehicle->IsDestroyed(); ++i)
	{
		if (pHull)
			pHull->SetDamageRatio(0.0f);
		pVehicle->OnHit(id, shooterId, damage / parts, worldPos, 0.0f, kFireHit, false);
	}
	if (pHull && !pVehicle->IsDestroyed())
		pHull->SetDamageRatio(hullRatio);
}

//------------------------------------------------------------------------
bool CXPVehicleFire::OnFuelBurning(IVehicle* pVehicle, IVehicleComponent* pComponent, EntityId shooterId)
{
	if (!gEnv->bServer || !pVehicle || !pComponent)
		return false;
	if (!strstr(Lower(pComponent->GetComponentName()).c_str(), "fuel"))
		return false;
	const SFireClass* pClass = GetClass(pVehicle);
	if (!pClass)
		return false;

	if (!g_pGameCVars->g_cxpVehicleFire)
	{
		// as before this package: the main tank of a truck blows it up at once
		if (pClass->mainFuel)
			KillVehicle(pVehicle, pComponent->GetBounds().GetCenter(), shooterId);
		return false;
	}

	if (!s_burntTanks.insert(std::make_pair(pVehicle->GetEntity()->GetId(), pComponent)).second)
		return true;		// this tank has already burned

	const AABB &b = pComponent->GetBounds();
	const Vec3 seat((b.min.x + b.max.x) * 0.5f, (b.min.y + b.max.y) * 0.5f, b.max.z);
	// the Effect behaviour of the tank shows the first flames, the module takes over before they end
	Ignite(pVehicle, *pClass, seat, shooterId, "a fuel tank caught fire", pClass->mainFuel, 1.0f, 6.0f, eStage_Outer);
	return true;
}

//------------------------------------------------------------------------
void CXPVehicleFire::OnExplosion(const ExplosionInfo &ex, const std::map<IEntity*, float> &affected)
{
	if (!g_pGameCVars->g_cxpVehicleFire || affected.empty() || ex.radius <= 0.0f)
		return;

	IVehicleSystem* pVehicles = g_pGame->GetIGameFramework()->GetIVehicleSystem();
	for (std::map<IEntity*, float>::const_iterator it = affected.begin(); it != affected.end(); ++it)
	{
		IEntity* pEntity = it->first;
		IVehicle* pVehicle = pEntity ? pVehicles->GetVehicle(pEntity->GetId()) : 0;
		if (!pVehicle || pVehicle->IsDestroyed())
			continue;
		const SFireClass* pClass = GetClass(pVehicle);
		if (!pClass || !pClass->thin || pClass->fuel.empty())
			continue;
		const SFire* pFire = FindFire(pEntity->GetId());
		if (pFire && !pFire->over)
			continue;

		// the nearest inner tank this blast reaches through the sheet metal
		const Vec3 blastL = pEntity->GetWorldTM().GetInverted() * ex.pos;
		const SBox* pBest = 0;
		float bestDist = ex.radius;
		for (size_t i = 0; i < pClass->fuel.size(); ++i)
		{
			const SBox &b = pClass->fuel[i];
			const float dist = sqrt_tpl(AABB(b.min, b.max).GetDistanceSqr(blastL));
			if (dist <= bestDist)
			{
				bestDist = dist;
				pBest = &b;
			}
		}
		if (!pBest)
			continue;

		const float chance = s_blastChance * (1.0f - 0.7f * bestDist / ex.radius);
		const bool caught = cry_frand() < chance;
		CryLogAlways("[CXP_VEH] fire %s (%s): a blast %.1f m from the inner fuel tank, chance %.0f%% -> %s", pEntity->GetName(), pEntity->GetClass()->GetName(), bestDist, chance * 100.0f, caught ? "CAUGHT FIRE" : "no fire");
		if (caught)
		{
			Vec3 seat = (pBest->min + pBest->max) * 0.5f;
			seat.z = pBest->max.z + 0.35f;
			Ignite(pVehicle, *pClass, seat, ex.shooterId, "a blast reached the inner fuel tank", false, kInsideSpread, 0.0f, eStage_Inner);
		}
	}
}

//------------------------------------------------------------------------
void CXPVehicleFire::OnPierced(IVehicle* pVehicle, const Vec3 &fromW, const Vec3 &dirW, EntityId shooterId, bool armoured, bool throughEngine)
{
	if (!g_pGameCVars->g_cxpVehicleFire || !pVehicle || pVehicle->IsDestroyed())
		return;
	const SFireClass* pClass = GetClass(pVehicle);
	if (!pClass)
		return;

	IEntity* pEntity = pVehicle->GetEntity();
	const Matrix34 &tm = pEntity->GetWorldTM();
	const Vec3 fromL = tm.GetInverted() * fromW;
	const Vec3 dirL = Matrix33(tm).GetTransposed() * dirW;

	// the ammunition
	const bool cookoff = g_pGameCVars->g_cxpVehicleCookoff && g_pGameCVars->g_cxpVehicleFireStages;
	for (size_t i = 0; i < pClass->ammo.size(); ++i)
	{
		if (!LineCrossesBox(pClass->ammo[i], pVehicle, pClass->pivot, fromL, dirL))
			continue;
		const Vec3 rack = BoxCentre(pClass->ammo[i], pVehicle, pClass->pivot);
		if (!cookoff)
		{
			CryLogAlways("[CXP_VEH] fire %s (%s): the round went through the AMMO RACK - it blows up", pEntity->GetName(), pEntity->GetClass()->GetName());
			KillVehicle(pVehicle, rack, shooterId);
			return;
		}
		if (pClass->panels && g_pGameCVars->g_cxpVehiclePanels)
		{
			if (s_vented.find(pEntity->GetId()) != s_vented.end())
				break;	// the rack has burned out already, the round goes on as through an empty compartment
			CryLogAlways("[CXP_VEH] fire %s (%s): the round went through the AMMO RACK behind its armoured door", pEntity->GetName(), pEntity->GetClass()->GetName());
			Ignite(pVehicle, *pClass, rack, shooterId, "a round in the ammo rack", false, 1.0f, 0.0f, eStage_Ammo);
			return;
		}
		const bool blows = cry_frand() < pClass->rackBlow;
		CryLogAlways("[CXP_VEH] fire %s (%s): the round went through the AMMO RACK, chance %.0f%% -> %s", pEntity->GetName(), pEntity->GetClass()->GetName(), pClass->rackBlow * 100.0f, blows ? "IT BLOWS UP" : "the powder burns");
		SFire* pFire = Ignite(pVehicle, *pClass, rack, shooterId, "a round in the ammo rack", true, 1.0f, 0.0f, blows ? eStage_Outer : eStage_Ammo);
		if (blows && pFire)
			Detonate(*pFire, pVehicle, pEntity);
		return;
	}

	// an inner fuel tank
	for (size_t i = 0; i < pClass->fuel.size(); ++i)
	{
		if (!LineCrossesBox(pClass->fuel[i], pVehicle, pClass->pivot, fromL, dirL))
			continue;
		const bool caught = cry_frand() < s_pierceChance;
		CryLogAlways("[CXP_VEH] fire %s (%s): the round went through an inner fuel tank, chance %.0f%% -> %s", pEntity->GetName(), pEntity->GetClass()->GetName(), s_pierceChance * 100.0f, caught ? "CAUGHT FIRE" : "no fire");
		if (caught)
		{
			Vec3 seat = BoxCentre(pClass->fuel[i], pVehicle, pClass->pivot);
			seat.z = max(seat.z, pClass->fuel[i].max.z + 0.35f);
			Ignite(pVehicle, *pClass, seat, shooterId, "a round through the inner fuel tank", false, kInsideSpread, 0.0f, eStage_Inner);
		}
		break;
	}

	// an engine shot through again and again catches fire
	if (throughEngine)
	{
		IVehicleComponent* pEngine = FindComponent(pVehicle, "engine");
		if (pEngine && pEngine->GetDamageRatio() >= kEngineFire)
		{
			Ignite(pVehicle, *pClass, EngineVent(pVehicle, pEngine, fromL), shooterId, "the engine caught fire from repeated hits", true, 1.0f, 0.0f, eStage_Outer);
			MarkOut(pVehicle, "the engine is shot up and on fire");
		}
	}

	// the third pierce of an armoured vehicle: everything inside burns, and a dead tank can be finished off
	if (armoured)
	{
		int &pierces = s_pierces[pEntity->GetId()];
		pierces += throughEngine ? 2 : 1;
		if (pierces >= kPiercesToFire)
			Ignite(pVehicle, *pClass, fromL + dirL, shooterId, "pierced again and again, the inside is on fire", true, 1.0f, 0.0f, eStage_Inner);
	}
}
