/*************************************************************************
CXP mod: vehicle armour (CXP_VEH 18-19, 21.11.2026), see CXPVehicleArmor.h
Numbers: Scripts/Entities/Vehicles/CXP_VehicleArmor.xml (research\06_vehicle_armor.md, 3.2).
Rules (research 06, 3.2):
- angle to the plate; effective thickness = thickness / cos(angle), cos not below 0.1;
- angle above the ricochet angle of the ammo -> ricochet;
- penetration at range = penetration - drop * range / 100 m;
- penetration >= 1.1 x effective -> pierced, <= 0.9 x -> not pierced, a linear chance between.
CXP_VEH 31 (21.11.2026): the tanks have real plates measured on their models: the line of flight is
traced to the plate it comes in through, and the slope of that plate gives the angle.
CXP_VEH 32 (21.11.2026): a round marked crew in the XML that pierces does not blow the vehicle up: its
fragments fly on inside and hit the people in the seats, the vehicle stays whole outside.
CXP_VEH 35 (21.11.2026): the same for every vehicle, with or without people; the blast of such a round
reaches only the fuel tanks. What destroys the vehicle then is CXPVehicleFire: the ammo rack and fire.
CXP_VEH 33 (21.11.2026): bots in vehicles aim the cannon at the hull of a vehicle, not at its ground point.
*************************************************************************/
#include "StdAfx.h"
#include "CXPVehicleArmor.h"
#include "CXPVehicleFire.h"
#include "Actor.h"
#include "AmmoParams.h"
#include "Game.h"
#include "GameCVars.h"
#include "GameRules.h"
#include "IAgent.h"
#include "IMovementController.h"
#include "IVehicleSystem.h"
#include "Weapon.h"
#include "WeaponSystem.h"
#include <set>
#include <vector>

namespace
{
	enum EZone
	{
		eZ_HullFront = 0,
		eZ_HullSide,
		eZ_HullRear,
		eZ_HullRoof,
		eZ_HullBottom,
		eZ_TurretFront,
		eZ_TurretSide,
		eZ_TurretRear,
		eZ_TurretRoof,
		eZ_Count
	};

	const char* kZoneNames[eZ_Count] = { "hull_front", "hull_side", "hull_rear", "hull_roof", "hull_bottom",
		"turret_front", "turret_side", "turret_rear", "turret_roof" };
	const char* kZoneAttr[eZ_Count] = { "hullFront", "hullSide", "hullRear", "hullRoof", "hullBottom",
		"turretFront", "turretSide", "turretRear", "turretRoof" };

	enum EVerdict
	{
		eV_Pierced = 0,
		eV_NotPierced,
		eV_Ricochet,
	};
	const char* kVerdictNames[3] = { "PEN", "NOPEN", "RICOCHET" };

	// CXP_VEH 31: one flat plate of a convex armour body
	struct SPlate
	{
		string name;
		Vec3   n;			// outward unit normal, in the axes of its body
		float  d;			// the body is where n.Dot(p) <= d
		float  thick;	// true thickness, mm of steel
	};
	typedef std::vector<SPlate> TPlates;

	struct SVehicleArmor
	{
		float   thick[eZ_Count];	// mm of steel, nominal (the old box model and the vehicles without plates)
		bool    nearMiss;					// a blast that did not hit this vehicle never pierces it
		float   turretZ;					// height in vehicle axes from which a hit counts as the turret (-1000 = not set)
		TPlates hull;							// CXP_VEH 31: plates in vehicle axes (x right, y front, z up); empty = the box model
		TPlates turret;						// CXP_VEH 31: plates in turret axes
		Vec3    turretPivot;			// the turret axis in vehicle axes

		SVehicleArmor() : nearMiss(false), turretZ(-1000.0f), turretPivot(ZERO)
		{
			for (int z = 0; z < eZ_Count; ++z)
				thick[z] = 0.0f;
		}
	};

	struct SAmmoPen
	{
		float pen;			// mm at the muzzle
		float drop;			// mm per 100 m
		float ricochet;	// degrees
		int   crew;			// CXP_VEH 32: pierced = fragments hit the crew when g_cxpVehicleCrew >= this; 0 = never
		int   aiAim;		// CXP_VEH 33: 1 = bots in vehicles aim this round at the hull of a vehicle
		// CXP_VEH 32: fragments inside for ammo without a <fragments> cone of its own
		int   spallCount;
		float spallCone;			// full angle, degrees
		float spallDamage;
		float spallDrop;			// damage lost per metre
		float spallDropFrom;	// metres without loss
		float spallCore;			// a straight piece through everyone in the line of flight
	};

	// CXP_VEH 32: fragments that wait for the end of the script blast
	struct SCrewShot
	{
		EntityId vehicleId;
		EntityId shooterId;
		Vec3     from;				// where the round came in, world
		Vec3     dir;					// its flight
		string   ammo;
		int      count;
		float    coneHalf;		// radians
		float    damage;
		float    dropPerM;
		float    dropFrom;
		float    coreDamage;
		float    coreDropPerM;
		bool     thinSkin;		// a vehicle without armour: g_cxpVehicleCrewThin applies unless the line crosses the engine
	};

	struct SCrewMember
	{
		EntityId    id;
		const char* name;
		Vec3        a, b;			// capsule of the body, from the seat up
		float       damage;
		int         frags;
		bool        core;
	};

	typedef std::map<string, SVehicleArmor> TVehicleMap;
	typedef std::map<string, SAmmoPen> TAmmoMap;

	TVehicleMap s_vehicles;
	TAmmoMap s_ammo;
	std::set<string> s_noCrew;								// CXP_VEH 32: classes the crew rule does not touch (aircraft)
	std::vector<SCrewShot> s_crewShots;
	bool s_loaded = false;
	bool s_warnedNoType = false;
	bool s_warnedNoSpall = false;
	bool s_loggedPivot = false;

	const char* kArmorFile = "Scripts/Entities/Vehicles/CXP_VehicleArmor.xml";
	const char* kNoPenType = "armor_nopen";
	const char* kSpallType = "armor_spall";		// CXP_VEH 32: what the people inside get; not in any vehicle XML = x1
	const char* kPiercedType = "grenade";			// CXP_VEH 35: a round that pierced: of this blast only the fuel tanks take damage (the vehicle XML: 0 for all the rest)

