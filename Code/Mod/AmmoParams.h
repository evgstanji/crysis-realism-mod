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
	string sound;	// CXP_WPN_04: звук удара (<explosion> sound), играется у всех клиентов в CGameRules::ClientExplosion
	// CXP_WPN_05: след удара и вспышка экрана (код - CGameRules::ClientExplosion и ProcessClientExplosionScreenFX)
	string decal;						// материал следа на поверхности; пусто - без следа
	float decalSize;				// размер следа
	float decalLifetime;		// сколько живёт след, с
	float screenFlash;			// на сколько поднять яркость экрана вплотную к удару; 0 - без вспышки
	float screenFlashRadius;	// дальше этого расстояния вспышки нет, м
	float screenFlashTime;	// за сколько секунд вспышка гаснет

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
	// CXP_WPN_03: pattern = "cone" - "конус" (Гаусс). Осколки летят по направлению выстрела:
	// большая часть вылетает из-за препятствия (с его задней стороны), доля backShare - назад, перед ним.
	bool	cone;										// pattern = "cone"
	float	coneAngle;							// ширина конуса вперёд, градусы (полный угол)
	float	backShare;							// доля осколков, летящих назад, перед препятствием
	float	backAngle;							// ширина конуса назад, градусы (полный угол)
	float	exitDepth;							// на какой глубине за точкой удара искать заднюю сторону препятствия, м
	float	solidDepth;						// CXP_WPN_05: задняя сторона глубже exitDepth, но не дальше этого - сплошной блок (мешки, скала): насквозь не летит, м; 0 - не проверять
	int		coreDamage;						// CXP_WPN_05: "сердечник" - один осколок строго по направлению выстрела с этим уроном; 0 - нет
	float	coreDropPerMeter;			// CXP_WPN_05: сколько урона сердечник теряет за метр после damageDropMinDistance
	// CXP_WPN_07: сила разброса: 0 - равномерно, 1 - почти всё собрано в сгустки. Направления выдаёт CXP_FragmentDirections
	float	spread;
	// CXP_WPN_07: какая доля скорости снаряда передаётся осколкам и сносит разлёт вперёд: 1 - вся, 0 - кольцо строго поперёк полёта
	float	carry;
	enum { eMaxRegions = 9 };		// больше сгустков за один взрыв не бывает

	SFragmentParams(const IItemParamsNode* fragments);
};

// CXP_WPN_07: форма разлёта для CXP_FragmentDirections. Её даёт сам взрыв, из XML приходит только сила разброса.
struct SCXPFragShape
{
	Vec3	axis;				// ось разлёта: направление полёта, ось конуса, у пояса гранаты - вертикаль
	float	halfAngle;		// полуугол вокруг оси, радианы; gf_PI - вся сфера
	float	ringWidth;		// толщина кольца поперёк оси (сигма), радианы; 0 - кольца нет
	float	ringShare;		// доля осколков в кольце; меньше 0 - равна силе разброса
	bool	bounce;			// нижняя половина кольца отскакивает от земли
	Vec3	carry;			// снос вперёд: скорость снаряда вдоль преграды, делённая на скорость осколка; ZERO - сноса нет

	SCXPFragShape(const Vec3 &axis_, float halfAngle_)
	: axis(axis_), halfAngle(halfAngle_), ringWidth(0.0f), ringShare(0.0f), bounce(false), carry(ZERO) {}
};

// CXP_WPN_07: что получилось за один взрыв - для вывода в консоль
struct SCXPFragReport
{
	float	strength;									// сила разброса: spread из XML x g_cxpFragSpread
	int		regions;									// сколько сгустков
	int		hits[SFragmentParams::eMaxRegions];	// сколько осколков в каждом
	int		ring;										// сколько осколков в кольце
	int		even;										// сколько летит вне сгустков
};

// CXP_WPN_07: единственный источник разлёта осколков: заполняет pDirs направлениями count осколков одного взрыва.
void CXP_FragmentDirections(const SCXPFragShape &shape, float spread, int count, Vec3 *pDirs, SCXPFragReport *pReport);

// CXP_WPN_04: удар за препятствием (Гаусс). Блок <wall_blast> в XML патрона: снаряд попал в стену,
// у неё нашлась задняя сторона - оттуда срабатывает второй взрыв конусом по направлению выстрела.
// Для земли, людей и техники он не запускается. Запускает CProjectile::SpawnFragments.
struct SWallBlastParams
{
	float	damage;					// урон в центре
	float	minRadius;			// до этого расстояния урон полный, м
	float	maxRadius;			// на этом расстоянии урон 0, м
	float	minPhysRadius;	// то же для толчка предметов, м
	float	maxPhysRadius;
	float	angle;					// ширина конуса, градусы (полный угол; 180 - всё за стеной)
	float	pressure;				// сила толчка
	float	holeSize;				// что ломает взрыв (стёкла, доски)
	string	type;					// тип урона
	string	effect;				// эффект частиц (вспышка, дым)
	float	effectScale;
	float	maxBlurDist;		// радиальное размытие экрана, м
	string	sound;					// звук; пусто - без звука
	string	decal;					// CXP_WPN_05: след на задней стороне; пусто - без следа
	float	decalSize;
	float	decalLifetime;
	string	smokeEffect;		// CXP_WPN_05: дополнительный эффект дыма за стеной; пусто - нет
	float	smokeScale;

	SWallBlastParams(const IItemParamsNode* node);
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
	bool	destroyWhenStopped;	// CXP_WPN_04: <params> destroy_when_stopped - убрать пулю, если физика её остановила
	int		viewDistRatio;		// CXP_WPN_05: <params> view_dist_ratio - дальность прорисовки модели снаряда; 0 - как решит движок, 255 - самая большая
	bool	hideModelWhenStopped;	// CXP_WPN_06: <params> hide_model_when_stopped - модель-трассер видна, только пока пуля летит по своей линии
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
	SWallBlastParams*			pWallBlast;		// CXP_WPN_04: 0, если в XML нет блока <wall_blast>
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
	void LoadWallBlast();	// CXP_WPN_04
	void LoadTrailsAndWhizzes();
};

#endif//__AMMOPARAMS_H__
