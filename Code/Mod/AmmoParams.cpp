// -------------------------------------------------------------------------
// Crytek Source File.
// Copyright (C) Crytek GmbH, 2001-2008.
// -------------------------------------------------------------------------
#include "StdAfx.h"
#include "AmmoParams.h"
#include "ItemParamReader.h"
#include "GameRules.h"

SScaledEffectParams::SScaledEffectParams(const IItemParamsNode* scaledEffect)
: ppname(0)
, radius(0.0f)
, delay(2.0f)
, fadeInTime(1.0f)
, fadeOutTime(1.0f)
, maxValue(1.0f)
, aiObstructionRadius(5.0f)
{
	CItemParamReader reader(scaledEffect);
	reader.Read("postEffect", ppname);
	if (ppname)
	{
		reader.Read("radius", radius);
		reader.Read("delay", delay);
		reader.Read("fadeintime", fadeInTime);
		reader.Read("fadeouttime", fadeOutTime);
		reader.Read("maxvalue", maxValue);
		reader.Read("AIObstructionRadius", aiObstructionRadius);
	}
}

SCollisionParams::SCollisionParams(const IItemParamsNode* collision)
: pParticleEffect(0)
, sound(0)
, scale(1.0f)
{
	CItemParamReader reader(collision);

	reader.Read("sound", sound);
	reader.Read("scale", scale);

	const char* effect;
	reader.Read("effect", effect);

	if (effect && effect[0])
	{
		pParticleEffect = gEnv->p3DEngine->FindParticleEffect(effect);
		if (pParticleEffect)
			pParticleEffect->AddRef();
	}
}

SCollisionParams::~SCollisionParams()
{
	SAFE_RELEASE(pParticleEffect);
}

SExplosionParams::SExplosionParams(const IItemParamsNode* explosion)
: minRadius(2.5f)
, maxRadius(5.0f)
, minPhysRadius(2.5f)
, maxPhysRadius(5.0f)
, pressure(200.0f)
, holeSize(0.0f)
, terrainHoleSize(3.0f)
, effectScale(1)
, effectName(0)
, maxblurdist(10)
, hitTypeId(0)
, pParticleEffect(0)
, decalSize(1.0f)	// CXP_WPN_05
, decalLifetime(30.0f)
, screenFlash(0.0f)
, screenFlashRadius(40.0f)
, screenFlashTime(0.35f)
{
	const char* effect = 0;

	CItemParamReader reader(explosion);
	reader.Read("max_radius", maxRadius);
	minRadius = maxRadius * 0.8f;
	maxPhysRadius = min(maxRadius, 5.0f);
	minPhysRadius = maxPhysRadius * 0.8f;

	reader.Read("min_radius", minRadius);
	reader.Read("min_phys_radius", minPhysRadius);
	reader.Read("max_phys_radius", maxPhysRadius);
	reader.Read("pressure", pressure);
	reader.Read("hole_size", holeSize);
	reader.Read("terrain_hole_size", terrainHoleSize);
	reader.Read("effect", effect);
	reader.Read("effect_scale", effectScale);
	reader.Read("radialblurdist", maxblurdist);
	reader.Read("type", type);
	reader.Read("sound", sound);	// CXP_WPN_04
	reader.Read("decal", decal);	// CXP_WPN_05
	reader.Read("decal_size", decalSize);
	reader.Read("decal_lifetime", decalLifetime);
	reader.Read("screen_flash", screenFlash);
	reader.Read("screen_flash_radius", screenFlashRadius);
	reader.Read("screen_flash_time", screenFlashTime);
	screenFlashTime = max(screenFlashTime, 0.05f);

	CGameRules *pGameRules = g_pGame->GetGameRules();
	if (pGameRules)
		hitTypeId = pGameRules->GetHitTypeId(type.c_str());

	if (effect && effect[0])
	{
		effectName=effect;
		pParticleEffect = gEnv->p3DEngine->FindParticleEffect(effect);
		if (pParticleEffect)
			pParticleEffect->AddRef();
	}
}

SExplosionParams::~SExplosionParams()
{
	SAFE_RELEASE(pParticleEffect);
}