	const float kEntryTolerance = 1.5f;				// the physics proxy and the model differ by up to this, m
	const float kOutsideTolerance = 0.2f;			// a hit this close to the plates is on them (hatch, mantlet), m
	const float kCrewHeight = 1.0f;						// a person in a seat: capsule from the seat up, m
	const float kCrewRadius = 0.3f;
	const float kSpallRange = 15.0f;					// fragments inside a vehicle, m
	const float kEngineHitRatio = 0.3f;				// each core through the engine: just over 0.25, where the vehicle XML stops it; three of them set it on fire
	const float kAIAimRadius = 4.0f;					// a bot shooting this close to a vehicle shoots at that vehicle, m
	const float kAIPersonRadius = 2.0f;				// a person on foot this close to the point of aim is the target, m
	const float kAIAimMaxTurn = 5.0f;					// degrees: further than this the barrel is not on that vehicle

	string Lower(const char* str)
	{
		string r(str ? str : "");
		r.MakeLower();
		return r;
	}

	void LoadPlates(const XmlNodeRef &v, SVehicleArmor &a, const char* cls)
	{
		for (int b = 0; b < v->getChildCount(); ++b)
		{
			XmlNodeRef body = v->getChild(b);
			if (!body || !body->isTag("Body"))
				continue;
			const char* part = body->getAttr("part");
			const bool isTurret = part && !stricmp(part, "turret");
			if (isTurret)
				body->getAttr("pivot", a.turretPivot);
			TPlates &plates = isTurret ? a.turret : a.hull;
			for (int i = 0; i < body->getChildCount(); ++i)
			{
				XmlNodeRef node = body->getChild(i);
				if (!node || !node->isTag("Plate"))
					continue;
				Vec3 n(0.0f, 0.0f, 1.0f);
				float d = 0.0f, thick = 0.0f;
				if (!node->getAttr("n", n) || !node->getAttr("d", d) || !node->getAttr("thick", thick) || n.GetLength() < 0.001f)
				{
					CryLogAlways("[CXP_VEH] armor: %s: a plate without n, d or thick is skipped", cls);
					continue;
				}
				SPlate p;
				p.name = node->getAttr("name");
				const float len = n.GetLength();
				p.n = n / len;
				p.d = d / len;
				p.thick = thick;
				plates.push_back(p);
			}
		}
	}

	void Load()
	{
		s_loaded = true;
		s_vehicles.clear();
		s_ammo.clear();
		s_noCrew.clear();

		XmlNodeRef root = gEnv->pSystem->LoadXmlFile(kArmorFile);
		if (!root)
		{
			CryLogAlways("[CXP_VEH] armor: %s not found - the armour module does nothing", kArmorFile);
			return;
		}

		int plateCount = 0;
		XmlNodeRef vehicles = root->findChild("Vehicles");
		for (int i = 0; vehicles && i < vehicles->getChildCount(); ++i)
		{
			XmlNodeRef v = vehicles->getChild(i);
			if (!v || !v->isTag("Vehicle"))
				continue;
			const char* cls = v->getAttr("class");
			if (!cls || !cls[0])
				continue;
			SVehicleArmor a;
			for (int z = 0; z < eZ_Count; ++z)
				v->getAttr(kZoneAttr[z], a.thick[z]);
			int nearMiss = 0;
			v->getAttr("nearMiss", nearMiss);
			a.nearMiss = nearMiss != 0;
			v->getAttr("turretZ", a.turretZ);
			LoadPlates(v, a, cls);
			plateCount += (int)(a.hull.size() + a.turret.size());
			s_vehicles[Lower(cls)] = a;
		}

		XmlNodeRef ammoList = root->findChild("AmmoList");
		for (int i = 0; ammoList && i < ammoList->getChildCount(); ++i)
		{
			XmlNodeRef a = ammoList->getChild(i);
			if (!a || !a->isTag("Ammo"))
				continue;
			const char* cls = a->getAttr("class");
			if (!cls || !cls[0])
				continue;
			SAmmoPen p;
			p.pen = 0.0f;
			p.drop = 0.0f;
			p.ricochet = 80.0f;
			p.crew = 0;
			p.aiAim = 0;
			p.spallCount = 0;
			p.spallCone = 60.0f;
			p.spallDamage = 0.0f;
			p.spallDrop = 0.0f;
			p.spallDropFrom = 0.0f;
			p.spallCore = 0.0f;
			a->getAttr("penetration", p.pen);
			a->getAttr("drop", p.drop);
			a->getAttr("ricochet", p.ricochet);
			a->getAttr("crew", p.crew);
			a->getAttr("aiAim", p.aiAim);
			a->getAttr("spallCount", p.spallCount);
			a->getAttr("spallCone", p.spallCone);
			a->getAttr("spallDamage", p.spallDamage);
			a->getAttr("spallDrop", p.spallDrop);
			a->getAttr("spallDropFrom", p.spallDropFrom);
			a->getAttr("spallCore", p.spallCore);
			s_ammo[Lower(cls)] = p;
		}

		XmlNodeRef noCrew = root->findChild("NoCrew");
		for (int i = 0; noCrew && i < noCrew->getChildCount(); ++i)
		{
			XmlNodeRef v = noCrew->getChild(i);
			const char* cls = v ? v->getAttr("class") : 0;
			if (cls && cls[0])
				s_noCrew.insert(Lower(cls));
		}

		CryLogAlways("[CXP_VEH] armor: %d vehicles (%d real plates), %d ammo types loaded from %s", (int)s_vehicles.size(), plateCount, (int)s_ammo.size(), kArmorFile);
	}

	Vec3 FlightDir(const ExplosionInfo &ex)
	{
		if (ex.impact_velocity.GetLengthSquared() > 0.01f)
			return ex.impact_velocity.GetNormalized();
		// CProjectile::Explode turns the blast of a cone round to look away from the wall
		if (ex.impact && ex.impact_normal.GetLengthSquared() > 0.01f)
			return -ex.impact_normal.GetNormalized();
		return ex.dir.GetNormalizedSafe(Vec3(0.0f, 0.0f, -1.0f));
	}

