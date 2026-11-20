// -------------------------------------------------------------------------
// Crytek Source File.
// Copyright (C) Crytek GmbH, 2001-2008.
// -------------------------------------------------------------------------
#ifndef __AMMOPARAMS_H__
#define __AMMOPARAMS_H__

#pragma once

#include <IItemSystem.h>
#include <IWeapon.h>

struct SScaledEffectParams
{
	const char* ppname;
	float radius;
	float delay;
	float fadeInTime;
	float fadeOutTime;
	float maxValue;
	float aiObstructionRadius;

	SScaledEffectParams(const IItemParamsNode* scaledEffect);
};

struct SCollisionParams
{
	IParticleEffect*	pParticleEffect;
	const char*				sound;
	float							scale;

	SCollisionParams(const IItemParamsNode* collision);
	~SCollisionParams();
};

struct SExplosionParams
{
	float minRadius;
	float maxRadius;
	float minPhysRadius;
	float maxPhysRadius;
	float pressure;
	float holeSize;
	float terrainHoleSize;
	IParticleEffect* pParticleEffect;
	const char *effectName;
	float effectScale;
	string type;
	int		hitTypeId;
	float maxblurdist;

	SExplosionParams(const IItemParamsNode* explosion);
	~SExplosionParams();
};

struct SFlashbangParams
{
	float maxRadius;
	float blindAmount;
	float flashbangBaseTime;

	SFlashbangParams(const IItemParamsNode* flashbang);
};

// CXP: осколки, разлетающиеся при взрыве снаряда. Читаются из блока <fragments>
// в XML патрона, выпускаются в CProjectile::SpawnFragments.
struct SFragmentParams
{
	int		count;									// сколько осколков выпустить
	string	ammoType;								// имя патрона-осколка (XML из папки Ammo)
	int		damage;									// урон осколка у самой точки взрыва
	float	speed;									// скорость осколка, м/с (0 = скорость из XML патрона-осколка)
	float	damageDropPerMeter;			// сколько урона осколок теряет за каждый метр от точки взрыва
	float	damageDropMinDistance;	// до этого расстояния от взрыва урон не падает
	string	hitType;								// тип урона; "bullet" - осколок считается пулей
	// Форма разлёта (pattern): "sphere" - равномерно во все стороны (по умолчанию);
	// "wall" - "стена": граната будто стоит вертикально, и большая часть осколков летит
	// перпендикулярно её стенкам - поясом вокруг горизонтали, а вверх и вниз - мало.
	bool	wall;										// pattern = "wall"
	float	wallSpread;							// толщина пояса: разброс угла над/под горизонтом, градусы (сигма)
	float	wallCaps;								// доля осколков, летящих равномерно во все стороны (сюда же верх и низ)
	float	wallBounceHeight;				// земля под взрывом ближе этого (м) - нижняя половина пояса отскакивает вверх; 0 = нет
	float	visibleShare;						// доля осколков, которые видны (модель-трассер); остальные летят невидимыми

	SFragmentParams(const IItemParamsNode* fragments);
};

struct STrailParams
{
	const char* sound;
	const char*	effect;
	const char* effect_fp;
	float				scale;
	bool				prime;

	STrailParams(const IItemParamsNode* trail);
};

struct SWhizParams
{
	const char* sound;
	float				speed;

	SWhizParams(const IItemParamsNode* whiz);
};


// this structure holds cached XML attributes for fast acccess
struct SAmmoParams
{
	//flags
	uint	flags;
	int		serverSpawn;
	int		predictSpawn;

	// common parameters
	float	lifetime;
	float	showtime;
	ushort aiType;
	int		bulletType;
	int		hitPoints;
	bool   noBulletHits;
	bool	quietRemoval;
	float sleepTime;

	// physics parameters
	EPhysicalizationType	physicalizationType;
	float mass;
	float speed;
	int		maxLoggedCollisions;
	int		traceable;
	Vec3	spin;
	Vec3	spinRandom;

	ISurfaceType*							pSurfaceType;
	pe_params_particle*				pParticleParams;

	// firstperson geometry
	IStatObj*	fpGeometry;
	Matrix34	fpLocalTM;

	SScaledEffectParams*	pScaledEffect;
	SCollisionParams*			pCollision;
	SExplosionParams*			pExplosion;
	SFlashbangParams*			pFlashbang;
	SFragmentParams*			pFragments;		// CXP: 0, если в XML нет блока <fragments>
	string	vehicleHitType;					// CXP: тип урона, которым патрон бьёт по технике (<params> vehicle_hit_type); "" = как по всему
	SWhizParams*					pWhiz;
	SWhizParams*					pRicochet;
	STrailParams*					pTrail;
	STrailParams*					pTrailUnderWater;

	const IEntityClass*			pEntityClass;
	const IItemParamsNode*	pItemParams;

	SAmmoParams(const IItemParamsNode* pItemParams_ = 0, const IEntityClass* pEntityClass_=0);
	~SAmmoParams();

	void Init(const IItemParamsNode* pItemParams_, const IEntityClass* pEntityClass_);

	int GetMemorySize() const;

private:
	void LoadFlagsAndParams();
	void LoadPhysics();
	void LoadGeometry();
	void LoadScaledEffect();
	void LoadCollision();
	void LoadExplosion();
	void LoadFlashbang();
	void LoadFragments();	// CXP
	void LoadTrailsAndWhizzes();
};

#endif//__AMMOPARAMS_H__