SFlashbangParams::SFlashbangParams(const IItemParamsNode* flashbang)
: maxRadius(25.0f),
blindAmount(0.7f),
flashbangBaseTime(2.5f)
{
	CItemParamReader reader(flashbang);
	reader.Read("max_radius", maxRadius);
	reader.Read("blindAmount", blindAmount);
	reader.Read("flashbangBaseTime", flashbangBaseTime);
}

// CXP: настройки осколков из блока <fragments>. Тип урона здесь только запоминаем
// строкой, а в номер переводим при взрыве: при загрузке XML правил игры ещё может не быть.
SFragmentParams::SFragmentParams(const IItemParamsNode* fragments)
: count(0)
, damage(0)
, speed(0.0f)
, damageDropPerMeter(0.0f)
, damageDropMinDistance(0.0f)
, hitType("bullet")
, wall(false)
, wallSpread(8.0f)
, wallCaps(0.1f)
, wallBounceHeight(1.0f)
, visibleShare(0.1f)
, cone(false)
, coneAngle(40.0f)
, backShare(0.2f)
, backAngle(120.0f)
, exitDepth(1.0f)
, solidDepth(0.0f)	// CXP_WPN_05
, coreDamage(0)
, coreDropPerMeter(0.0f)
, spread(0.0f)	// CXP_WPN_07
, carry(1.0f)	// CXP_WPN_07
{
	CItemParamReader reader(fragments);
	reader.Read("count", count);
	reader.Read("ammo_type", ammoType);
	reader.Read("damage", damage);
	reader.Read("speed", speed);
	reader.Read("damage_drop_per_meter", damageDropPerMeter);
	reader.Read("damage_drop_min_distance", damageDropMinDistance);
	reader.Read("hit_type", hitType);

	string pattern;
	reader.Read("pattern", pattern);
	wall = !stricmp(pattern.c_str(), "wall");
	cone = !stricmp(pattern.c_str(), "cone");	// CXP_WPN_03
	reader.Read("wall_spread", wallSpread);
	reader.Read("wall_caps", wallCaps);
	reader.Read("wall_bounce_height", wallBounceHeight);
	wallSpread = max(0.0f, wallSpread);
	wallCaps = clamp(wallCaps, 0.0f, 1.0f);
	reader.Read("visible_share", visibleShare);
	visibleShare = clamp(visibleShare, 0.0f, 1.0f);
	// CXP_WPN_03: настройки "конуса" (pattern = "cone")
	reader.Read("cone_angle", coneAngle);
	reader.Read("back_share", backShare);
	reader.Read("back_angle", backAngle);
	reader.Read("exit_depth", exitDepth);
	reader.Read("solid_depth", solidDepth);	// CXP_WPN_05
	reader.Read("core_damage", coreDamage);
	reader.Read("core_drop_per_meter", coreDropPerMeter);
	coneAngle = clamp(coneAngle, 0.0f, 180.0f);
	backShare = clamp(backShare, 0.0f, 1.0f);
	backAngle = clamp(backAngle, 0.0f, 360.0f);
	exitDepth = clamp(exitDepth, 0.0f, 5.0f);
	solidDepth = clamp(solidDepth, 0.0f, 20.0f);	// CXP_WPN_05
	coreDamage = max(coreDamage, 0);
	coreDropPerMeter = max(coreDropPerMeter, 0.0f);
	reader.Read("spread", spread);	// CXP_WPN_07
	spread = clamp(spread, 0.0f, 1.0f);
	reader.Read("carry", carry);	// CXP_WPN_07
	carry = max(carry, 0.0f);
}

// CXP_WPN_04: настройки удара за препятствием из блока <wall_blast>
SWallBlastParams::SWallBlastParams(const IItemParamsNode* node)
: damage(0.0f)
, minRadius(1.0f)
, maxRadius(5.0f)
, minPhysRadius(0.5f)
, maxPhysRadius(3.0f)
, angle(170.0f)
, pressure(100.0f)
, holeSize(0.0f)
, type("frag")
, effectScale(1.0f)
, maxBlurDist(0.0f)
, decalSize(1.0f)	// CXP_WPN_05
, decalLifetime(30.0f)
, smokeScale(1.0f)
{
	CItemParamReader reader(node);
	reader.Read("damage", damage);
	reader.Read("min_radius", minRadius);
	reader.Read("max_radius", maxRadius);
	reader.Read("min_phys_radius", minPhysRadius);
	reader.Read("max_phys_radius", maxPhysRadius);
	reader.Read("angle", angle);
	reader.Read("pressure", pressure);
	reader.Read("hole_size", holeSize);
	reader.Read("type", type);
	reader.Read("effect", effect);
	reader.Read("effect_scale", effectScale);
	reader.Read("radialblurdist", maxBlurDist);
	reader.Read("sound", sound);
	reader.Read("decal", decal);	// CXP_WPN_05
	reader.Read("decal_size", decalSize);
	reader.Read("decal_lifetime", decalLifetime);
	reader.Read("smoke_effect", smokeEffect);
	reader.Read("smoke_scale", smokeScale);
	angle = clamp(angle, 1.0f, 360.0f);
}