	// CXP_VEH 31: where the line p + t * dir comes into a convex body, and through which plate (Cyrus-Beck)
	bool EntryPlate(const TPlates &body, const Vec3 &p, const Vec3 &dir, float &tIn, int &plate)
	{
		float t0 = -1e6f, t1 = 1e6f;
		plate = -1;
		for (size_t i = 0; i < body.size(); ++i)
		{
			const float dn = body[i].n.Dot(dir);
			const float gap = body[i].d - body[i].n.Dot(p);
			if (fabsf(dn) < 1e-5f)
			{
				if (gap < 0.0f)
					return false;		// flies alongside this plate, outside of it
				continue;
			}
			const float t = gap / dn;
			if (dn < 0.0f)
			{
				if (t > t0)
				{
					t0 = t;
					plate = (int)i;
				}
			}
			else if (t < t1)
				t1 = t;
			if (t0 > t1)
				return false;
		}
		tIn = t0;
		return plate >= 0;
	}

	// how far outside the body a point is (<= 0 = inside), and the plate facing the shell that is nearest
	float OutsideBody(const TPlates &body, const Vec3 &p, const Vec3 &dir, int &plate)
	{
		float outside = -1e6f, bestFacing = -1e6f;
		plate = -1;
		for (size_t i = 0; i < body.size(); ++i)
		{
			const float s = body[i].n.Dot(p) - body[i].d;
			if (s > outside)
				outside = s;
			if (body[i].n.Dot(dir) < -0.02f && s > bestFacing)
			{
				bestFacing = s;
				plate = (int)i;
			}
		}
		return outside;
	}

	// CXP_VEH 31: the plate this shell struck: of the hull and the turret, the one whose entry is nearest to the
	// real impact point. 0 = the shell hit what is not armour: tracks, wheels, the gun, gear on the hull.
	const SPlate* FindPlate(IVehicle* pVehicle, const SVehicleArmor &armor, const Vec3 &hitL, const Vec3 &flightL, float &cosA, float &entryT)
	{
		Vec3 hitT(ZERO), flightT(flightL);
		bool hasTurret = false;
		if (!armor.turret.empty())
		{
			if (IVehiclePart* pTurret = pVehicle->GetPart("turret"))
			{
				const Matrix33 hullRot(pVehicle->GetEntity()->GetWorldTM());
				const Matrix33 turretRot(pTurret->GetWorldTM());
				const Matrix33 toTurret = turretRot.GetTransposed() * hullRot;
				hitT = toTurret * (hitL - armor.turretPivot);
				flightT = toTurret * flightL;
				hasTurret = true;

				if (!s_loggedPivot)
				{
					s_loggedPivot = true;
					const Vec3 joint = pVehicle->GetEntity()->GetWorldTM().GetInverted() * pTurret->GetWorldTM().GetTranslation();
					CryLogAlways("[CXP_VEH] armor: %s turret joint at %.2f,%.2f,%.2f in vehicle axes, the plates expect %.2f,%.2f,%.2f",
						pVehicle->GetEntity()->GetClass()->GetName(), joint.x, joint.y, joint.z, armor.turretPivot.x, armor.turretPivot.y, armor.turretPivot.z);
				}
			}
		}

		float tHull = 0.0f, tTurret = 0.0f;
		int iHull = -1, iTurret = -1;
		const bool inHull = EntryPlate(armor.hull, hitL, flightL, tHull, iHull) && fabsf(tHull) <= kEntryTolerance;
		const bool inTurret = hasTurret && EntryPlate(armor.turret, hitT, flightT, tTurret, iTurret) && fabsf(tTurret) <= kEntryTolerance;
		if (inHull && (!inTurret || fabsf(tHull) <= fabsf(tTurret)))
		{
			entryT = tHull;
			cosA = -armor.hull[iHull].n.Dot(flightL);
			return &armor.hull[iHull];
		}
		if (inTurret)
		{
			entryT = tTurret;
			cosA = -armor.turret[iTurret].n.Dot(flightT);
			return &armor.turret[iTurret];
		}

		// the line misses the plates by a little: a hatch, the mantlet, a proxy a bit larger than the model
		entryT = 0.0f;
		int nearHull = -1, nearTurret = -1;
		const float outHull = OutsideBody(armor.hull, hitL, flightL, nearHull);
		const float outTurret = hasTurret ? OutsideBody(armor.turret, hitT, flightT, nearTurret) : 1e6f;
		if (nearHull >= 0 && outHull <= kOutsideTolerance && outHull <= outTurret)
		{
			cosA = -armor.hull[nearHull].n.Dot(flightL);
			return &armor.hull[nearHull];
		}
		if (nearTurret >= 0 && outTurret <= kOutsideTolerance)
		{
			cosA = -armor.turret[nearTurret].n.Dot(flightT);
			return &armor.turret[nearTurret];
		}
		return 0;
	}

	struct SResult
	{
		const char* zoneName;
		float angleDeg;
		float thick;
		float eff;
		float pen;
		float dist;
		float chance;
		int   verdict;
		Vec3  localHit;	// impact point in vehicle axes (x right, y front, z up), for tuning the zones
		Vec3  entryW;		// where the shell came in through the armour, world
		bool  outer;		// not on the armour: tracks, wheels, the gun, gear on the hull
	};

