/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2004.
-------------------------------------------------------------------------
$Id$
$DateTime$
Description: Projectile

-------------------------------------------------------------------------
History:
- 12:10:2005   11:15 : Created by Marcio Martins

*************************************************************************/
#ifndef __PROJECTILE_H__
#define __PROJECTILE_H__

#if _MSC_VER > 1000
# pragma once
#endif


#include <memory>
#include <IGameObject.h>
#include "IGameRulesSystem.h"
#include "IItemSystem.h"
#include "ItemParamReader.h"
#include "TracerManager.h"
#include "Weapon.h"
#include "AmmoParams.h"


#define MIN_DAMAGE								5

class CProjectile :
	public CGameObjectExtensionHelper<CProjectile, IGameObjectExtension>,
	public IHitListener,	public IGameObjectProfileManager
{
public:
	enum ProjectileTimer
	{
		ePTIMER_LIFETIME	= 0x110,
		ePTIMER_SHOWTIME	= 0x111,
		ePTIMER_STICKY		= 0x112,
		ePTIMER_ACTIVATION= 0x113, // used by EMPField
	};

	CProjectile();
	virtual ~CProjectile();

	// IGameObjectExtension
	virtual bool Init(IGameObject *pGameObject);
	virtual void InitClient(int channelId) {};
	virtual void PostInit(IGameObject *pGameObject);
	virtual void PostInitClient(int channelId) {};
	virtual void Release();
	virtual void FullSerialize( TSerialize ser );
	virtual bool NetSerialize( TSerialize ser, EEntityAspects aspect, uint8 profile, int flags );
	virtual void PostSerialize();
	virtual void SerializeSpawnInfo( TSerialize ser );
	virtual ISerializableInfoPtr GetSpawnInfo();
	virtual void Update( SEntityUpdateContext &ctx, int updateSlot);
	virtual void PostUpdate(float frameTime ) {};
	virtual void PostRemoteSpawn();
	virtual void HandleEvent( const SGameObjectEvent &);
	virtual void ProcessEvent(SEntityEvent &);
	virtual void SetChannelId(uint16 id) {};
	virtual void SetAuthority(bool auth);
	virtual void GetMemoryStatistics(ICrySizer *);
	virtual int  GetMemorySize() { return sizeof(*this); };
	//~IGameObjectExtension

	// IGameObjectProfileManager
	virtual bool SetAspectProfile( EEntityAspects aspect, uint8 profile );
	virtual uint8 GetDefaultProfile( EEntityAspects aspect );
	// ~IGameObjectProfileManager

	virtual void LoadGeometry();
	virtual void Physicalize();
	virtual void SetVelocity(const Vec3 &pos, const Vec3 &dir, const Vec3 &velocity, float speedScale=1.0f);
	virtual void SetParams(EntityId ownerId, EntityId hostId, EntityId weaponId, int fmId, int damage, int hitTypeId);
  virtual void SetDestination(const Vec3& pos){}
  virtual void SetDestination(EntityId targetId){}
	virtual void Launch(const Vec3 &pos, const Vec3 &dir, const Vec3 &velocity, float speedScale=1.0f);
	virtual void Destroy();
	virtual bool IsRemote() const;
	virtual void SetRemote(bool remote);
	virtual void SetTracked(bool tracked);
	virtual void SetSequence(uint16 seqn);
	virtual uint16 GetSequence() const;

	
	virtual void Explode(bool destroy, bool impact=false, const Vec3 &pos=ZERO, const Vec3 &normal=FORWARD_DIRECTION, const Vec3 &vel=ZERO, EntityId targetId=0 );

	// CXP: осколки. SpawnFragments выпускает их при взрыве (по блоку <fragments> в XML),
	// SetFragmentParams помечает пулю как осколок и задаёт падение урона,
	// GetFragmentDamage считает урон осколка по расстоянию от точки взрыва.
	virtual void SpawnFragments(const Vec3 &pos, const Vec3 &shotDir, const Vec3 &surfacePos, const Vec3 &surfaceNormal);
	// CXP_WPN_07: заряд прилип к поверхности - вернуть нормаль от неё наружу. Обычный снаряд ни к чему не прилипает.
	virtual bool GetFragmentSurfaceNormal(Vec3 &normal) const { return false; }
	void SetFragmentParams(float damageDropPerMeter, float damageDropMinDistance, bool visualOnly = false);
	// CXP coop: what a blast gives its fragments. The server fills it from its own projectile (SpawnFragments),
	// a client from the blast it received (SpawnVisualFragments): the same CXP_FragmentDirections gives both
	// the shape of the cloud, the real hits are counted by the server.
	struct SCXPFragBlast
	{
		const SAmmoParams *pAmmoParams;
		Vec3 pos;					// the blast point
		Vec3 shotDir;				// direction of flight
		Vec3 surfacePos;			// the impact point (= pos without an impact)
		Vec3 surfaceNormal;			// the impact normal (zero without an impact)
		IPhysicalEntity *pHit;		// the body the shell hit (for the "cone" pattern)
		bool hasStuckNormal;		// a charge stuck to a surface
		Vec3 stuckNormal;			// ... and the normal away from it
		EntityId ownerId;
		EntityId weaponId;
		EntityId projectileId;		// the exploding projectile (its id in the wall blast)
		int fmId;
		bool visualOnly;			// a client's copy: seen and heard, no damage
	};
	// CXP coop: the fragments' launch, shared by the server (real ones) and the clients
	// (visual only: seen and heard, no damage - the server's fragments do it)
	static int LaunchFragments(const SCXPFragBlast &blast);
	static void SpawnVisualFragments(const ExplosionInfo &explosionInfo);
	bool IsFragment() const { return m_isFragment; }
	int GetFragmentDamage(const Vec3 &hitPos) const;

	virtual void TrailSound(bool enable, const Vec3 &dir=Vec3(0.0f,1.0f,0.0f));
	virtual void WhizSound(bool enable, const Vec3 &pos, const Vec3 &dir);
	virtual void TrailEffect(bool enable, bool underWater = false);
	virtual void FlashbangEffect(const SFlashbangParams* flashbang);
	virtual void ScaledEffect(const SScaledEffectParams* scaledEffect);
	virtual void EndScaledEffect(const SScaledEffectParams* scaledEffect);

	virtual void Ricochet(EventPhysCollision *pCollision);
	virtual void RicochetSound(const Vec3 &pos, const Vec3 &dir);

	virtual int AttachEffect(bool attach, int id, const char *name=0, const Vec3 &offset=Vec3(0.0f,0.0f,0.0f), const Vec3 &dir=Vec3(0.0f,1.0f,0.0f), float scale=1.0f, bool bParticlePrime = true);

  EntityId GetOwnerId()const;

	float GetSpeed() const;
	inline float GetLifeTime() const { return m_pAmmoParams? m_pAmmoParams->lifetime : 0.0f; }
	bool IsPredicted() const { return m_pAmmoParams? m_pAmmoParams->predictSpawn != 0 : false; }

	//IHitListener
	virtual void OnHit(const HitInfo&);
	virtual void OnExplosion(const ExplosionInfo&);
	virtual void OnServerExplosion(const ExplosionInfo&);

	//Helper function to initialize particle params in exceptional cases
	void SetDefaultParticleParams(pe_params_particle *pParams);

	const SAmmoParams *GetParams() const { return m_pAmmoParams; };

	virtual void InitWithAI( );

protected:
	CWeapon *GetWeapon();

	IEntitySoundProxy *GetSoundProxy();

private:
	struct SFragmentSoundBudget;
	std::shared_ptr<SFragmentSoundBudget> m_fragmentSounds;
	bool CanPlayFragmentSound() const;
	void CountFragmentSound();

protected:
	template<typename T> T GetParam(const char *name, T &def)
	{
		T v(def);
		if (m_pAmmoParams)
		{
			const IItemParamsNode *params = m_pAmmoParams->pItemParams->GetChild("params");
			if (params)
			{
				CItemParamReader reader(params);
				reader.Read(name, v);
			}
		}
		return v;
	}
	
	const SAmmoParams			*m_pAmmoParams;

	IPhysicalEntity *m_pPhysicalEntity;

	int				m_whizSoundId;
	int				m_trailSoundId;
	int				m_trailEffectId;
	int				m_trailUnderWaterId;
	Vec3			m_last;

	EntityId	m_ownerId;
	EntityId	m_hostId;
	EntityId	m_weaponId;
	int				m_fmId;
	int				m_damage;
  int       m_hitTypeId;
	bool			m_destroying;
	bool			m_tracked;

	// CXP: эта пуля - осколок взрыва (см. SetFragmentParams)
	bool			m_isFragment;
	float			m_fragDamageDropPerMeter;
	float			m_fragDamageDropMinDistance;
	// CXP coop: a client's fragment only for the view (no hit is sent)
	bool			m_fragmentVisualOnly;
	// CXP_WPN_03: во что попал снаряд (ставит CRocket::HandleEvent перед Explode) -
	// для осколков "конусом": по этому телу ищется задняя сторона препятствия
	IPhysicalEntity *m_cxpHitPhysics;
	float			m_cxpStoppedTime;	// CXP_WPN_05: сколько секунд пуля с destroy_when_stopped не двигается
	// CXP_WPN_06: модель-трассер пули с hide_model_when_stopped
	bool			m_cxpModelOffLine;	// пуля остановилась или сошла со своей линии полёта
	bool			m_cxpModelHidden;	// модель спрятала эта проверка; пуля полетела дальше - модель вернётся
	bool			m_cxpSpeedSeen;		// физика хоть раз отдала ненулевую скорость, значит, её показаниям можно верить
	int				m_cxpStillFrames;	// сколько кадров подряд пуля не сдвинулась
  
	bool      m_firstDropApplied;
	Vec3			m_initial_pos;
	Vec3			m_initial_dir;	
	Vec3			m_initial_vel;

	bool			m_remote;
	uint16		m_seq;

	float			m_totalLifetime;
	float			m_scaledEffectval;
	bool			m_scaledEffectSignaled;

	int				m_hitPoints;
	bool      m_noBulletHits;
	bool			m_hitListener;

	IPhysicalEntity *m_obstructObject;
};

#endif