STrailParams::STrailParams(const IItemParamsNode* trail)
:	sound(0)
, effect(0)
, effect_fp(0)
, scale(1.0f)
, prime(true)
{
	CItemParamReader reader(trail);
	reader.Read("sound", sound);
	if (sound && !sound[0])
		sound = 0;

	reader.Read("effect", effect);
	if (effect && !effect[0])
		effect = 0;
	reader.Read("effect_fp", effect_fp);
	if (effect_fp && !effect_fp[0])
		effect_fp = 0;

	reader.Read("scale", scale);
	reader.Read("prime", prime);
}

SWhizParams::SWhizParams(const IItemParamsNode* whiz)
: sound(0)
, speed(20.0f)
{
	CItemParamReader reader(whiz);
	reader.Read("sound", sound);
	if (sound && !sound[0])
		sound = 0;

	reader.Read("speed", speed);
}

SAmmoParams::SAmmoParams(const IItemParamsNode* pItemParams_, const IEntityClass* pEntityClass_)
: flags(0)
, serverSpawn(0)
, predictSpawn(0)
, lifetime(0.0f)
, showtime(0.0f)
, aiType(AIOBJECT_NONE)
, bulletType(-1)
, hitPoints(-1)
, noBulletHits(false)
, quietRemoval(false)
, destroyWhenStopped(false)
, viewDistRatio(0)	// CXP_WPN_05
, hideModelWhenStopped(false)	// CXP_WPN_06
, physicalizationType(ePT_None)
, mass(1.0f)
, speed(0.0f)
, maxLoggedCollisions(1)
, traceable(0)
, spin(ZERO)
, spinRandom(ZERO)
, pSurfaceType(0)
, pParticleParams(0)
, fpGeometry(0)
, pScaledEffect(0)
, pCollision(0)
, pExplosion(0)
, pFlashbang(0)
, pFragments(0)
, pWallBlast(0)
, pWhiz(0)
, pRicochet(0)
, pTrail(0)
, pTrailUnderWater(0)
, pItemParams(0)
, pEntityClass(0)
, sleepTime(0.0f)
{
	Init(pItemParams_, pEntityClass_);
}

SAmmoParams::~SAmmoParams()
{
	delete pScaledEffect;
	delete pCollision;
	delete pExplosion;
	delete pFlashbang;
	delete pFragments;
	delete pWallBlast;
	delete pWhiz;
	delete pRicochet;
	delete pTrail;
	delete pTrailUnderWater;
	SAFE_RELEASE(pItemParams);
	SAFE_RELEASE(fpGeometry);
}

void SAmmoParams::Init(const IItemParamsNode* pItemParams_, const IEntityClass* pEntityClass_)
{
	pItemParams = pItemParams_;
	pEntityClass = pEntityClass_;

	if (!pItemParams || !pEntityClass)
	{
		assert(0);
		return;
	}

	pItemParams->AddRef();

	LoadFlagsAndParams();
	LoadPhysics();
	LoadGeometry();
	LoadScaledEffect();
	LoadCollision();
	LoadExplosion();
	LoadFlashbang();
	LoadFragments();
	LoadWallBlast();
	LoadTrailsAndWhizzes();
}

int SAmmoParams::GetMemorySize() const
{
	int nSize = sizeof(*this);

	if (pItemParams)
	{
		nSize += pItemParams->GetMemorySize();
	}

	return nSize;
}