	// the box model for vehicles without plates (and for tanks with g_cxpVehiclePlates 0)
	void BoxZone(IVehicle* pVehicle, const SVehicleArmor &armor, const Vec3 &hitL, const Vec3 &flightL, const Vec3 &flight, SResult &r, float &cosA)
	{
		AABB hull;
		if (IVehicleComponent* pHull = pVehicle->GetComponent("hull"))
			hull = pHull->GetBounds();
		else
			pVehicle->GetEntity()->GetLocalBounds(hull);

		// CXP_VEH 30 (21.11.2026): the turret is what is above turretZ from the XML (the hull box of some tanks
		// reaches the turret roof). CXP_VEH 31: a low hit outside the box no longer counts as the turret.
		IVehiclePart* pTurret = pVehicle->GetPart("turret");
		const float turretLine = (armor.turretZ > -100.0f) ? armor.turretZ : hull.max.z - 0.15f;
		if (pTurret && armor.thick[eZ_TurretFront] > 0.0f && hitL.z >= turretLine)
		{
			// the turret turns: its zone is the face that looks at the shell most
			const Vec3 f = Matrix33(pTurret->GetWorldTM()).GetTransposed() * flight;
			const Vec3 faces[5] = { Vec3(0, 1, 0), Vec3(0, -1, 0), Vec3(-1, 0, 0), Vec3(1, 0, 0), Vec3(0, 0, 1) };
			const int zones[5] = { eZ_TurretFront, eZ_TurretRear, eZ_TurretSide, eZ_TurretSide, eZ_TurretRoof };
			int best = 0;
			float bestDot = -2.0f;
			for (int i = 0; i < 5; ++i)
			{
				const float d = -faces[i].Dot(f);
				if (d > bestDot)
				{
					bestDot = d;
					best = i;
				}
			}
			r.zoneName = kZoneNames[zones[best]];
			r.thick = armor.thick[zones[best]];
			cosA = bestDot;
			return;
		}

		// CXP_VEH 31: the hull box as six plates, the zone is the face the line of flight comes in through
		const float roof = (pTurret && armor.thick[eZ_TurretFront] > 0.0f) ? min(hull.max.z, turretLine) : hull.max.z;
		const Vec3 normals[6] = { Vec3(0, 1, 0), Vec3(0, -1, 0), Vec3(1, 0, 0), Vec3(-1, 0, 0), Vec3(0, 0, 1), Vec3(0, 0, -1) };
		const float dists[6] = { hull.max.y, -hull.min.y, hull.max.x, -hull.min.x, roof, -hull.min.z };
		const int boxZones[6] = { eZ_HullFront, eZ_HullRear, eZ_HullSide, eZ_HullSide, eZ_HullRoof, eZ_HullBottom };
		TPlates box(6);
		for (int i = 0; i < 6; ++i)
		{
			box[i].n = normals[i];
			box[i].d = dists[i];
			box[i].thick = armor.thick[boxZones[i]];
		}

		float t = 0.0f;
		int face = -1;
		if (!EntryPlate(box, hitL, flightL, t, face) || fabsf(t) > kEntryTolerance)
		{
			if (OutsideBody(box, hitL, flightL, face) > kOutsideTolerance || face < 0)
			{
				r.outer = true;
				return;
			}
			t = 0.0f;
		}
		r.zoneName = kZoneNames[boxZones[face]];
		r.thick = box[face].thick;
		r.entryW = r.entryW + flight * t;
		cosA = -box[face].n.Dot(flightL);
	}

	SResult Evaluate(IVehicle* pVehicle, const SVehicleArmor &armor, const SAmmoPen &ammo, const ExplosionInfo &ex)
	{
		SResult r;
		IEntity* pEntity = pVehicle->GetEntity();
		const Matrix34 &vtm = pEntity->GetWorldTM();
		const Matrix34 vinv = vtm.GetInverted();
		const Matrix33 vrotT = Matrix33(vtm).GetTransposed();

		// flight direction; CProjectile::Explode put the blast 0.2 m back along it from the impact point
		const Vec3 flight = FlightDir(ex);
		const Vec3 hitW = ex.pos + flight * 0.2f;
		const Vec3 hitL = vinv * hitW;
		const Vec3 flightL = vrotT * flight;
		r.localHit = hitL;
		r.entryW = hitW;
		r.outer = false;
		r.zoneName = "outer";
		r.thick = 0.0f;

		float cosA = 1.0f;
		if (g_pGameCVars->g_cxpVehiclePlates && !armor.hull.empty())
		{
			float entryT = 0.0f;
			if (const SPlate* pPlate = FindPlate(pVehicle, armor, hitL, flightL, cosA, entryT))
			{
				r.zoneName = pPlate->name.c_str();
				r.thick = pPlate->thick;
				r.entryW = hitW + flight * entryT;
			}
			else
				r.outer = true;
		}
		else
			BoxZone(pVehicle, armor, hitL, flightL, flight, r, cosA);

		cosA = CLAMP(cosA, 0.0f, 1.0f);
		r.angleDeg = RAD2DEG(acos_tpl(cosA));
		r.eff = r.thick / max(cosA, 0.1f);

		r.dist = 0.0f;
		if (IEntity* pShooter = gEnv->pEntitySystem->GetEntity(ex.shooterId))
			r.dist = (pShooter->GetWorldPos() - hitW).GetLength();
		r.pen = max(0.0f, ammo.pen - ammo.drop * r.dist / 100.0f);

		r.chance = 0.0f;
		if (r.outer)
		{
			r.angleDeg = 0.0f;
			r.eff = 0.0f;
			r.verdict = eV_NotPierced;	// the running gear or the gun took it, the armour was not reached
		}
		else if (r.thick <= 0.0f)
		{
			r.verdict = eV_Pierced;	// no armour given for this zone
			r.chance = 1.0f;
		}
		else if (r.angleDeg > ammo.ricochet)
			r.verdict = eV_Ricochet;
		else if (r.pen >= 1.1f * r.eff)
		{
			r.verdict = eV_Pierced;
			r.chance = 1.0f;
		}
		else if (r.pen <= 0.9f * r.eff)
			r.verdict = eV_NotPierced;
		else
		{
			r.chance = (r.pen - 0.9f * r.eff) / (0.2f * r.eff);
			r.verdict = (cry_frand() < r.chance) ? eV_Pierced : eV_NotPierced;
		}
		return r;
	}

	//----------------------------------------------------------------------
	// CXP_VEH 32: the crew

	// the fragments of this round: its own <fragments> cone (the Gauss), or the numbers from the armour XML
	bool GetSpall(const SAmmoPen &ammo, const char* ammoClass, SCrewShot &s)
	{
		IEntityClass* pClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass(ammoClass);
		const SAmmoParams* pParams = pClass ? g_pGame->GetWeaponSystem()->GetAmmoParams(pClass) : 0;
		const SFragmentParams* pFrag = pParams ? pParams->pFragments : 0;
		if (pFrag && pFrag->cone && pFrag->count > 0)
		{
			s.count = pFrag->count - (int)(pFrag->count * pFrag->backShare + 0.5f);
			s.coneHalf = DEG2RAD(pFrag->coneAngle * 0.5f);
			s.damage = (float)pFrag->damage;
			s.dropPerM = pFrag->damageDropPerMeter;
			s.dropFrom = pFrag->damageDropMinDistance;
			s.coreDamage = (float)pFrag->coreDamage;
			s.coreDropPerM = pFrag->coreDropPerMeter;
			return true;
		}
		if (ammo.spallCount > 0)
		{
			s.count = ammo.spallCount;
			s.coneHalf = DEG2RAD(ammo.spallCone * 0.5f);
			s.damage = ammo.spallDamage;
			s.dropPerM = ammo.spallDrop;
			s.dropFrom = ammo.spallDropFrom;
			s.coreDamage = ammo.spallCore;
			s.coreDropPerM = 0.0f;
			return true;
		}
		return false;
	}

	Vec3 ConeDir(const Vec3 &axis, float halfAngle)
	{
		const float cosMax = cos_tpl(halfAngle);
		const float cosT = 1.0f - cry_frand() * (1.0f - cosMax);
		const float sinT = sqrt_tpl(max(0.0f, 1.0f - cosT * cosT));
		const float phi = cry_frand() * gf_PI2;
		const Vec3 u = axis.GetOrthogonal().GetNormalized();
		const Vec3 v = axis.Cross(u);
		return (axis * cosT + (u * cos_tpl(phi) + v * sin_tpl(phi)) * sinT).GetNormalized();
	}

	// the ray p + d * t, 0 <= t <= range, against the capsule a-b; distance along the ray or -1
	float RayCapsule(const Vec3 &p, const Vec3 &d, const Vec3 &a, const Vec3 &b, float radius, float range)
	{
		// closest points of two segments (Ericson, Real-Time Collision Detection, 5.1.9)
		const Vec3 d1 = d * range;
		const Vec3 d2 = b - a;
		const Vec3 w = p - a;
		const float A = d1.Dot(d1);
		const float E = d2.Dot(d2);
		const float F = d2.Dot(w);
		const float C = d1.Dot(w);
		const float B = d1.Dot(d2);
		const float den = A * E - B * B;
		float s = (den > 1e-6f) ? CLAMP((B * F - C * E) / den, 0.0f, 1.0f) : 0.0f;
		float t = (B * s + F) / E;
		if (t < 0.0f)
		{
			t = 0.0f;
			s = CLAMP(-C / A, 0.0f, 1.0f);
		}
		else if (t > 1.0f)
		{
			t = 1.0f;
			s = CLAMP((B - C) / A, 0.0f, 1.0f);
		}
		const Vec3 c1 = p + d1 * s;
		const Vec3 c2 = a + d2 * t;
		if ((c1 - c2).GetLengthSquared() > radius * radius)
			return -1.0f;
		return s * range;
	}

	bool RayHitsBox(const AABB &box, const Vec3 &p, const Vec3 &d, float range)
	{
		float t0 = 0.0f, t1 = range;
		for (int a = 0; a < 3; ++a)
		{
			if (fabsf(d[a]) < 1e-6f)
			{
				if (p[a] < box.min[a] || p[a] > box.max[a])
					return false;
				continue;
			}
			float near_ = (box.min[a] - p[a]) / d[a];
			float far_ = (box.max[a] - p[a]) / d[a];
			if (near_ > far_)
				std::swap(near_, far_);
			t0 = max(t0, near_);
			t1 = min(t1, far_);
			if (t0 > t1)
				return false;
		}
		return true;
	}

	// CXP_VEH 32: where the line of flight comes into the bounds of a vehicle. CRocket does not stop at breakable
	// surfaces (their flags are above any pierceability), so a round can fly through the windscreen and explode
	// behind the seats: the fragments start from the outside, in front of everyone it flew past.
	Vec3 EntryIntoBounds(IEntity* pEntity, const Vec3 &hitW, const Vec3 &flight)
	{
		AABB box;
		pEntity->GetLocalBounds(box);
		const Matrix34 &tm = pEntity->GetWorldTM();
		const Vec3 p = tm.GetInverted() * hitW;
		const Vec3 back = -(Matrix33(tm).GetTransposed() * flight);
		float tBack = kSpallRange;
		for (int a = 0; a < 3; ++a)
		{
			if (fabsf(back[a]) < 1e-5f)
				continue;
			const float t = ((back[a] > 0.0f ? box.max[a] : box.min[a]) - p[a]) / back[a];
			tBack = min(tBack, t);
		}
		return hitW - flight * max(0.0f, tBack);
	}

	IVehicleComponent* FindEngine(IVehicle* pVehicle)
	{
		const int count = pVehicle->GetComponentCount();
		for (int i = 0; i < count; ++i)
		{
			IVehicleComponent* pComp = pVehicle->GetComponent(i);
			if (pComp && !stricmp(pComp->GetComponentName(), "engine"))
				return pComp;
		}
		return 0;
	}