void SAmmoParams::LoadFlagsAndParams()
{
	const IItemParamsNode* flagsNode = pItemParams->GetChild("flags");
	if (flagsNode)
	{
		int flag=0;
		CItemParamReader reader(flagsNode);
		reader.Read("ClientOnly", flag); flags |= flag?ENTITY_FLAG_CLIENT_ONLY:0; flag=0;
		reader.Read("ServerOnly", flag); flags |= flag?ENTITY_FLAG_SERVER_ONLY:0; flag=0;
		reader.Read("ServerSpawn", serverSpawn);
		if (serverSpawn)
			reader.Read("PredictSpawn", predictSpawn);
	}

	const IItemParamsNode* paramsNode = pItemParams->GetChild("params");
	if (paramsNode)
	{
		CItemParamReader reader(paramsNode);
		reader.Read("lifetime", lifetime);
		reader.Read("showtime", showtime);
		reader.Read("bulletType",bulletType);
		reader.Read("hitPoints",hitPoints);
		reader.Read("noBulletHits",noBulletHits);
		reader.Read("quietRemoval",quietRemoval);
		reader.Read("destroy_when_stopped", destroyWhenStopped);	// CXP_WPN_04
		reader.Read("view_dist_ratio", viewDistRatio);	// CXP_WPN_05
		reader.Read("hide_model_when_stopped", hideModelWhenStopped);	// CXP_WPN_06
		reader.Read("vehicle_hit_type", vehicleHitType);	// CXP: см. AmmoParams.h
		reader.Read("sleepTime", sleepTime);

		const char* typeName=0;
		reader.Read("aitype", typeName);
		
		if (typeName && typeName[0])
		{
			if (!stricmp(typeName, "grenade"))
				aiType=AIOBJECT_GRENADE;
			else if (!stricmp(typeName, "rpg"))
				aiType=AIOBJECT_RPG;
		}
	}
}

void SAmmoParams::LoadPhysics()
{
	const IItemParamsNode *physics = pItemParams->GetChild("physics");

	if (!physics)
		return;

	const char *typ=physics->GetAttribute("type");
	if (typ)
	{
		if (!strcmpi(typ, "particle"))
		{
			physicalizationType = ePT_Particle;
		}
		else if (!strcmpi(typ, "rigid"))
		{
			physicalizationType = ePT_Rigid;
		}
		else if(!strcmpi(typ, "static"))
		{
			physicalizationType = ePT_Static;
		}
		else
		{
			GameWarning("Unknow physicalization type '%s' for projectile '%s'!", typ, pEntityClass->GetName());
		}
	}

	CItemParamReader reader(physics);
	if(physicalizationType != ePT_Static)
	{
		reader.Read("mass", mass);
		reader.Read("speed", speed);
		reader.Read("max_logged_collisions", maxLoggedCollisions);
		reader.Read("traceable", traceable);
		reader.Read("spin", spin);
		reader.Read("spin_random", spinRandom);
	}

	// material
	const char *material=0;
	reader.Read("material", material);
	if (material)
	{
		pSurfaceType = gEnv->p3DEngine->GetMaterialManager()->GetSurfaceTypeByName(material);
	}

	if (physicalizationType == ePT_Particle)
	{
		pParticleParams = new pe_params_particle();
		float radius=0.005f;
		reader.Read("radius", radius);
		pParticleParams->thickness = radius*2.0f;
		pParticleParams->size = radius*2.0f;
		reader.Read("air_resistance", pParticleParams->kAirResistance);
		reader.Read("water_resistance", pParticleParams->kWaterResistance);
		reader.Read("gravity", pParticleParams->gravity);
		reader.Read("water_gravity", pParticleParams->waterGravity);
		reader.Read("thrust", pParticleParams->accThrust);
		reader.Read("lift", pParticleParams->accLift);
		reader.Read("min_bounce_speed", pParticleParams->minBounceVel);
		reader.Read("pierceability", pParticleParams->iPierceability);

		if (pSurfaceType)
			pParticleParams->surface_idx = pSurfaceType->GetId();

		int flag=0;
		reader.Read("single_contact", flag);
		pParticleParams->flags = flag?particle_single_contact:0; flag=0;
		reader.Read("no_roll", flag);
		pParticleParams->flags |= flag?particle_no_roll:0; flag=0;
		reader.Read("no_spin", flag);
		pParticleParams->flags |= flag?particle_no_spin:0; flag=0;
		reader.Read("no_path_alignment", flag);
		pParticleParams->flags |= flag?particle_no_path_alignment:0; flag=0;

		pParticleParams->mass= mass;
	}
}