	void ApplyCrew(CGameRules* pGameRules, const SCrewShot &shot)
	{
		IGameFramework* pFramework = g_pGame->GetIGameFramework();
		IVehicle* pVehicle = pFramework->GetIVehicleSystem()->GetVehicle(shot.vehicleId);
		if (!pVehicle || pVehicle->IsDestroyed())
			return;

		const int spallType = pGameRules->GetHitTypeId(kSpallType);
		if (!spallType)
		{
			if (!s_warnedNoSpall)
			{
				s_warnedNoSpall = true;
				CryLogAlways("[CXP_VEH] crew: hit type %s is not registered (SinglePlayer.lua, InitHitTypes) - nobody inside is hurt", kSpallType);
			}
			return;
		}

		CXPVehicleFire::NoteCrew(pVehicle);	// CXP_VEH 39: who was inside before this round

		std::vector<SCrewMember> crew;
		const Matrix34 &vtm = pVehicle->GetEntity()->GetWorldTM();
		const Vec3 up = vtm.GetColumn2();
		IEntity* pShooterEntity = gEnv->pEntitySystem->GetEntity(shot.shooterId);
		IAIObject* pShooterAI = pShooterEntity ? pShooterEntity->GetAI() : 0;
		const int seats = (int)pVehicle->GetSeatCount();
		for (int i = 1; i <= seats; ++i)
		{
			IVehicleSeat* pSeat = pVehicle->GetSeatById(i);
			const EntityId id = pSeat ? pSeat->GetPassenger() : 0;
			IActor* pActor = id ? pFramework->GetIActorSystem()->GetActor(id) : 0;
			if (!pActor || pActor->GetHealth() <= 0)
				continue;
			// a friend of the shooter: SinglePlayer.lua would only knock him down, and that breaks a seated person
			IAIObject* pSeatAI = pActor->GetEntity()->GetAI();
			if (pSeatAI && pShooterAI && !pSeatAI->IsHostile(pShooterAI, false))
				continue;
			IVehicleHelper* pHelper = pSeat->GetSitHelper();
			const Vec3 base = pHelper ? pHelper->GetWorldTM().GetTranslation() : pActor->GetEntity()->GetWorldPos();
			SCrewMember m;
			m.id = id;
			m.name = pActor->GetEntity()->GetName();
			m.a = base;
			m.b = base + up * kCrewHeight;
			m.damage = 0.0f;
			m.frags = 0;
			m.core = false;
			crew.push_back(m);
		}

		// does the line of flight cross the engine?
		const Matrix34 vinv = vtm.GetInverted();
		const Vec3 fromLocal = vinv * shot.from;
		const Vec3 dirLocal = Matrix33(vtm).GetTransposed() * shot.dir;
		IVehicleComponent* pEngine = FindEngine(pVehicle);
		const bool throughEngine = pEngine && RayHitsBox(pEngine->GetBounds(), fromLocal, dirLocal, kSpallRange);

		// g_cxpVehicleCrewThin: the share of the fragments when the round only went through thin sheet metal
		int fragments = shot.count;
		if (shot.thinSkin && !throughEngine)
			fragments = (int)(shot.count * CLAMP(g_pGameCVars->g_cxpVehicleCrewThin, 0.0f, 1.0f) + 0.5f);

		// every fragment stops in the first person on its way
		for (int f = 0; f < fragments && !crew.empty(); ++f)
		{
			const Vec3 dir = ConeDir(shot.dir, shot.coneHalf);
			int best = -1;
			float bestT = kSpallRange;
			for (size_t c = 0; c < crew.size(); ++c)
			{
				const float t = RayCapsule(shot.from, dir, crew[c].a, crew[c].b, kCrewRadius, kSpallRange);
				if (t >= 0.0f && t < bestT)
				{
					bestT = t;
					best = (int)c;
				}
			}
			if (best >= 0)
			{
				// g_cxpVehicleCrewDrop: the engine block and the walls inside catch the fragments (the core is not affected)
				const float way = bestT * max(1.0f, g_pGameCVars->g_cxpVehicleCrewDrop);
				const float lost = (way > shot.dropFrom) ? (way - shot.dropFrom) * shot.dropPerM : 0.0f;
				const float dealt = shot.damage - lost;
				if (dealt > 0.0f)
				{
					crew[best].damage += dealt;
					crew[best].frags++;
				}
			}
		}

		// the core goes straight on, through everyone in the line of flight
		if (shot.coreDamage > 0.0f)
		{
			for (size_t c = 0; c < crew.size(); ++c)
			{
				const float t = RayCapsule(shot.from, shot.dir, crew[c].a, crew[c].b, kCrewRadius, kSpallRange);
				if (t < 0.0f)
					continue;
				const float lost = (t > shot.dropFrom) ? (t - shot.dropFrom) * shot.coreDropPerM : 0.0f;
				crew[c].damage += max(0.0f, shot.coreDamage - lost);
				crew[c].core = true;
			}
		}

		string who;
		for (size_t c = 0; c < crew.size(); ++c)
		{
			char line[160];
			_snprintf(line, sizeof(line), "%s%s: %d fragments%s, %.0f damage", c ? "; " : "", crew[c].name, crew[c].frags, crew[c].core ? " + core" : "", crew[c].damage);
			line[sizeof(line) - 1] = 0;
			who += line;
		}

		// a core through the engine stops it (the vehicle XML: MovementNotification from 0.25, light smoke);
		// CXP_VEH 35: the hits add up, CXPVehicleFire sets a shot-up engine on fire
		bool engineHit = false;
		if (throughEngine && shot.coreDamage > 0.0f && pEngine->GetMaxDamage() > 0.0f && pEngine->GetDamageRatio() < 1.0f)
		{
			engineHit = true;
			// CXP_VEH 41: the engine alone: its box lies inside the hull box, and the hull must not pay for it
			CXPVehicleFire::HitModule(pVehicle, shot.shooterId, pEngine->GetMaxDamage() * kEngineHitRatio, vtm * pEngine->GetBounds().GetCenter());
		}

		// A module hit can destroy the vehicle; resolve its ID again before using it.
		pVehicle = pFramework->GetIVehicleSystem()->GetVehicle(shot.vehicleId);
		if (!pVehicle || pVehicle->IsDestroyed())
			return;

		CryLogAlways("[CXP_VEH] crew %s (%s): %s came in at %.1f,%.1f,%.1f, the blast reaches only the fuel tanks, %d of %d fragments%s: %s%s",
			pVehicle->GetEntity()->GetName(), pVehicle->GetEntity()->GetClass()->GetName(), shot.ammo.c_str(),
			fromLocal.x, fromLocal.y, fromLocal.z, fragments, shot.count, (shot.thinSkin && !throughEngine) ? " (thin sheet)" : "",
			crew.empty() ? "nobody inside" : who.c_str(), engineHit ? "; the core went through the engine" : "");

		// not an explosion and not fire: CVehicleSeat::ProcessPassengerDamage lets it through to closed seats;
		// no weapon id: CGameRules::ServerHit would replace the damage with the damage of the weapon
		for (size_t c = 0; c < crew.size(); ++c)
		{
			if (crew[c].damage < 1.0f)
				continue;
			HitInfo hit(shot.shooterId, crew[c].id, 0, -1, 0.0f, -1, -1, spallType, (crew[c].a + crew[c].b) * 0.5f, shot.dir, -shot.dir);
			hit.damage = crew[c].damage;
			pGameRules->ServerHit(hit);
		}

		// CXP_VEH 36-37: what else the round went through: the ammo rack, the fuel, the engine
		// A lethal crew hit can change or remove the vehicle during ServerHit.
		pVehicle = pFramework->GetIVehicleSystem()->GetVehicle(shot.vehicleId);
		if (pVehicle && !pVehicle->IsDestroyed())
			CXPVehicleFire::OnPierced(pVehicle, shot.from, shot.dir, shot.shooterId, !shot.thinSkin, throughEngine);
	}
}

//------------------------------------------------------------------------
void CXPVehicleArmor::OnExplosion(CGameRules* pGameRules, const ExplosionInfo &ex,
	const std::map<IEntity*, float> &affected, SmartScriptTable &scriptExplosionInfo)
{
	// a fresh empty table for every blast: the script explosion table itself is reused
	SmartScriptTable armorTable(gEnv->pScriptSystem);
	scriptExplosionInfo->SetValue("cxp_armor", armorTable);

	const int mode = g_pGameCVars->g_cxpVehicleArmor;
	if (mode <= 0 || affected.empty() || !pGameRules)
		return;

	if (!s_loaded)
		Load();
	if (s_vehicles.empty() || s_ammo.empty())
		return;

	// the ammo class comes in effect_class (CProjectile::Explode: SetEffectClass(ammo class name));
	// only the shells and rockets listed in the XML are checked, everything else works as before
	TAmmoMap::const_iterator ammoIt = s_ammo.find(Lower(ex.effect_class.c_str()));
	if (ammoIt == s_ammo.end())
		return;
	const SAmmoPen &ammo = ammoIt->second;

	// armor_nopen mirrors "explosion" in the vehicle XML, so only blasts of that type are re-typed
	// (LAW and the tank shell have no type of their own - that is "explosion" for vehicles too)
	const int explosionType = pGameRules->GetHitTypeId("explosion");
	const bool typeIsExplosion = (ex.type == 0 || ex.type == explosionType);
	const int noPenType = pGameRules->GetHitTypeId(kNoPenType);
	if (mode >= 2 && noPenType == 0 && !s_warnedNoType)
	{
		s_warnedNoType = true;
		CryLogAlways("[CXP_VEH] armor: hit type %s is not registered (SinglePlayer.lua, InitHitTypes) - log only", kNoPenType);
	}
	const bool apply = mode >= 2 && typeIsExplosion && noPenType != 0;
	const char* how = apply ? "applied" : ((mode >= 2 && !typeIsExplosion) ? "log only: blast type is not explosion" : "log only");

	// CXP_VEH 32: this round kills the crew when it pierces
	const bool crewRound = mode >= 2 && ammo.crew > 0 && g_pGameCVars->g_cxpVehicleCrew >= ammo.crew;

	IVehicleSystem* pVehicleSystem = g_pGame->GetIGameFramework()->GetIVehicleSystem();
	int k = 0;
	for (std::map<IEntity*, float>::const_iterator it = affected.begin(); it != affected.end(); ++it)
	{
		++k;	// CGameRules::CommitAffectedEntitiesSet numbers the entities from 1 in this same order
		IEntity* pEntity = it->first;
		IVehicle* pVehicle = pEntity ? pVehicleSystem->GetVehicle(pEntity->GetId()) : 0;
		if (!pVehicle || pVehicle->IsDestroyed())
			continue;

		const char* cls = pEntity->GetClass()->GetName();
		const bool directHit = ex.impact && ex.impact_targetId == pEntity->GetId();
		TVehicleMap::const_iterator vIt = s_vehicles.find(Lower(cls));
		const bool armoured = vIt != s_vehicles.end();
		// CXP_VEH 32: through the glass of a vehicle without armour the round can end in a person sitting inside:
		// that is a hit on this vehicle too (an exposed gunner on a tank is not: the armour was not pierced)
		const bool hitPassenger = !armoured && ex.impact && ex.impact_targetId && pVehicle->GetSeatForPassenger(ex.impact_targetId) != 0;
		// CXP_VEH 35: one law for every vehicle, whoever is inside
		const bool crewHere = crewRound && (directHit || hitPassenger) && s_noCrew.find(Lower(cls)) == s_noCrew.end();

		bool pierced = false;
		Vec3 entryW = ex.pos + FlightDir(ex) * 0.2f;

		if (!armoured)
		{
			// CXP_VEH 32: no armour in the table: a truck, a car, a boat - the round goes in anywhere
			if (!crewHere)
				continue;
			pierced = true;
			entryW = EntryIntoBounds(pEntity, entryW, FlightDir(ex));
		}
		else
		{
			const SVehicleArmor &armor = vIt->second;
			bool stopped = false;
			if (directHit)
			{
				const SResult r = Evaluate(pVehicle, armor, ammo, ex);
				pierced = (r.verdict == eV_Pierced);
				stopped = !pierced;
				entryW = r.entryW;
				char chance[32] = "";
				if (r.chance > 0.0f && r.chance < 1.0f)
					_snprintf(chance, sizeof(chance), ", chance %.0f%%", r.chance * 100.0f);
				chance[sizeof(chance) - 1] = 0;
				CryLogAlways("[CXP_VEH] armor %s (%s): %s direct hit at %.1f,%.1f,%.1f, zone %s, angle %.0f, thick %.0f eff %.0f, pen %.0f at %.0f m%s -> %s%s [%s]",
					pEntity->GetName(), cls, ex.effect_class.c_str(), r.localHit.x, r.localHit.y, r.localHit.z, r.zoneName, r.angleDeg,
					r.thick, r.eff, r.pen, r.dist, chance, kVerdictNames[r.verdict], stopped ? " (inner parts x0.05)" : "", how);
			}
			else
			{
				if (!armor.nearMiss)
					continue;
				stopped = true;
				AABB box;
				pEntity->GetWorldBounds(box);
				CryLogAlways("[CXP_VEH] armor %s (%s): %s near miss %.1f m -> NOPEN (inner parts x0.05) [%s]",
					pEntity->GetName(), cls, ex.effect_class.c_str(), sqrt_tpl(box.GetDistanceSqr(ex.pos)), how);
			}

			if (apply && stopped)
				armorTable->SetAt(k, kNoPenType);
		}

		// CXP_VEH 32, 35: pierced: of the blast only the fuel tanks take damage, the fragments go in
		if (crewHere && pierced)
		{
			SCrewShot shot;
			if (GetSpall(ammo, ex.effect_class.c_str(), shot))
			{
				shot.vehicleId = pEntity->GetId();
				shot.shooterId = ex.shooterId;
				shot.dir = FlightDir(ex);
				shot.from = entryW + shot.dir * 0.1f;
				shot.ammo = ex.effect_class.c_str();
				shot.thinSkin = !armoured;
				s_crewShots.push_back(shot);
				armorTable->SetAt(k, kPiercedType);
			}
		}
	}
}