void SAmmoParams::LoadGeometry()
{
	const IItemParamsNode *geometry = pItemParams->GetChild("geometry");
	if (!geometry)
		return;

	const IItemParamsNode *firstperson = geometry->GetChild("firstperson");
	if (firstperson)
	{
		const char *modelName = firstperson->GetAttribute("name");

		if (modelName && modelName[0])
		{
			IStatObj* oldGeom = fpGeometry;

			Ang3 angles(0,0,0);
			Vec3 position(0,0,0);
			float scale=1.0f;
			float scaleWidth=1.0f;	// CXP_WPN_05: толщина отдельно от длины (длина модели - ось Y)
			firstperson->GetAttribute("position", position);
			firstperson->GetAttribute("angles", angles);
			firstperson->GetAttribute("scale", scale);
			firstperson->GetAttribute("scale_width", scaleWidth);

			fpLocalTM = Matrix34(Matrix33::CreateRotationXYZ(DEG2RAD(angles)));
			fpLocalTM.Scale(Vec3(scale*scaleWidth, scale, scale*scaleWidth));
			fpLocalTM.SetTranslation(position);

			fpGeometry = gEnv->p3DEngine->LoadStatObj(modelName);
			if (fpGeometry)
				fpGeometry->AddRef();

			if (oldGeom)
				oldGeom->Release();
		}
	}
}

void SAmmoParams::LoadScaledEffect()
{
	const IItemParamsNode* scaledEffect = pItemParams->GetChild("scaledeffect");
	if (scaledEffect)
	{
		pScaledEffect = new SScaledEffectParams(scaledEffect);
		if (!pScaledEffect->ppname)
		{
			delete pScaledEffect;
			pScaledEffect = 0;
		}
	}
}

void SAmmoParams::LoadCollision()
{
	const IItemParamsNode* collision = pItemParams->GetChild("collision");
	if (collision)
	{
		pCollision = new SCollisionParams(collision);
		if (!pCollision->pParticleEffect && !pCollision->sound)
		{
			delete pCollision;
			pCollision = 0;
		}
	}
}

void SAmmoParams::LoadExplosion()
{
	const IItemParamsNode* explosion = pItemParams->GetChild("explosion");
	if (explosion)
		pExplosion = new SExplosionParams(explosion);
}

void SAmmoParams::LoadFlashbang()
{
	const IItemParamsNode* flashbang = pItemParams->GetChild("flashbang");
	if (flashbang)
		pFlashbang = new SFlashbangParams(flashbang);
}

// CXP: блок <fragments> есть только у тех снарядов, которым нужны осколки
void SAmmoParams::LoadFragments()
{
	const IItemParamsNode* fragments = pItemParams->GetChild("fragments");
	if (fragments)
		pFragments = new SFragmentParams(fragments);
}

// CXP_WPN_04: блок <wall_blast> - удар за препятствием
void SAmmoParams::LoadWallBlast()
{
	const IItemParamsNode* wallBlast = pItemParams->GetChild("wall_blast");
	if (wallBlast)
		pWallBlast = new SWallBlastParams(wallBlast);
}

void SAmmoParams::LoadTrailsAndWhizzes()
{
	const IItemParamsNode* whiz = pItemParams->GetChild("whiz");
	if (whiz)
	{
		pWhiz = new SWhizParams(whiz);
		if (!pWhiz->sound)
		{
			delete pWhiz;
			pWhiz = 0;
		}
	}
	
	const IItemParamsNode* ricochet = pItemParams->GetChild("ricochet");
	if (ricochet)
	{
		pRicochet = new SWhizParams(ricochet);
		if (!pRicochet->sound)
		{
			delete pRicochet;
			pRicochet = 0;
		}
	}

	const IItemParamsNode* trail = pItemParams->GetChild("trail");
	if (trail)
	{
		pTrail = new STrailParams(trail);
		if (!pTrail->sound && !pTrail->effect)
		{
			delete pTrail;
			pTrail = 0;
		}
	}

	const IItemParamsNode* trailUnderWater = pItemParams->GetChild("trailUnderWater");
	if (trailUnderWater)
	{
		pTrailUnderWater = new STrailParams(trailUnderWater);
		if (!pTrailUnderWater->sound && !pTrailUnderWater->effect)
		{
			delete pTrailUnderWater;
			pTrailUnderWater = 0;
		}
	}
}