//------------------------------------------------------------------------
void CXPVehicleArmor::AfterExplosion(CGameRules* pGameRules)
{
	if (s_crewShots.empty() || !pGameRules)
		return;
	std::vector<SCrewShot> shots;
	shots.swap(s_crewShots);	// a hit can start another blast
	for (size_t i = 0; i < shots.size(); ++i)
		ApplyCrew(pGameRules, shots[i]);
}

//------------------------------------------------------------------------
void CXPVehicleArmor::CorrectAIShot(CWeapon* pWeapon, IEntityClass* pAmmoClass, const Vec3 &firingPos, Vec3 &dir)
{
	if (!g_pGameCVars->g_cxpTankAIAim || !pWeapon || !pAmmoClass)
		return;
	CActor* pActor = pWeapon->GetOwnerActor();
	if (!pActor || pActor->IsPlayer())
		return;
	IVehicle* pOwnVehicle = pActor->GetLinkedVehicle();
	if (!pOwnVehicle)
		return;

	if (!s_loaded)
		Load();
	TAmmoMap::const_iterator ammoIt = s_ammo.find(Lower(pAmmoClass->GetName()));
	if (ammoIt == s_ammo.end() || !ammoIt->second.aiAim)
		return;

	IMovementController* pMC = pActor->GetMovementController();
	if (!pMC)
		return;
	SMovementState info;
	pMC->GetMovementState(info);
	const Vec3 aimedAt = info.fireTarget;
	if (aimedAt.IsZero(0.01f))
		return;

	IGameFramework* pFramework = g_pGame->GetIGameFramework();

	// a person on foot at this point is the target, not the vehicle next to him
	IActorIteratorPtr actors = pFramework->GetIActorSystem()->CreateActorIterator();
	while (IActor* pOther = actors->Next())
	{
		if (pOther == pActor || pOther->GetLinkedVehicle() || pOther->GetHealth() <= 0)
			continue;
		if ((pOther->GetEntity()->GetWorldPos() - aimedAt).GetLengthSquared() < kAIPersonRadius * kAIPersonRadius)
			return;
	}

	// the vehicle under the point the bot shoots at
	IVehicle* pTarget = 0;
	float bestDist2 = kAIAimRadius * kAIAimRadius;
	IVehicleIteratorPtr vehicles = pFramework->GetIVehicleSystem()->CreateVehicleIterator();
	while (IVehicle* pV = vehicles->Next())
	{
		if (pV == pOwnVehicle || pV->IsDestroyed())
			continue;
		AABB worldBox;
		pV->GetEntity()->GetWorldBounds(worldBox);
		const float d2 = worldBox.GetDistanceSqr(aimedAt);
		if (d2 < bestDist2)
		{
			bestDist2 = d2;
			pTarget = pV;
		}
	}
	if (!pTarget)
		return;

	// the middle of the hull: the AI aims at the ground point of a vehicle, and the shell lands in front of it
	AABB box;
	IVehicleComponent* pHull = pTarget->GetComponent("hull");
	if (pHull)
		box = pHull->GetBounds();
	if (!pHull || (box.max - box.min).GetLengthSquared() < 1.0f)
		pTarget->GetEntity()->GetLocalBounds(box);
	Vec3 centre = box.GetCenter();
	centre.z = box.min.z + 0.45f * (box.max.z - box.min.z);
	Vec3 point = pTarget->GetEntity()->GetWorldTM() * centre;

	// where it will be when the shell arrives
	const SAmmoParams* pParams = g_pGame->GetWeaponSystem()->GetAmmoParams(pAmmoClass);
	if (pParams && pParams->speed > 1.0f)
	{
		if (IPhysicalEntity* pPhysics = pTarget->GetEntity()->GetPhysics())
		{
			pe_status_dynamics dyn;
			if (pPhysics->GetStatus(&dyn))
				point += dyn.v * ((point - firingPos).GetLength() / pParams->speed);
		}
		// and the drop of the shell on the way (the AI itself does not count it for this kind of ammo)
		if (pParams->pParticleParams && !is_unused(pParams->pParticleParams->gravity) && pParams->pParticleParams->gravity.z < 0.0f)
		{
			const float flightTime = (point - firingPos).GetLength() / pParams->speed;
			point.z -= 0.5f * pParams->pParticleParams->gravity.z * flightTime * flightTime;
		}
	}

	const float range = (point - firingPos).GetLength();
	const Vec3 want = (point - firingPos).GetNormalizedSafe(dir);
	const float turn = RAD2DEG(acos_tpl(CLAMP(want.Dot(dir), -1.0f, 1.0f)));
	if (turn > kAIAimMaxTurn)
	{
		CryLogAlways("[CXP_VEH] ai shot %s at %s: the barrel is %.1f deg off the vehicle, the shot stays as it is",
			pActor->GetEntity()->GetName(), pTarget->GetEntity()->GetName(), turn);
		return;
	}

	const float halfError = DEG2RAD(max(0.0f, g_pGameCVars->g_cxpTankAIError) * 0.5f);
	dir = (halfError > 0.0001f) ? ConeDir(want, halfError) : want;

	CryLogAlways("[CXP_VEH] ai shot %s (%s) at %s: range %.0f m, the bot aimed %.1f m from the hull centre, shot turned %.2f deg, error %.2f deg",
		pActor->GetEntity()->GetName(), pAmmoClass->GetName(), pTarget->GetEntity()->GetName(), range, (aimedAt - point).GetLength(), turn,
		RAD2DEG(acos_tpl(CLAMP(want.Dot(dir), -1.0f, 1.0f))));
}
