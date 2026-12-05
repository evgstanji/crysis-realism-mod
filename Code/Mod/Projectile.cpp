/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2004.
-------------------------------------------------------------------------
$Id$
$DateTime$

-------------------------------------------------------------------------
History:
- 18:10:2005   14:14 : Created by Marcio Martins

*************************************************************************/
#include "StdAfx.h"
#include "Game.h"
#include "GameCVars.h"
#include "Projectile.h"
#include "CoopAI.h"
#include "Bullet.h"
#include "WeaponSystem.h"
#include "ISerialize.h"
#include "IGameObject.h"

#include <IEntitySystem.h>
#include <ISound.h>
#include <IItemSystem.h>
#include <IAgent.h>
#include "IVehicleSystem.h"	// CXP_WPN_04: удар за стеной не запускается для техники
#include "ItemParamReader.h"
#include "GameRules.h"
#include "Environment/BattleDust.h"

#include "HUD/HUD.h"

struct CProjectile::SFragmentSoundBudget
{
	// One-shots can outlive their projectiles. Cap all starts for this blast,
	// including virtual events, so those sounds cannot overlap past the limit.
	int remaining = 4;
};

//------------------------------------------------------------------------
CProjectile::CProjectile()
: m_whizSoundId(INVALID_SOUNDID),
	m_trailSoundId(INVALID_SOUNDID),
	m_trailEffectId(-1),
	m_trailUnderWaterId(-1),
	m_pPhysicalEntity(0),
	m_pAmmoParams(0),
	m_destroying(false),
	m_tracked(false),
	m_isFragment(false),
	m_fragDamageDropPerMeter(0.0f),
	m_fragDamageDropMinDistance(0.0f),
	m_fragmentVisualOnly(false),
	m_cxpHitPhysics(0),
	m_cxpStoppedTime(0.0f),
	m_cxpModelOffLine(false),
	m_cxpModelHidden(false),
	m_cxpSpeedSeen(false),
	m_cxpStillFrames(0),
	m_remote(false),
	m_totalLifetime(0.0f),
	m_scaledEffectval(0.0f),
	m_obstructObject(0),
  m_hitTypeId(0),
	m_scaledEffectSignaled(false),
	m_hitListener(false),
	m_hitPoints(-1),
	m_noBulletHits(false),
	m_initial_pos(ZERO),
	m_initial_dir(ZERO),
	m_initial_vel(ZERO),
	m_seq(0)
{
}

//------------------------------------------------------------------------
CProjectile::~CProjectile()
{
	SetTracked(false);
	EndScaledEffect(m_pAmmoParams->pScaledEffect);

	GetGameObject()->ReleaseProfileManager(this);
	GetGameObject()->EnablePhysicsEvent(false, eEPE_OnCollisionLogged);

	if (m_obstructObject)
		gEnv->pPhysicalWorld->DestroyPhysicalEntity(m_obstructObject);

	if(m_hitListener)
		if (CGameRules * pGameRules = g_pGame->GetGameRules())
			pGameRules->RemoveHitListener(this);
	
	if (g_pGame)
		g_pGame->GetWeaponSystem()->RemoveProjectile(this);
}

//------------------------------------------------------------------------
bool CProjectile::SetAspectProfile( EEntityAspects aspect, uint8 profile )
{
	//if (m_pAmmoParams->physicalizationType == ePT_None)
		//return true;

	if (aspect == eEA_Physics)
	{
		Vec3 spin(m_pAmmoParams->spin);
		Vec3 spinRandom(BiRandom(m_pAmmoParams->spinRandom.x), BiRandom(m_pAmmoParams->spinRandom.y), BiRandom(m_pAmmoParams->spinRandom.z));
		spin += spinRandom;
		spin = DEG2RAD(spin);

		switch (profile)
		{
		case ePT_Particle:
			{
				if (m_pAmmoParams->pParticleParams)
				{
					m_pAmmoParams->pParticleParams->wspin = spin;
					if (!m_initial_dir.IsZero() && !gEnv->bServer)
						m_pAmmoParams->pParticleParams->heading=m_initial_dir;
				}

				SEntityPhysicalizeParams params;
				params.type = PE_PARTICLE;
				params.mass = m_pAmmoParams->mass;
				if (m_pAmmoParams->pParticleParams)
					params.pParticle = m_pAmmoParams->pParticleParams;

				GetEntity()->Physicalize(params);
			}
			break;
		case ePT_Rigid:
			{
				SEntityPhysicalizeParams params;
				params.type = PE_RIGID;
				params.mass = m_pAmmoParams->mass;
				params.nSlot = 0;

				GetEntity()->Physicalize(params);

				pe_action_set_velocity velocity;
				m_pPhysicalEntity = GetEntity()->GetPhysics();
				velocity.w = spin;
				m_pPhysicalEntity->Action(&velocity);

				if (m_pAmmoParams->pSurfaceType)
				{
					int sfid = m_pAmmoParams->pSurfaceType->GetId();

					pe_params_part part;
					part.ipart = 0;

					GetEntity()->GetPhysics()->GetParams(&part);
					for (int i=0; i<part.nMats; i++)
						part.pMatMapping[i] = sfid;
				}
			}
			break;

		case ePT_Static:
			{
				SEntityPhysicalizeParams params;
				params.type = PE_STATIC;
				params.nSlot = 0;

				GetEntity()->Physicalize(params);

				if (m_pAmmoParams->pSurfaceType)
				{
					int sfid = m_pAmmoParams->pSurfaceType->GetId();

					pe_params_part part;
					part.ipart = 0;

					if (GetEntity()->GetPhysics()->GetParams(&part))
						if (!is_unused(part.pMatMapping))
							for (int i=0; i<part.nMats; i++)
								part.pMatMapping[i] = sfid;
				}
			}
			break;
		case ePT_None:
		case ePT_StuckToEntity:
			{
				SEntityPhysicalizeParams params;
				params.type = PE_NONE;
				params.nSlot = 0;

				GetEntity()->Physicalize(params);
			}
			break;
		}

		m_pPhysicalEntity = GetEntity()->GetPhysics();

		if (m_pPhysicalEntity)
		{
			pe_simulation_params simulation;
			simulation.maxLoggedCollisions = m_pAmmoParams->maxLoggedCollisions;

			pe_params_flags flags;
			flags.flagsOR = pef_log_collisions|(m_pAmmoParams->traceable?pef_traceable:0);

			pe_params_part colltype;
			colltype.flagsAND=~geom_colltype_explosion;

			m_pPhysicalEntity->SetParams(&simulation);
			m_pPhysicalEntity->SetParams(&flags);
			m_pPhysicalEntity->SetParams(&colltype);
		}
	}

	return true;
}

//------------------------------------------------------------------------
bool CProjectile::NetSerialize(TSerialize ser, EEntityAspects aspect, uint8 profile, int pflags)
{
	if (aspect == eEA_Physics)
	{
		pe_type type = PE_NONE;
		switch (profile)
		{
		case ePT_Rigid:
			type = PE_RIGID;
			break;
		case ePT_Particle:
			type = PE_PARTICLE;
			break;
		case ePT_None:
			return true;
		case ePT_Static:
			{
				Vec3 pos = GetEntity()->GetWorldPos();
				Quat ori = GetEntity()->GetWorldRotation();
				ser.Value("pos", pos, 'wrld');
				ser.Value("ori", ori, 'ori1');
				if (ser.IsReading())
					GetEntity()->SetWorldTM( Matrix34::Create( Vec3(1,1,1), ori, pos ) );
			}
			return true;
		default:
			return false;
		}

		IEntityPhysicalProxy * pEPP = (IEntityPhysicalProxy *) GetEntity()->GetProxy(ENTITY_PROXY_PHYSICS);
		if (ser.IsWriting())
		{
			if (!pEPP || !pEPP->GetPhysicalEntity() || pEPP->GetPhysicalEntity()->GetType() != type)
			{
				gEnv->pPhysicalWorld->SerializeGarbageTypedSnapshot( ser, type, 0 );
				return true;
			}
		}
		else if (!pEPP)
		{
			return false;
		}

		pEPP->SerializeTyped( ser, type, pflags );
	}
	return true;
}

//------------------------------------------------------------------------
bool CProjectile::Init(IGameObject *pGameObject)
{
	SetGameObject(pGameObject);

	g_pGame->GetWeaponSystem()->AddProjectile(GetEntity(), this);

	if (!GetGameObject()->CaptureProfileManager(this))
		return false;

	m_pAmmoParams = g_pGame->GetWeaponSystem()->GetAmmoParams(GetEntity()->GetClass());

	if (0 == (GetEntity()->GetFlags() & (ENTITY_FLAG_CLIENT_ONLY | ENTITY_FLAG_SERVER_ONLY)))
		if (!m_pAmmoParams->predictSpawn)
			if (!GetGameObject()->BindToNetwork())
				return false;

	GetGameObject()->EnablePhysicsEvent(true, eEPE_OnCollisionLogged);

	LoadGeometry();
	Physicalize();

	IEntityRenderProxy *pProxy = static_cast<IEntityRenderProxy *>(GetEntity()->GetProxy(ENTITY_PROXY_RENDER));
	if (pProxy && pProxy->GetRenderNode())
	{
		pProxy->GetRenderNode()->SetViewDistRatio(255);
		pProxy->GetRenderNode()->SetLodRatio(255);
	}

	float lifetime = m_pAmmoParams->lifetime;
	if (lifetime > 0.0f)
		GetEntity()->SetTimer(ePTIMER_LIFETIME, (int)(lifetime*1000.0f));

	float showtime = m_pAmmoParams->showtime;
	if (showtime > 0.0f)
	{
		GetEntity()->SetSlotFlags(0, GetEntity()->GetSlotFlags(0)&(~ENTITY_SLOT_RENDER));
		GetEntity()->SetTimer(ePTIMER_SHOWTIME, (int)(showtime*1000.0f));
	}
	else
		GetEntity()->SetSlotFlags(0, GetEntity()->GetSlotFlags(0)|ENTITY_SLOT_RENDER);

	// Only for bullets
	m_hitPoints = m_pAmmoParams->hitPoints;
	m_hitListener = false;
	if(m_hitPoints>0)
	{
		//Only projectiles with hit points are hit listeners
		g_pGame->GetGameRules()->AddHitListener(this);
		m_hitListener = true;
		m_noBulletHits = m_pAmmoParams->noBulletHits;
	}

	if (m_tracked) // if this is true here, it means m_tracked was serialized from spawn info
	{
		m_tracked=false;
		SetTracked(true);
	}

	return true;
}

//------------------------------------------------------------------------
void CProjectile::PostInit(IGameObject *pGameObject)
{
	GetGameObject()->EnableUpdateSlot(this, 0);
}

//------------------------------------------------------------------------
void CProjectile::Release()
{
	delete this;
}

//------------------------------------------------------------------------
void CProjectile::FullSerialize(TSerialize ser)
{
	assert(ser.GetSerializationTarget() != eST_Network);

	ser.Value("Remote", m_remote);
	// m_tracerpath should be serialized but the template-template stuff doesn't work under VS2005
	ser.Value("Owner", m_ownerId, 'eid');
	ser.Value("Weapon", m_weaponId, 'eid');
	ser.Value("TrailEffect", m_trailEffectId);
	ser.Value("TrailSound", m_trailSoundId);
	ser.Value("WhizSound", m_whizSoundId);
	ser.Value("Damage", m_damage);
	ser.Value("Destroying", m_destroying);
	ser.Value("LastPos", m_last);
	ser.Value("InitialPos", m_initial_pos);
	ser.Value("ScaledEffectSignaled", m_scaledEffectSignaled);
	ser.Value("HitListener", m_hitListener);
	ser.Value("HitPoints", m_hitPoints);

	bool wasVisible = false;
	if(ser.IsWriting())
		wasVisible = (GetEntity()->GetSlotFlags(0)&(ENTITY_SLOT_RENDER))?true:false;
	ser.Value("Visibility", wasVisible);
	if(ser.IsReading())
	{
		if(wasVisible)
			GetEntity()->SetSlotFlags(0, GetEntity()->GetSlotFlags(0)|ENTITY_SLOT_RENDER);
		else
			GetEntity()->SetSlotFlags(0, GetEntity()->GetSlotFlags(0)&(~ENTITY_SLOT_RENDER));
		InitWithAI();
	}
}

//------------------------------------------------------------------------
void CProjectile::Update(SEntityUpdateContext &ctx, int updateSlot)
{
	FUNCTION_PROFILER(GetISystem(), PROFILE_GAME);

	if (updateSlot!=0)
		return;

	float color[4] = {1,1,1,1};
	bool bDebug = g_pGameCVars->i_debug_projectiles > 0;

	if(bDebug)
		gEnv->pRenderer->Draw2dLabel(50,15,2.0f,color,false,"Projectile: %s",GetEntity()->GetClass()->GetName());

	Vec3 pos = GetEntity()->GetWorldPos();

	ScaledEffect(m_pAmmoParams->pScaledEffect);

	// update whiz
	// CXP: звук пролёта пули. В ванили - только если пуля прошла не дальше 4.7 м от НОГ игрока, а
	// звук ставился там, где пуля входит в эту сферу. Теперь расстояние меряется от камеры (там же
	// слушатель звука), звук ставится в точку, где пуля ближе всего к голове, а сверхзвуковая пуля
	// (быстрее 343 м/с) слышна до g_cxpWhizRadius м - это щелчок; дальность самого звукового события
	// поднята в банке физики (Tools\fmod\rebuild_bullet_impacts.py --whiz-range).
	// CXP coop: звук слышит только игрок этого компьютера - по своей камере. Дозвуковые пули
	// (пистолет, дробь) и осколки гранат - как в ванили, 4.7 м.
	if (m_pAmmoParams->pWhiz && CanPlayFragmentSound())
	{
		if (m_whizSoundId == INVALID_SOUNDID)
		{
			IActor *pActor = g_pGame->GetIGameFramework()->GetClientActor();
			if (pActor && (m_ownerId != pActor->GetEntityId()))
			{
				float probability = 0.85f;

				if (Random()<=probability)
				{
					Lineseg line(m_last, pos);
					const Vec3 head = GetISystem()->GetViewCamera().GetPosition();
					const float speed = (pos - m_last).GetLength() / max(ctx.fFrameTime, 0.001f);
					const bool supersonic = speed > 343.0f && !IsFragment();
					const float radius = supersonic ? max(4.7f, g_pGameCVars->g_cxpWhizRadius) : 4.7f;

					float t;
					float distanceSq=Distance::Point_LinesegSq(head, line, t);

					// пуля ближе всего к голове именно на этом отрезке кадра
					if (distanceSq < radius*radius && t>0.0f && t<1.0f && distanceSq >= 0.65f*0.65f)
					{
						const Vec3 closest = line.start + (line.end - line.start) * t;
						WhizSound(true, closest, (pos-m_last).GetNormalized());
						if (g_pGameCVars->g_cxpWhizDebug && m_whizSoundId != INVALID_SOUNDID)
							CryLogAlways("[CXP] whiz %s %.0f m/s %.1f m%s", GetEntity()->GetClass()->GetName(),
								speed, cry_sqrtf(distanceSq), supersonic ? " crack" : "");
					}
				}
			}
		}
	}

	if (m_trailSoundId==INVALID_SOUNDID)
		TrailSound(true);

	// CXP_WPN_06: модель-трассер видна, только пока пуля летит по своей линии. Остановившись о поверхность,
	// пуля ещё живёт, её модель остаётся на месте удара, и длинный трассер выглядит лучом поперёк выстрела.
	if (m_pAmmoParams->hideModelWhenStopped && m_pPhysicalEntity && m_pPhysicalEntity->GetType() == PE_PARTICLE)
	{
		m_cxpStillFrames = ((pos - m_last).len2() < 0.0001f) ? m_cxpStillFrames + 1 : 0;

		const char *offReason = 0;
		pe_params_particle particle;
		if (m_pPhysicalEntity->GetParams(&particle))
		{
			if (particle.velocity >= 1.0f)
				m_cxpSpeedSeen = true;
			if ((m_cxpSpeedSeen && particle.velocity < 1.0f) || m_cxpStillFrames >= 2)
				offReason = "stopped";
			else if (particle.heading.len2() > 0.5f && m_initial_dir.len2() > 0.5f && particle.heading.Dot(m_initial_dir) < 0.85f)
				offReason = "deflected";	// разворот больше чем на 30 градусов
		}
		else if (m_cxpStillFrames >= 2)
			offReason = "stopped";
		m_cxpModelOffLine = (offReason != 0);

		const uint32 slotFlags = GetEntity()->GetSlotFlags(0);
		if (m_cxpModelOffLine && (slotFlags & ENTITY_SLOT_RENDER))
		{
			GetEntity()->SetSlotFlags(0, slotFlags & (~ENTITY_SLOT_RENDER));
			m_cxpModelHidden = true;
			static int s_cxpHideLogged = 0;	// несколько строк за запуск, для проверки в игре
			if (s_cxpHideLogged < 8)
			{
				++s_cxpHideLogged;
				CryLogAlways("[CXP_WPN] %s: tracer hidden (%s) after %.2f s, %.0f m from the muzzle",
					GetEntity()->GetClass()->GetName(), offReason, m_totalLifetime, (pos - m_initial_pos).len());
			}
		}
		else if (!m_cxpModelOffLine && m_cxpModelHidden)
		{
			GetEntity()->SetSlotFlags(0, slotFlags | ENTITY_SLOT_RENDER);
			m_cxpModelHidden = false;
		}
	}

	// CXP_WPN_04, 05: пуля с destroy_when_stopped, которую физика остановила без события столкновения,
	// иначе висела бы в воздухе со своей моделью до конца lifetime. "Стоит" - значит 0,15 с подряд не
	// сдвинулась. Скорости из физики здесь не верим: если движок не отдаёт её для пули-частицы, летящая
	// пуля выглядела бы стоящей и исчезала через 0,05 с. По одному кадру тоже нельзя: при фиксированном
	// шаге физики (кооп) бывают кадры без шага.
	if (m_pAmmoParams->destroyWhenStopped && m_totalLifetime > 0.05f)
	{
		if ((pos - m_last).len2() < 0.0001f)
			m_cxpStoppedTime += ctx.fFrameTime;
		else
			m_cxpStoppedTime = 0.0f;

		if (m_cxpStoppedTime >= 0.15f)
		{
			static int s_cxpStopLogged = 0;
			if (s_cxpStopLogged < 5)
			{
				++s_cxpStopLogged;
				CryLogAlways("[CXP_WPN] %s: stopped without a collision after %.2f s, %.0f m from the muzzle - removed",
					GetEntity()->GetClass()->GetName(), m_totalLifetime, (pos - m_initial_pos).len());
			}
			Destroy();
			return;
		}
	}

	m_totalLifetime += ctx.fFrameTime;
	m_last = pos;
}

//------------------------------------------------------------------------
void CProjectile::HandleEvent(const SGameObjectEvent &event)
{
	if (m_destroying)
		return;

	FUNCTION_PROFILER(GetISystem(), PROFILE_GAME);

	if (event.event == eGFE_OnCollision)
	{
    EventPhysCollision *pCollision = (EventPhysCollision *)event.ptr;

		IEntity *pCollidee = pCollision->iForeignData[0]==PHYS_FOREIGN_ID_ENTITY ? (IEntity*)pCollision->pForeignData[0]:0;

		const SCollisionParams* pCollisionParams = m_pAmmoParams->pCollision;
    if (pCollisionParams)
    {
			if (pCollisionParams->pParticleEffect)
          pCollisionParams->pParticleEffect->Spawn(true, IParticleEffect::ParticleLoc(pCollision->pt, pCollision->n, pCollisionParams->scale));

      if (pCollisionParams->sound)
      {
        _smart_ptr<ISound> pSound = gEnv->pSoundSystem->CreateSound(pCollisionParams->sound, FLAG_SOUND_DEFAULT_3D);
				pSound->SetSemantic(eSoundSemantic_Projectile);
        pSound->SetPosition(pCollision->pt);
        pSound->Play();
      }

      IStatObj *statObj = 0;
      if (pCollision->iForeignData[1] == PHYS_FOREIGN_ID_STATIC)
      {
        IRenderNode * pRN = (IRenderNode*)pCollision->pForeignData[1];
        if (pRN && pRN->GetEntityStatObj(0))
          statObj = pRN->GetEntityStatObj(0);
      }
    }

		// add battledust for bulletimpact
		if(gEnv->bServer && g_pGame->GetGameRules())
		{
			if(CBattleDust* pBD = g_pGame->GetGameRules()->GetBattleDust())
			{
				pBD->RecordEvent(eBDET_ShotImpact, pCollision->pt, GetEntity()->GetClass());
			}
		}

    Ricochet(pCollision);
  }
}

//------------------------------------------------------------------------
void CProjectile::ProcessEvent(SEntityEvent &event)
{
	switch(event.event)
	{
	case ENTITY_EVENT_TIMER:
		{
			switch(event.nParam[0])
			{
			case ePTIMER_SHOWTIME:
				// CXP_WPN_06: пуля уже остановилась - модель не показываем, вернётся, если полетит дальше
				if (m_cxpModelOffLine)
					m_cxpModelHidden = true;
				else
					GetEntity()->SetSlotFlags(0, GetEntity()->GetSlotFlags(0)|ENTITY_SLOT_RENDER);
				break;
			case ePTIMER_LIFETIME:
				if(m_pAmmoParams->quietRemoval)	// claymores don't explode when they timeout
					Destroy();
				else
					Explode(true);
				break;
			}
		}
		break;
	}
}

//------------------------------------------------------------------------
void CProjectile::SetAuthority(bool auth)
{
}

//------------------------------------------------------------------------
void CProjectile::LoadGeometry()
{
	if (m_pAmmoParams && m_pAmmoParams->fpGeometry)
	{
		GetEntity()->SetStatObj(m_pAmmoParams->fpGeometry, 0, false);
		GetEntity()->SetSlotLocalTM(0, m_pAmmoParams->fpLocalTM);

		// CXP_WPN_05: <params> view_dist_ratio - трассер виден издалека, иначе движок прячет маленькую модель
		if (m_pAmmoParams->viewDistRatio > 0)
		{
			IEntityRenderProxy *pRenderProxy = (IEntityRenderProxy *)GetEntity()->GetProxy(ENTITY_PROXY_RENDER);
			IRenderNode *pRenderNode = pRenderProxy ? pRenderProxy->GetRenderNode() : 0;
			if (pRenderNode)
				pRenderNode->SetViewDistRatio(m_pAmmoParams->viewDistRatio);
		}
	}
}

//------------------------------------------------------------------------
void CProjectile::Physicalize()
{
	if (!m_pAmmoParams || m_pAmmoParams->physicalizationType == ePT_None)
		return;

	GetGameObject()->SetAspectProfile(eEA_Physics, m_pAmmoParams->physicalizationType);
}

//------------------------------------------------------------------------
void CProjectile::SetVelocity(const Vec3 &pos, const Vec3 &dir, const Vec3 &velocity, float speedScale)
{
	if (!m_pPhysicalEntity)
		return;

	Vec3 totalVelocity = (dir * m_pAmmoParams->speed * speedScale) + velocity;

	if (m_pPhysicalEntity->GetType()==PE_PARTICLE)
	{
		pe_params_particle particle;
		particle.heading = totalVelocity.GetNormalized();
		particle.velocity = totalVelocity.GetLength();

		m_pPhysicalEntity->SetParams(&particle);
	}
	else if (m_pPhysicalEntity->GetType()==PE_RIGID)
	{
		pe_action_set_velocity vel;
		vel.v = totalVelocity;

		m_pPhysicalEntity->Action(&vel);
	}
}

//------------------------------------------------------------------------
void CProjectile::SetParams(EntityId ownerId, EntityId hostId, EntityId weaponId, int fmId, int damage, int hitTypeId)
{
	m_ownerId = ownerId;
	m_weaponId = weaponId;
	m_fmId = fmId;
	m_hostId = hostId;
	m_damage = damage;
  m_hitTypeId = hitTypeId;

	if (m_hostId || m_ownerId)
	{
		IEntity* pSelfEntity = GetEntity();
		if (pSelfEntity)
			pSelfEntity->AddEntityLink("Shooter", m_ownerId);

		IEntity *pEntity = gEnv->pEntitySystem->GetEntity(m_hostId?m_hostId:m_ownerId);
		if (pEntity)
		{
			if (pSelfEntity)
			{
				//need to set AI species to the shooter - not to be scared of it's own rockets 
				IAIActor* pAIActor = CastToIAIActorSafe(pSelfEntity->GetAI());
				IAIActor* pShooterAIActor = CastToIAIActorSafe(pEntity->GetAI());
				if (pAIActor && pShooterAIActor)
				{
					AgentParameters ap = pAIActor->GetParameters();
					ap.m_nSpecies = pShooterAIActor->GetParameters().m_nSpecies;
					pAIActor->SetParameters(ap);
				}
			}
			if (m_pPhysicalEntity && m_pPhysicalEntity->GetType()==PE_PARTICLE)
			{
				pe_params_particle pparams;
				pparams.pColliderToIgnore = pEntity->GetPhysics();

				m_pPhysicalEntity->SetParams(&pparams);
			}
		}
	}
}

//------------------------------------------------------------------------
void CProjectile::Launch(const Vec3 &pos, const Vec3 &dir, const Vec3 &velocity, float speedScale)
{
	Matrix34 worldTM=Matrix34(Matrix33::CreateRotationVDir(dir.GetNormalizedSafe()));
	worldTM.SetTranslation(pos);
	GetEntity()->SetWorldTM(worldTM);

	//Must set velocity after position, if not velocity could be reseted for PE_RIGID
	SetVelocity(pos, dir, velocity, speedScale);

	m_initial_pos = pos;
	m_initial_dir = dir;
	m_initial_vel = velocity;

	m_last = pos;

	// Crysis Coop testing (coop_test_shottrace 1): a joined player's own
	// shots in its game, where each leaves and where it goes (bursts at a
	// gunner behind a mounted gun reached the server once in 27, 2026-10-24)
	static ICVar* pShotTrace = gEnv->pConsole->GetCVar("coop_test_shottrace");
	if (pShotTrace && pShotTrace->GetIVal() && !gEnv->bServer && !IsRemote() && m_ownerId && m_ownerId == g_pGame->GetIGameFramework()->GetClientActorId())
	{
		const Vec3 d = dir.GetNormalizedSafe();
		CryLogAlways("[CoopBullet] %s leaves %.2f %.2f %.2f dir %.4f %.4f %.4f", GetEntity()->GetClass()->GetName(), pos.x, pos.y, pos.z, d.x, d.y, d.z);
	}

	// Attach effect when fired (not first update)
	if (m_trailEffectId<0)
		TrailEffect(true);

	IAIObject* pAI = 0;
	if ((pAI = GetEntity()->GetAI()) != NULL && pAI->GetAIType() == AIOBJECT_GRENADE)
	{
		IEntity *pOwnerEntity = gEnv->pEntitySystem->GetEntity(m_ownerId);
		if (pOwnerEntity && pOwnerEntity->GetAI())
		{
			pe_status_dynamics dyn;
			pe_status_dynamics dynProj;
			if (pOwnerEntity->GetAI()->GetProxy() && pOwnerEntity->GetPhysics() 
				&& pOwnerEntity->GetPhysics()->GetStatus(&dyn) 
				&& GetEntity()->GetPhysics()->GetStatus(&dynProj))
			{
				
				Vec3 ownerVel( dyn.v);
				Vec3 grenadeDir(dynProj.v.GetNormalizedSafe());

				// Trigger the signal at the predicted landing position.
				Vec3 predictedPos = pos;
				float dummySpeed;
				if (GetWeapon())
					GetWeapon()->PredictProjectileHit(pOwnerEntity->GetPhysics(), pos, dir, velocity, speedScale * m_pAmmoParams->speed, predictedPos, dummySpeed);
/*				bool res = pOwnerEntity->GetAI()->GetProxy()->GetSecWeapon()->PredictProjectileHit(
					pOwnerEntity->GetPhysics(), GetEntity()->GetPos(), grenadeDir, ownerVel, 1, predictedPos, speed);*/

				gEnv->pAISystem->GrenadeEvent(predictedPos, 0.0f, AIGE_GRENADE_THROWN, GetEntity(), pOwnerEntity);

				// Inform the AI that sees the throw
/*				IAIObject* pOwnerAI = pOwnerEntity->GetAI();
				AutoAIObjectIter it(gEnv->pAISystem->GetFirstAIObjectInRange(IAISystem::OBJFILTER_TYPE, AIOBJECT_PUPPET, predictedPos, 20.0f, false));
				for(; it->GetObject(); it->Next())
				{
					IAIObject* pAI = it->GetObject();
					if (!pAI->IsEnabled()) continue;
					if (pOwnerAI && !pOwnerAI->IsHostile(pAI,false))
						continue;

					// Only sense grenades that are on front of the AI and visible when thrown.
					// Another signal is sent when the grenade hits the ground.
					Vec3 delta = GetEntity()->GetPos() - pAI->GetPos();	// grenade to AI
					float dist = delta.NormalizeSafe();
					const float thr = cosf(DEG2RAD(160.0f));
					if (delta.Dot(pAI->GetViewDir()) > thr)
					{
						ray_hit hit;
						static const int objTypes = ent_static | ent_terrain | ent_rigid | ent_sleeping_rigid;
						static const unsigned int flags = rwi_stop_at_pierceable|rwi_colltype_any;
						int res = gEnv->pPhysicalWorld->RayWorldIntersection(pAI->GetPos(), delta*dist, objTypes, flags, &hit, 1);
						if (!res || hit.dist > dist*0.9f)
						{
							IAISignalExtraData* pEData = gEnv->pAISystem->CreateSignalExtraData();	// no leak - this will be deleted inside SendAnonymousSignal
							pEData->point = predictedPos;
							pEData->nID = pOwnerEntity->GetId();
							pEData->iValue = 1;
							gEnv->pAISystem->SendSignal(SIGNALFILTER_SENDER, 1, "OnGrenadeDanger", pAI, pEData);
						}
					}
				}
*/
			}
		}
	}

}

//------------------------------------------------------------------------
void CProjectile::Destroy()
{
	m_destroying=true;

	// CXP_WPN_06: сущность удаляется не сразу, и до этого модель не должна быть видна в точке удара
	if (m_pAmmoParams && m_pAmmoParams->hideModelWhenStopped)
		GetEntity()->SetSlotFlags(0, GetEntity()->GetSlotFlags(0) & (~ENTITY_SLOT_RENDER));

	if ((GetEntity()->GetFlags()&ENTITY_FLAG_CLIENT_ONLY) || gEnv->bServer)
		gEnv->pEntitySystem->RemoveEntity(GetEntity()->GetId());

	WhizSound(false, ZERO, ZERO);
}

//------------------------------------------------------------------------
bool CProjectile::IsRemote() const
{
	return m_remote;
}

//------------------------------------------------------------------------
void CProjectile::SetRemote(bool remote)
{
	m_remote = remote;
}

//------------------------------------------------------------------------
void CProjectile::SetSequence(uint16 seqn)
{
	m_seq=seqn;
}

//------------------------------------------------------------------------
uint16 CProjectile::GetSequence() const
{
	return m_seq;
}

//------------------------------------------------------------------------
void CProjectile::SetTracked(bool tracked)
{
	if (m_tracked!=tracked)
	{
		if (tracked)
		{
			SAFE_HUD_FUNC(AddTrackedProjectile(GetEntityId()));
		}
		else
		{
			SAFE_HUD_FUNC(RemoveTrackedProjectile(GetEntityId()));
		}

		m_tracked=tracked;
	}
}

//------------------------------------------------------------------------
// CXP coop: the velocity of the impact goes over the network in a policy of +-300 m/s per axis (pPVl), and a
// faster shell (the Gauss flies at 4000 m/s) would arrive on the clients with a wrong direction. Only its
// direction is used (the shape of the fragments, the armour, effects), so it is scaled down to fit.
static Vec3 CXP_NetImpactVelocity(const Vec3 &vel)
{
	const float maxAxis = max(fabsf(vel.x), max(fabsf(vel.y), fabsf(vel.z)));
	return maxAxis > 290.0f ? vel * (290.0f / maxAxis) : vel;
}

static bool CXP_ValidVec(const Vec3 &v)
{
	return v.x == v.x && v.y == v.y && v.z == v.z && fabsf(v.x) < 1e6f && fabsf(v.y) < 1e6f && fabsf(v.z) < 1e6f;
}

//------------------------------------------------------------------------
void CProjectile::Explode(bool destroy, bool impactIn, const Vec3 &posIn, const Vec3 &normalIn, const Vec3 &velIn, EntityId targetId)
{
	// CXP coop: the server's copy of a friend's Gauss round was seen going off at a NaN point (the log of
	// 2026-11-19, "gaussbullet goes off at (-1.$...)"). A blast and hundreds of fragments from such a point would
	// poison the physics: it goes off where the round itself is, and if that is broken too, it does not go off.
	bool impact = impactIn;
	Vec3 pos(posIn), normal(normalIn), vel(velIn);
	if (!CXP_ValidVec(pos) || !CXP_ValidVec(normal) || !CXP_ValidVec(vel))
	{
		CryLogAlways("[CXP] %s: blast with a broken point or direction - it goes off at the projectile itself", GetEntity()->GetClass()->GetName());
		impact = false;
		pos = Vec3(ZERO);
		normal = FORWARD_DIRECTION;
		vel = Vec3(ZERO);
	}
	if (!CXP_ValidVec(GetEntity()->GetWorldPos()))
	{
		CryLogAlways("[CXP] %s: the projectile itself is at a broken position - no blast", GetEntity()->GetClass()->GetName());
		if (destroy)
			Destroy();
		return;
	}

	const SExplosionParams* pExplosionParams = m_pAmmoParams->pExplosion;
	// Crysis Coop: for the log, where a player's grenade goes off
	if (pExplosionParams && gEnv->bServer && CoopAI::IsCoopSession())
		if (IActor* pOwner = g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(m_ownerId))
			if (pOwner->IsPlayer())
			{
				const Vec3 at = pos.IsZero() ? GetEntity()->GetWorldPos() : pos;
				CryLogAlways("[CoopAnim] %s's %s goes off at (%.1f, %.1f, %.1f)", pOwner->GetEntity()->GetName(), GetEntity()->GetClass()->GetName(), at.x, at.y, at.z);
			}
	if (pExplosionParams)
	{
		Vec3 dir(0,0,1);
		if (impact && vel.len2()>0)
			dir = vel.normalized();
		else if (normal.len2()>0)
			dir = -normal;

		m_hitPoints = 0;

		// marcok: using collision pos sometimes causes explosions to have no effect. Anton advised to use entity pos
		Vec3 epos = pos.len2()>0 ? (pos - dir * 0.2f) : GetEntity()->GetWorldPos();

		CGameRules *pGameRules = g_pGame->GetGameRules();
		float minRadius = pExplosionParams->minRadius;
		float maxRadius = pExplosionParams->maxRadius;
		if (m_pAmmoParams->pFlashbang)
		{
			minRadius = m_pAmmoParams->pFlashbang->maxRadius;
			maxRadius = m_pAmmoParams->pFlashbang->maxRadius;
		}

		// CXP_WPN_04: у снаряда с осколками "конусом" эффект удара смотрит от стены (по нормали), а не в неё
		Vec3 explosionDir = dir;
		if (impact && normal.len2()>0 && m_pAmmoParams->pFragments && m_pAmmoParams->pFragments->cone)
			explosionDir = normal;

		ExplosionInfo explosionInfo(m_ownerId, GetEntityId(), m_damage, epos, explosionDir, minRadius, maxRadius, pExplosionParams->minPhysRadius, pExplosionParams->maxPhysRadius, 0.0f, pExplosionParams->pressure, pExplosionParams->holeSize, pGameRules->GetHitTypeId(pExplosionParams->type.c_str()));
		if(m_pAmmoParams->pFlashbang)
			explosionInfo.SetEffect(pExplosionParams->effectName, pExplosionParams->effectScale, pExplosionParams->maxblurdist, m_pAmmoParams->pFlashbang->blindAmount, m_pAmmoParams->pFlashbang->flashbangBaseTime);
		else
			explosionInfo.SetEffect(pExplosionParams->effectName, pExplosionParams->effectScale, pExplosionParams->maxblurdist);
		explosionInfo.SetEffectClass(m_pAmmoParams->pEntityClass->GetName());

		if (impact)
			explosionInfo.SetImpact(normal, CXP_NetImpactVelocity(vel), targetId);	// CXP coop: see CXP_NetImpactVelocity

		if (gEnv->bServer)
		{
			pGameRules->ServerExplosion(explosionInfo);

			// CXP: осколки - сразу после самого взрыва, из той же точки
			SpawnFragments(epos, dir, impact ? pos : epos, impact ? normal : Vec3(ZERO));	// CXP_WPN_03: направление выстрела и точка удара - для "конуса"; CXP_WPN_07: нормаль преграды - для формы разлёта

			// add battle dust as well
			CBattleDust* pBD = pGameRules->GetBattleDust();
			if(pBD)
				pBD->RecordEvent(eBDET_Explosion, pos, GetEntity()->GetClass());
		}
	}

	if(!gEnv->bMultiplayer)
	{
		//Single player (AI related code)is processed here, CGameRules::ClientExplosion process the effect
		if (m_pAmmoParams->pFlashbang)
			FlashbangEffect(m_pAmmoParams->pFlashbang);
	}

	if (destroy)
		Destroy();
}

//------------------------------------------------------------------------
// CXP: случайное число по нормальному закону (среднее 0, разброс-сигма 1), метод Бокса-Мюллера.
static float CXP_RandomGaussian()
{
	float u1 = max(Random(), 1e-7f);
	float u2 = Random();
	return cry_sqrtf(-2.0f * logf(u1)) * cry_cosf(gf_PI2 * u2);
}

//------------------------------------------------------------------------
// CXP: есть ли под точкой взрыва земля или что-то твёрдое ближе height метров.
// Сама граната - физическая частица, этот луч её не видит.
static bool CXP_FragmentGroundBelow(const Vec3 &pos, float height)
{
	if (height <= 0.0f)
		return false;
	ray_hit hit;
	return gEnv->pPhysicalWorld->RayWorldIntersection(pos, Vec3(0.0f, 0.0f, -height),
		ent_terrain|ent_static|ent_sleeping_rigid|ent_rigid, rwi_stop_at_pierceable|rwi_colltype_any, &hit, 1) > 0;
}

//------------------------------------------------------------------------
// CXP_WPN_07 {
// ЕДИНСТВЕННЫЙ источник разлёта осколков: выдаёт направления всех осколков одного взрыва.
// Сила разброса = spread из XML патрона x g_cxpFragSpread: 0 - равномерно; чем больше, тем больше
// осколков собрано в сгустки и тем эти сгустки реже и уже. Форму даёт сам взрыв (shape):
// снаряд в полёте - кольцо поперёк оси, у земли это два крыла; пояс гранаты - кольцо вокруг вертикали;
// заряд без полёта - сгустки где угодно, прилипший C4 - только от поверхности; Гаусс - внутри конуса,
// а если не пробил - плоским веером вдоль преграды. Скорость снаряда вдоль преграды прибавляется
// к скорости осколка (carry) и сносит весь разлёт вперёд: быстрый снаряд даёт сноп, медленный - кольцо.
void CXP_FragmentDirections(const SCXPFragShape &shape, float spread, int count, Vec3 *pDirs, SCXPFragReport *pReport)
{
	const float power = max(0.0f, g_pGameCVars->g_cxpFragSpread);
	const float strength = clamp(spread * power, 0.0f, 1.0f);

	const Vec3 u = shape.axis.GetOrthogonal().normalized();
	const Vec3 v = shape.axis.Cross(u);
	const float cosMax = cry_cosf(shape.halfAngle);

	// направление по углу от оси и углу вокруг неё; по компонентам - игра собрана в отладочной DLL, там это заметно быстрее
	const auto aroundAxis = [&](float cosT, float sinT, float phi)
	{
		const float a = cry_cosf(phi) * sinT;
		const float b = cry_sinf(phi) * sinT;
		return Vec3(shape.axis.x * cosT + u.x * a + v.x * b, shape.axis.y * cosT + u.y * a + v.y * b, shape.axis.z * cosT + u.z * a + v.z * b);
	};

	// равномерно по всей форме: косинус угла от оси равномерен, поэтому у оси и полюсов сгущения нет
	const auto evenDir = [&]()
	{
		const float cosT = 1.0f - Random() * (1.0f - cosMax);
		return aroundAxis(cosT, cry_sqrtf(max(0.0f, 1.0f - cosT * cosT)), Random(0.0f, gf_PI2));
	};

	// g_cxpFragSpread 0 - по-настоящему равномерно: выключено и кольцо, и пояс гранаты
	const bool hasRing = shape.ringWidth > 0.0f && power > 0.0f;
	const float ringShare = !hasRing ? 0.0f : (shape.ringShare >= 0.0f ? shape.ringShare : strength);
	const bool hasCarry = power > 0.0f && shape.carry.len2() > 0.0f;

	// сгустки выбираются один раз на взрыв: чем сильнее разброс, тем их меньше и тем они уже
	const int regions = (strength > 0.0f) ? min((int)SFragmentParams::eMaxRegions, (int)(9.5f - 5.0f * strength)) : 0;
	const float baseWidth = DEG2RAD(28.0f - 16.0f * strength);
	float upTo[SFragmentParams::eMaxRegions];
	float width[SFragmentParams::eMaxRegions];
	float azimuth[SFragmentParams::eMaxRegions];
	Vec3 center[SFragmentParams::eMaxRegions];
	Vec3 centerU[SFragmentParams::eMaxRegions];
	Vec3 centerV[SFragmentParams::eMaxRegions];
	int hits[SFragmentParams::eMaxRegions];
	float totalWeight = 0.0f;
	for (int r = 0; r < regions; ++r)
	{
		totalWeight += max(0.3f, 1.0f + 0.5f * CXP_RandomGaussian());
		upTo[r] = totalWeight;
		width[r] = baseWidth * Random(0.7f, 1.3f);
		azimuth[r] = Random(0.0f, gf_PI2);
		center[r] = evenDir();
		centerU[r] = center[r].GetOrthogonal().normalized();
		centerV[r] = center[r].Cross(centerU[r]);
		hits[r] = 0;
	}

	const float clusterShare = hasRing ? ringShare * strength : strength;
	int ringCount = 0;
	int evenCount = 0;
	for (int i = 0; i < count; ++i)
	{
		// одно случайное число решает всё: в кольце ли осколок, в сгустке ли и в каком
		const float roll = Random();
		const bool inRing = hasRing && roll < ringShare;
		int region = -1;
		if (regions > 0 && roll < clusterShare)
		{
			const float pick = roll / clusterShare * totalWeight;
			region = 0;
			while (region < regions - 1 && pick >= upTo[region])
				++region;
			++hits[region];
		}
		else
			++evenCount;

		// два независимых случайных отклонения по нормальному закону за одно вычисление
		float g1 = 0.0f, g2 = 0.0f;
		if (inRing || region >= 0)
		{
			const float radius = cry_sqrtf(-2.0f * logf(max(Random(), 1e-7f)));
			const float turn = Random(0.0f, gf_PI2);
			g1 = radius * cry_cosf(turn);
			g2 = radius * cry_sinf(turn);
		}

		Vec3 dir;
		if (inRing)
		{
			++ringCount;
			float polar = clamp(gf_PI * 0.5f + g1 * shape.ringWidth, 0.0f, gf_PI);
			if (shape.bounce && polar > gf_PI * 0.5f)
				polar = gf_PI - polar;
			const float phi = (region >= 0) ? azimuth[region] + g2 * width[region] : Random(0.0f, gf_PI2);
			dir = aroundAxis(cry_cosf(polar), cry_sinf(polar), phi);
		}
		else if (region >= 0)
		{
			const Vec3 &c = center[region];
			const Vec3 &cu = centerU[region];
			const Vec3 &cv = centerV[region];
			const float a = g1 * width[region];
			const float b = g2 * width[region];
			dir = Vec3(c.x + cu.x * a + cv.x * b, c.y + cu.y * a + cv.y * b, c.z + cu.z * a + cv.z * b).normalized();
			if (dir.Dot(shape.axis) < cosMax)	// за край конуса осколок не вылетает
				dir = evenDir();
		}
		else
			dir = evenDir();
		if (hasCarry)	// к разлёту прибавляется скорость самого снаряда
			dir = Vec3(dir.x + shape.carry.x, dir.y + shape.carry.y, dir.z + shape.carry.z).normalized();
		pDirs[i] = dir;
	}

	if (pReport)
	{
		pReport->strength = strength;
		pReport->regions = regions;
		pReport->ring = ringCount;
		pReport->even = evenCount;
		for (int r = 0; r < regions; ++r)
			pReport->hits[r] = hits[r];
	}
}
// CXP_WPN_07 }

//------------------------------------------------------------------------
// CXP_WPN_07: строка в консоль: патрон, осколки, число областей и доля осколков в каждой
static void CXP_LogFragSpread(const char *ammo, const char *form, int tiltDeg, float spread, int total, const SCXPFragReport &report)
{
	if (total <= 0)
		return;

	char shares[128] = "";
	int len = 0;
	for (int r = 0; r < report.regions && len < (int)sizeof(shares) - 8; ++r)
	{
		const int written = _snprintf(shares + len, sizeof(shares) - len - 1, "%s%d%%", r ? " " : "", (int)(100.0f * report.hits[r] / total + 0.5f));
		if (written <= 0)
			break;
		len += written;
	}
	shares[sizeof(shares) - 1] = 0;

	CryLogAlways("[CXP_WPN] frag %s: %d fragments, %s, tilt %d deg, spread %.2f x %.2f = %.2f, ring %d%%, %d regions: %s, even %d%%",
		ammo, total, form, tiltDeg, spread, g_pGameCVars->g_cxpFragSpread, report.strength, (int)(100.0f * report.ring / total + 0.5f),
		report.regions, report.regions ? shares : "-", (int)(100.0f * report.even / total + 0.5f));
}

//------------------------------------------------------------------------
// CXP_WPN_04, 05: откуда осколки и удар вылетают из-за препятствия. Лучи идут навстречу выстрелу и только
// по тому телу, в которое попал снаряд (pHit): шагами от ближней глубины к дальней, поэтому первая
// найденная поверхность - ближайшая задняя сторона, а не следующая стена того же здания.
// Вернёт 1 - задняя сторона нашлась не глубже exitDepth; 2 - тонкий лист; 0 - сплошная толща, дальше не летит.
// solidDepth: задняя сторона между exitDepth и solidDepth - это сплошной блок (мешки с песком, скала).
static int CXP_FragmentExitPoint(IPhysicalEntity *pHit, const Vec3 &surfacePos, const Vec3 &dir, float exitDepth, float solidDepth, Vec3 &exitPos)
{
	exitPos = surfacePos + dir * 0.05f;
	if (!pHit || exitDepth <= 0.1f)
		return 0;

	ray_hit hit;

	// CXP_WPN_05: лист тоньше 2 см - его задняя сторона сразу за точкой удара. Нормаль проверяем, чтобы
	// не принять за заднюю сторону саму поверхность удара
	if (gEnv->pPhysicalWorld->RayTraceEntity(pHit, surfacePos + dir * 0.02f, -dir * 0.017f, &hit) > 0 && hit.n.Dot(dir) > 0.0f)
	{
		exitPos = surfacePos + dir * 0.1f;
		return 2;
	}

	const float step = 0.2f;
	for (float depth = min(step, exitDepth); ; depth = min(depth + step, exitDepth))
	{
		const Vec3 start = surfacePos + dir * depth;
		if (gEnv->pPhysicalWorld->RayTraceEntity(pHit, start, -dir * (depth - 0.02f), &hit) > 0)
		{
			exitPos = hit.pt + dir * 0.1f;
			return 1;
		}
		if (depth >= exitDepth)
			break;
	}

	// CXP_WPN_05: задняя сторона есть, но глубже exitDepth - блок слишком толстый
	if (solidDepth > exitDepth && gEnv->pPhysicalWorld->RayTraceEntity(pHit, surfacePos + dir * solidDepth,
		-dir * (solidDepth - exitDepth), &hit) > 0)
		return 0;

	// Поверхностей за ударом нет: это тонкий лист или толща. Луч вперёд из точки сразу за ударом:
	// внутри толщи он встретит её заднюю грань изнутри (нормаль смотрит по направлению выстрела).
	if (gEnv->pPhysicalWorld->RayTraceEntity(pHit, surfacePos + dir * 0.05f, dir * 4.0f, &hit) > 0 && hit.n.Dot(dir) > 0.0f)
		return 0;

	exitPos = surfacePos + dir * 0.1f;
	return 2;
}

//------------------------------------------------------------------------
// CXP_WPN_04: во что попал снаряд с осколками "конусом". isObstacle - стена или предмет, за которыми
// работает удар <wall_blast>; isBody - человек. Земля и техника - ни то ни другое.
static const char *CXP_FragmentHitKind(IPhysicalEntity *pHit, const Vec3 &surfacePos, const Vec3 &dir, bool &isObstacle, bool &isBody)
{
	isObstacle = false;
	isBody = false;
	if (!pHit)
		return "nothing";

	const int type = pHit->GetType();
	if (type == PE_LIVING || type == PE_ARTICULATED)
	{
		isBody = true;
		return "body";
	}

	if (IEntity *pEntity = gEnv->pEntitySystem->GetEntityFromPhysics(pHit))
		if (g_pGame->GetIGameFramework()->GetIVehicleSystem()->GetVehicle(pEntity->GetId()))
			return "vehicle";

	if (type != PE_STATIC && type != PE_RIGID)
		return "other";

	// земля: короткий луч через точку удара только по ландшафту
	ray_hit hit;
	if (gEnv->pPhysicalWorld->RayWorldIntersection(surfacePos - dir * 0.1f, dir * 0.2f, ent_terrain,
		rwi_stop_at_pierceable|rwi_colltype_any, &hit, 1) > 0)
		return "terrain";

	isObstacle = true;
	return type == PE_STATIC ? "static" : "rigid";
}

//------------------------------------------------------------------------
// CXP: осколки при взрыве. Выпускает count пуль-осколков из точки взрыва.
// CXP_WPN_07: их направления выдаёт единственная функция CXP_FragmentDirections.
// Настройки берутся из блока <fragments> в XML взрывающегося патрона, потолок
// количества - cvar g_fragmentsMaxCount (0 = без ограничения).
// Сделано по образцу дроби дробовика (CShotgun::Shoot): SpawnAmmo -> SetParams -> Launch.
void CProjectile::SpawnFragments(const Vec3 &pos, const Vec3 &shotDir, const Vec3 &surfacePos, const Vec3 &surfaceNormal)
{
	// CXP coop: the real fragments come only from the server's projectile (Explode);
	// a client sees its own visual copy from CGameRules::ClientExplosion
	SCXPFragBlast blast;
	blast.pAmmoParams = m_pAmmoParams;
	blast.pos = pos;
	blast.shotDir = shotDir;
	blast.surfacePos = surfacePos;
	blast.surfaceNormal = surfaceNormal;
	blast.pHit = m_cxpHitPhysics;
	blast.stuckNormal = Vec3(ZERO);
	blast.hasStuckNormal = GetFragmentSurfaceNormal(blast.stuckNormal);
	blast.ownerId = m_ownerId;
	blast.weaponId = m_weaponId;
	blast.projectileId = GetEntityId();
	blast.fmId = m_fmId;
	blast.visualOnly = false;
	LaunchFragments(blast);
}

//------------------------------------------------------------------------
// CXP coop: a client of a network game gets the blast through ClientExplosion
// (effect_class = the exploding ammo's class) and launches the same fragments
// from its <fragments> block, only for the view: no hit is sent from them
// (CBullet::HandleEvent), the server's fragments do the damage once. The form of
// the cloud (belt, ring, cone, flat fan, the carry of the shell) comes from the
// same CXP_FragmentDirections and the blast data the server sent; the single
// fragments are random: the same cloud, not the same bullets.
void CProjectile::SpawnVisualFragments(const ExplosionInfo &explosionInfo)
{
	if (explosionInfo.effect_class.empty())
		return;
	// the blast behind a wall (<wall_blast>, an explosion with an angle) comes with the
	// class of the same ammo, but it has no fragments of its own
	if (explosionInfo.angle > 0.0f)
		return;
	IEntityClass *pClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass(explosionInfo.effect_class.c_str());
	const SAmmoParams *pAmmoParams = pClass ? g_pGame->GetWeaponSystem()->GetAmmoParams(pClass) : 0;
	if (!pAmmoParams || !pAmmoParams->pFragments)
		return;

	SCXPFragBlast blast;
	blast.pAmmoParams = pAmmoParams;
	blast.pos = explosionInfo.pos;
	blast.pHit = 0;
	blast.stuckNormal = Vec3(ZERO);
	blast.hasStuckNormal = false;
	blast.ownerId = explosionInfo.shooterId;
	blast.weaponId = explosionInfo.weaponId;
	blast.projectileId = explosionInfo.weaponId;
	blast.fmId = 0;
	blast.visualOnly = true;

	if (explosionInfo.impact)
	{
		// the server's Explode: the blast stands 0.2 m before the impact point, against the flight
		if (explosionInfo.impact_velocity.len2() > 0.0001f)
			blast.shotDir = explosionInfo.impact_velocity.GetNormalized();
		else if (explosionInfo.impact_normal.len2() > 0.0001f)
			blast.shotDir = -explosionInfo.impact_normal.GetNormalized();
		else
			blast.shotDir = explosionInfo.dir;
		blast.surfacePos = explosionInfo.pos + blast.shotDir * 0.2f;
		blast.surfaceNormal = explosionInfo.impact_normal;

		// the "cone" looks for the back side of the body the shell hit: what the server hit by its id,
		// else what this machine has at the impact point
		if (pAmmoParams->pFragments->cone)
		{
			if (IEntity *pTarget = explosionInfo.impact_targetId ? gEnv->pEntitySystem->GetEntity(explosionInfo.impact_targetId) : 0)
				blast.pHit = pTarget->GetPhysics();
			if (!blast.pHit)
			{
				ray_hit hit;
				if (gEnv->pPhysicalWorld->RayWorldIntersection(blast.surfacePos - blast.shotDir * 0.4f, blast.shotDir * 0.8f,
					ent_all, rwi_stop_at_pierceable|rwi_colltype_any, &hit, 1) > 0)
					blast.pHit = hit.pCollider;
			}
		}
	}
	else
	{
		blast.shotDir = explosionInfo.dir;
		blast.surfacePos = explosionInfo.pos;
		blast.surfaceNormal = Vec3(ZERO);
		// a charge stuck to something: this machine's copy of it knows the surface only when it is
		// stuck to an entity; on a static wall its visual cloud stays a sphere (the server's real one is a half)
		if (CProjectile *pSource = g_pGame->GetWeaponSystem()->GetProjectile(explosionInfo.weaponId))
			blast.hasStuckNormal = pSource->GetFragmentSurfaceNormal(blast.stuckNormal);
	}

	LaunchFragments(blast);
}

//------------------------------------------------------------------------
// CXP: the launch itself (was the body of SpawnFragments). CXP coop: runs on the server for the real
// fragments and on a client for the visual ones, only SCXPFragBlast::visualOnly differs.
int CProjectile::LaunchFragments(const SCXPFragBlast &blast)
{
	const SAmmoParams *pAmmoParams = blast.pAmmoParams;
	const SFragmentParams *pFragments = pAmmoParams ? pAmmoParams->pFragments : 0;
	if (!pFragments || pFragments->count <= 0)
		return 0;

	const Vec3 &pos = blast.pos;
	const Vec3 &shotDir = blast.shotDir;
	const Vec3 &surfacePos = blast.surfacePos;
	const Vec3 &surfaceNormal = blast.surfaceNormal;
	const char *const ammoName = pAmmoParams->pEntityClass->GetName();

	// Класс осколка ищем по имени здесь, а не при чтении XML: XML гранаты читается
	// раньше XML осколка (по алфавиту), и в тот момент класса осколка ещё нет.
	IEntityClass *pFragmentClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass(pFragments->ammoType.c_str());
	if (!pFragmentClass)
	{
		GameWarning("CXP: fragment ammo '%s' not found (exploding ammo '%s')", pFragments->ammoType.c_str(), ammoName);
		return 0;
	}

	int count = pFragments->count;
	if (g_pGameCVars->g_fragmentsMaxCount > 0)
		count = min(count, g_pGameCVars->g_fragmentsMaxCount);

	int hitTypeId = g_pGame->GetGameRules()->GetHitTypeId(pFragments->hitType.c_str());

	// CXP: время запуска осколков - в журнал (сколько стоит создать их все разом)
	CTimeValue startTime = gEnv->pTimer->GetAsyncTime();
	const bool bounce = pFragments->wall && CXP_FragmentGroundBelow(pos, pFragments->wallBounceHeight);

	// CXP_WPN_03: "конус" (Гаусс): count - backCount осколков вылетают вперёд из-за препятствия,
	// backCount - назад, из точки взрыва перед ним
	int backCount = 0;
	Vec3 exitPos = pos;
	int exitKind = 0;	// CXP_WPN_04: 0 - задней стороны нет, 1 - нашлась, 2 - тонкий лист
	bool isObstacle = false;
	bool isBody = false;
	const char *hitKind = "none";
	if (pFragments->cone)
	{
		backCount = (int)(count * pFragments->backShare + 0.5f);
		exitKind = CXP_FragmentExitPoint(blast.pHit, surfacePos, shotDir, pFragments->exitDepth, pFragments->solidDepth, exitPos);
		hitKind = CXP_FragmentHitKind(blast.pHit, surfacePos, shotDir, isObstacle, isBody);
		if (isBody && exitKind == 0)
		{
			// у человека конус идёт дальше, за него
			exitPos = surfacePos + shotDir * 0.6f;
			exitKind = 1;
		}
		else if (!isBody && !isObstacle)
			exitKind = 0;	// земля и техника: вперёд не летит
	}
	// CXP_WPN_04: в толщу вперёд не стреляем, там осколки только застрянут
	const int forwardCount = (pFragments->cone && exitKind == 0) ? 0 : count - backCount;
	const float coneHalf = DEG2RAD(pFragments->coneAngle * 0.5f);
	const float backHalf = DEG2RAD(pFragments->backAngle * 0.5f);
	// CXP_WPN_05: "сердечник" - ещё один осколок сверх count, строго по выстрелу, всегда виден
	const int coreCount = (pFragments->cone && exitKind != 0 && pFragments->coreDamage > 0) ? 1 : 0;

	// CXP_WPN_07: направления всех осколков этого взрыва - из одной функции. Форму даёт сам взрыв:
	// конус; пояс гранаты; снаряд, ударивший в полёте, - кольцо поперёк полёта; иначе вся сфера.
	const int firstFragment = (count - backCount) - forwardCount;
	const int dirCount = forwardCount + backCount;
	std::vector<Vec3> fragDirs(dirCount);
	SCXPFragReport fragReport;
	memset(&fragReport, 0, sizeof(fragReport));
	const char *fragForm = "sphere";
	int fragTilt = 0;		// на сколько градусов скорость снаряда сносит кольцо вперёд - для консоли
	bool flatFan = false;	// Гаусс не пробил: брызги плоским веером
	if (dirCount > 0)
	{
		// нормаль преграды всегда смотрит навстречу полёту
		const bool hasSurface = surfaceNormal.len2() > 0.5f;
		const Vec3 outward = (surfaceNormal.Dot(shotDir) > 0.0f) ? -surfaceNormal : surfaceNormal;

		SCXPFragShape shape(Vec3(0.0f, 0.0f, 1.0f), gf_PI);
		if (pFragments->cone)
		{
			shape.axis = shotDir;
			shape.halfAngle = coneHalf;
			fragForm = "cone";
		}
		else if (pFragments->wall)
		{
			shape.ringWidth = DEG2RAD(pFragments->wallSpread);
			shape.ringShare = 1.0f - pFragments->wallCaps;
			shape.bounce = bounce;
			fragForm = "belt";
		}
		else if ((surfacePos - pos).len2() > 0.0001f)	// был удар в полёте: у взрыва есть ось
		{
			shape.axis = shotDir;
			shape.ringWidth = DEG2RAD(12.0f);
			shape.ringShare = -1.0f;
			fragForm = "ring across the flight";

			// скорость снаряда вдоль преграды сносит осколки вперёд, поперёк неё гасится о преграду:
			// удар в стену в лоб даёт диск вдоль стены, касание земли - веер вперёд
			const SAmmoParams *pFragAmmo = g_pGame->GetWeaponSystem()->GetAmmoParams(pFragmentClass);
			const float fragSpeed = pFragments->speed > 0.0f ? pFragments->speed : (pFragAmmo ? pFragAmmo->speed : 1000.0f);
			const Vec3 along = hasSurface ? shotDir - outward * shotDir.Dot(outward) : shotDir;
			shape.carry = along * (pAmmoParams->speed * pFragments->carry / max(fragSpeed, 1.0f));
			if (g_pGameCVars->g_cxpFragSpread > 0.0f)	// при 0 разлёт равномерный и сноса нет
				fragTilt = (int)(RAD2DEG(atan2f(shape.carry.GetLength(), 1.0f)) + 0.5f);
		}
		else if (blast.hasStuckNormal)	// заряд прилип к поверхности: осколки только от неё
		{
			shape.axis = blast.stuckNormal;
			shape.halfAngle = gf_PI * 0.5f;
			fragForm = "half sphere off the surface";
		}
		if (forwardCount > 0)
			CXP_FragmentDirections(shape, pFragments->spread, forwardCount, &fragDirs[0], &fragReport);
		if (backCount > 0)
		{
			SCXPFragShape backShape(-shotDir, backHalf);
			if (exitKind == 0 && hasSurface)	// не пробил: плоский веер брызг вдоль преграды
			{
				flatFan = g_pGameCVars->g_cxpFragSpread > 0.0f;	// при 0 - равномерно по полусфере
				backShape.axis = outward;
				backShape.halfAngle = gf_PI * 0.5f;
				backShape.ringWidth = DEG2RAD(6.0f);
				backShape.ringShare = 1.0f;
				backShape.bounce = true;
			}
			CXP_FragmentDirections(backShape, 0.0f, backCount, &fragDirs[forwardCount], 0);
		}
	}
	int spawned = 0;
	int visible = 0;
	const auto fragmentSounds = gEnv->bClient && gEnv->pSoundSystem
		? std::make_shared<SFragmentSoundBudget>() : nullptr;

	for (int i = firstFragment; i < count + coreCount; ++i)
	{
		CProjectile *pFragment = g_pGame->GetWeaponSystem()->SpawnAmmo(pFragmentClass, false);
		if (!pFragment)
			continue;

		const bool isCore = (i >= count);	// CXP_WPN_05
		Vec3 origin = pos;
		Vec3 fragDir;
		if (isCore)
		{
			origin = exitPos;
			fragDir = shotDir;
		}
		else
		{
			fragDir = fragDirs[i - firstFragment];	// CXP_WPN_07
			if (pFragments->cone && i < count - backCount)	// CXP_WPN_03: вперёд - из-за препятствия
				origin = exitPos;
		}

		// CXP: видна только доля visibleShare осколков (модель-трассер в слоте 0), остальные
		// летят невидимыми - урон и попадания у всех одинаковые
		if (!isCore && Random() >= pFragments->visibleShare)
			pFragment->GetEntity()->SetSlotFlags(0, pFragment->GetEntity()->GetSlotFlags(0) & (~ENTITY_SLOT_RENDER));
		else
			++visible;

		// Хозяин осколка - тот, кто бросил гранату: убийство засчитывается ему.
		// Оружие и режим огня - как у гранаты: скриптам попадания нужно оружие.
		pFragment->SetParams(blast.ownerId, 0, blast.weaponId, blast.fmId, isCore ? pFragments->coreDamage : pFragments->damage, hitTypeId);
		pFragment->SetFragmentParams(isCore ? pFragments->coreDropPerMeter : pFragments->damageDropPerMeter, pFragments->damageDropMinDistance, blast.visualOnly);
		pFragment->m_fragmentSounds = fragmentSounds;

		// SetParams велит пуле не сталкиваться с хозяином (чтобы стрелок не попадал
		// сам в себя). Осколок должен задевать и бросившего - снимаем это исключение.
		if (IPhysicalEntity *pFragmentPhysics = pFragment->GetEntity()->GetPhysics())
		{
			if (pFragmentPhysics->GetType() == PE_PARTICLE)
			{
				pe_params_particle pparams;
				pparams.pColliderToIgnore = 0;
				pFragmentPhysics->SetParams(&pparams);
			}
		}

		// Скорость: своя из блока <fragments>, а если там 0 - из XML патрона-осколка.
		// Launch умножает скорость из XML осколка на speedScale.
		float speedScale = 1.0f;
		if (pFragments->speed > 0.0f && pFragment->GetSpeed() > 0.0f)
			speedScale = pFragments->speed / pFragment->GetSpeed();

		pFragment->Launch(origin, fragDir, ZERO, speedScale);
		++spawned;
	}

	// CXP: one line a blast - how many fragments came out, the pattern, and how long the launch took
	// (their flight and hits come in the next frames and are not counted here)
	CryLogAlways("[CXP] %s: %d of %d fragments (%s, %d shown)%s, %s%s, launched in %.1f ms at (%.1f, %.1f, %.1f) server=%d client=%d mp=%d",
		ammoName, spawned, count + coreCount, pFragments->ammoType.c_str(), visible, blast.visualOnly ? " for the view" : "",
		pFragments->cone ? "cone" : (pFragments->wall ? "wall" : "sphere"), bounce ? " (lower half bounced off the ground)" : "",
		(gEnv->pTimer->GetAsyncTime() - startTime).GetMilliSeconds(), pos.x, pos.y, pos.z,
		(int)gEnv->bServer, (int)gEnv->bClient, (int)gEnv->bMultiplayer);

	// CXP_WPN_07: сразу в консоль - как разлетелись осколки этого взрыва
	if (g_pGameCVars->g_cxpFragLog)
		CXP_LogFragSpread(ammoName, fragForm, fragTilt, pFragments->spread, forwardCount, fragReport);

	// CXP_WPN_04: удар за препятствием - второй взрыв конусом от его задней стороны. Он идёт через
	// ServerExplosion, поэтому вспышка, дым и звук дойдут до всех клиентов.
	// CXP coop: запускает только сервер; у клиента этот взрыв придёт сам (ClExplosion).
	bool wallBlast = false;
	if (!blast.visualOnly && pFragments->cone && isObstacle && exitKind != 0 && pAmmoParams->pWallBlast)
	{
		const SWallBlastParams *pBlast = pAmmoParams->pWallBlast;
		CGameRules *pGameRules = g_pGame->GetGameRules();
		ExplosionInfo wallInfo(blast.ownerId, blast.projectileId, pBlast->damage, exitPos, shotDir, pBlast->minRadius, pBlast->maxRadius,
			pBlast->minPhysRadius, pBlast->maxPhysRadius, DEG2RAD(pBlast->angle), pBlast->pressure, pBlast->holeSize,
			pGameRules->GetHitTypeId(pBlast->type.c_str()));
		wallInfo.SetEffect(pBlast->effect.c_str(), pBlast->effectScale, pBlast->maxBlurDist);
		wallInfo.SetEffectClass(ammoName);
		pGameRules->ServerExplosion(wallInfo);
		wallBlast = true;
	}

	// CXP_WPN_04: во что попали, где вылетели осколки и был ли удар за стеной - для проверки в игре
	if (pFragments->cone)
		CryLogAlways("[CXP_WPN] %s: cone - %d fragments forward from %s (%.2f m behind the impact point), %d back%s; hit %s, wall blast %s, core %s%s",
			ammoName, forwardCount,
			exitKind == 1 ? "the back side of the obstacle" : (exitKind == 2 ? "behind a thin sheet" : "nowhere (solid)"),
			(exitPos - surfacePos).len(), backCount, flatFan ? " as a flat fan along the surface" : "", hitKind, wallBlast ? "yes" : "no", coreCount ? "yes" : "no",
			blast.visualOnly ? " (for the view)" : "");

	return spawned;
}

//------------------------------------------------------------------------
// CXP: помечает пулю как осколок. Падение урона хранится в самой пуле, потому что
// у осколка нет своего режима огня, который обычно считает падение урона.
void CProjectile::SetFragmentParams(float damageDropPerMeter, float damageDropMinDistance, bool visualOnly)
{
	m_isFragment = true;
	m_fragmentVisualOnly = visualOnly;
	m_fragDamageDropPerMeter = damageDropPerMeter;
	m_fragDamageDropMinDistance = damageDropMinDistance;
}

//------------------------------------------------------------------------
// CXP: урон осколка в точке попадания. Та же формула, что у оружия (CSingle::GetDamage),
// но расстояние считается от точки взрыва (m_initial_pos - откуда осколок вылетел),
// а не от стрелка. Урон не уходит ниже нуля.
int CProjectile::GetFragmentDamage(const Vec3 &hitPos) const
{
	float distance = (hitPos - m_initial_pos).len();

	float drop = 0.0f;
	if (m_fragDamageDropPerMeter > 0.0f && distance > m_fragDamageDropMinDistance)
		drop = (distance - m_fragDamageDropMinDistance) * m_fragDamageDropPerMeter;

	return (int)max(0.0f, (float)m_damage - drop);
}

//------------------------------------------------------------------------
void CProjectile::TrailSound(bool enable, const Vec3 &dir)
{
	if (enable)
	{
		if (!m_pAmmoParams->pTrail || !m_pAmmoParams->pTrail->sound)
			return;

		m_trailSoundId = GetSoundProxy()->PlaySound(m_pAmmoParams->pTrail->sound, Vec3(0,0,0), FORWARD_DIRECTION, FLAG_SOUND_DEFAULT_3D, eSoundSemantic_Projectile, 0, 0);
		if (m_trailSoundId != INVALID_SOUNDID)
		{
			ISound *pSound=GetSoundProxy()->GetSound(m_trailSoundId);
			if (pSound)
				pSound->SetLoopMode(true);
		}
	}
	else if (m_trailSoundId!=INVALID_SOUNDID)
	{
		GetSoundProxy()->StopSound(m_trailSoundId);
		m_trailSoundId=INVALID_SOUNDID;
	}
}

//------------------------------------------------------------------------
bool CProjectile::CanPlayFragmentSound() const
{
	return !IsFragment() || (m_fragmentSounds && m_fragmentSounds->remaining > 0);
}

void CProjectile::CountFragmentSound()
{
	if (m_fragmentSounds)
		--m_fragmentSounds->remaining;
}

//------------------------------------------------------------------------
void CProjectile::WhizSound(bool enable, const Vec3 &pos, const Vec3 &dir)
{
	if (enable)
	{
		if (!m_pAmmoParams->pWhiz || !gEnv->pSoundSystem || !CanPlayFragmentSound())
			return;

		ISound *pSound=gEnv->pSoundSystem->CreateSound(m_pAmmoParams->pWhiz->sound, FLAG_SOUND_DEFAULT_3D|FLAG_SOUND_SELFMOVING);
		if (pSound)
		{
			CountFragmentSound();
			m_whizSoundId = pSound->GetId();

			pSound->SetSemantic(eSoundSemantic_Projectile);
			pSound->SetPosition(pos);
			pSound->SetDirection(dir*m_pAmmoParams->pWhiz->speed);
			pSound->Play();
		}
	}
	else if (m_whizSoundId!=INVALID_SOUNDID)
	{
		if (gEnv->pSoundSystem)
		{
			ISound *pSound=gEnv->pSoundSystem->GetSound(m_whizSoundId);
			// only stop looping sounds and oneshots does not get cut when hitting a surface
			if (pSound && pSound->GetFlags() & FLAG_SOUND_LOOP) 
				pSound->Stop();
		}
		m_whizSoundId=INVALID_SOUNDID;
	}
}

//------------------------------------------------------------------------
void CProjectile::RicochetSound(const Vec3 &pos, const Vec3 &dir)
{
	if (!m_pAmmoParams->pRicochet || !gEnv->pSoundSystem || !CanPlayFragmentSound())
		return;

	ISound *pSound=gEnv->pSoundSystem->CreateSound(m_pAmmoParams->pRicochet->sound, FLAG_SOUND_DEFAULT_3D|FLAG_SOUND_SELFMOVING);
	if (pSound)
	{
		CountFragmentSound();
		pSound->SetSemantic(eSoundSemantic_Projectile);
		pSound->SetPosition(pos);
		pSound->SetDirection(dir*m_pAmmoParams->pRicochet->speed);
		pSound->Play();
	}
}

//------------------------------------------------------------------------
void CProjectile::TrailEffect(bool enable, bool underWater /*=false*/)
{
	if (enable)
	{
		const STrailParams* pTrail = NULL;
		if(!underWater)
			pTrail = m_pAmmoParams->pTrail;
		else
			pTrail = m_pAmmoParams->pTrailUnderWater;

		if (!pTrail)
			return;

		bool fpOwner = false;
		if(CWeapon *pWep = GetWeapon())
			if(pWep->GetStats().fp)
				fpOwner = true;

		if(fpOwner && pTrail->effect_fp)
		{
			m_trailEffectId = AttachEffect(true, 0, pTrail->effect_fp, Vec3(0,0,0), Vec3(0,1,0), pTrail->scale, pTrail->prime);
		}
		else if (pTrail->effect)
		{
			if(!underWater)
				m_trailEffectId = AttachEffect(true, 0, pTrail->effect, Vec3(0,0,0), Vec3(0,1,0), pTrail->scale, pTrail->prime);
			else
				m_trailUnderWaterId = AttachEffect(true, 0, pTrail->effect, Vec3(0,0,0), Vec3(0,1,0), pTrail->scale, pTrail->prime);
		}

	}
	else if (m_trailEffectId>=0 && !underWater)
	{
		AttachEffect(false, m_trailEffectId);
		m_trailEffectId=-1;
	}
	else if(m_trailUnderWaterId>=0 && underWater)
	{
		AttachEffect(false, m_trailUnderWaterId);
		m_trailUnderWaterId=-1;
	}
}

//------------------------------------------------------------------------
int CProjectile::AttachEffect(bool attach, int id, const char *name, const Vec3 &offset, const Vec3 &dir, float scale, bool bParticlePrime)
{
	// m_trailEffectId is -1 for invalid, otherwise it's the slot number where the particle effect was loaded
	if (!attach)
	{
		if (id>=0)
			GetEntity()->FreeSlot(id);
	}
	else
	{
		IParticleEffect *pParticleEffect = gEnv->p3DEngine->FindParticleEffect(name);
		if (!pParticleEffect)
			return -1;

		// find a free slot
		SEntitySlotInfo dummy;
		int i=0;
		while (GetEntity()->GetSlotInfo(i, dummy))
			i++;

		GetEntity()->LoadParticleEmitter(i, pParticleEffect, 0, bParticlePrime, true);
		Matrix34 tm = IParticleEffect::ParticleLoc(offset, dir, scale);
		GetEntity()->SetSlotLocalTM(i, tm);

		return i;
	}

	return -1;
}

//------------------------------------------------------------------------
IEntitySoundProxy *CProjectile::GetSoundProxy()
{
	IEntitySoundProxy *pSoundProxy=static_cast<IEntitySoundProxy *>(GetEntity()->GetProxy(ENTITY_PROXY_SOUND));
	if (!pSoundProxy)
		pSoundProxy=static_cast<IEntitySoundProxy *>(GetEntity()->CreateProxy(ENTITY_PROXY_SOUND));

	assert(pSoundProxy);

	return pSoundProxy;
}

void CProjectile::FlashbangEffect(const SFlashbangParams* flashbang)
{
	if (!flashbang)
		return;

	const float radius = flashbang->maxRadius;
	IEntity* pOwnerEntity = gEnv->pEntitySystem->GetEntity(m_ownerId);
	gEnv->pAISystem->GrenadeEvent(GetEntity()->GetWorldPos(), radius, AIGE_FLASH_BANG, GetEntity(), pOwnerEntity);

/*
	// collect nearby players and enemies
	SEntityProximityQuery query;
	Vec3 center = GetEntity()->GetWorldPos();
	AABB queryBox(Vec3(center.x - radius, center.y - radius, center.z - radius), Vec3(center.x + radius, center.y + radius, center.z + radius));
	query.box = queryBox;
	gEnv->pEntitySystem->QueryProximity(query);
	
	for (int i = 0; i < query.nCount; i++)
	{
		IEntity *ent = query.pEntities[i];
		if (ent)
		{
			//CryLogAlways("found: %s in box", ent->GetName());
			// cull based on geom
			IActor *trgActor = gEnv->pGame->GetIGameFramework()->GetIActorSystem()->GetActor(ent->GetId());
			if (trgActor)
			{
				IActor *clientActor = gEnv->pGame->GetIGameFramework()->GetClientActor();

				//We don't need it for clientActor
				if(clientActor && clientActor->GetEntityId() == trgActor->GetEntityId())
					continue;

				AABB bbox;
				ent->GetWorldBounds(bbox);
				Vec3 eyePos = bbox.GetCenter();
				Vec3 dir = (Vec3)ent->GetWorldAngles();

				SMovementState state;
				if (IMovementController *pMV = trgActor->GetMovementController())
				{
					pMV->GetMovementState(state);
					eyePos = state.eyePosition;
					dir = state.aimDirection;
				}

				Vec3 dirToTrg = eyePos - GetEntity()->GetWorldPos();
				ray_hit hit;
				static const int objTypes = ent_static | ent_terrain | ent_rigid | ent_sleeping_rigid;
				static const unsigned int flags = rwi_stop_at_pierceable|rwi_colltype_any;
				int col = gEnv->pPhysicalWorld->RayWorldIntersection(GetEntity()->GetWorldPos(), dirToTrg, objTypes, flags, &hit, 1, GetEntity()->GetPhysics());

				if (col)
				{
					continue; // hit geom between ent and flashbang
				}

				// Signal the AI to react to the flash bang.
				// The view angle is not being checked as it feels like a bug if
				// the AI does not react to the flash.
				if (ent->GetAI())
				{
					IAISignalExtraData* pExtraData = gEnv->pAISystem->CreateSignalExtraData();
					pExtraData->iValue = 0;
					gEnv->pAISystem->SendSignal(SIGNALFILTER_SENDER, 1, "OnExposedToFlashBang", ent->GetAI(), pExtraData);
				}
			}

		}
	}

*/
}
//------------------------------------------------------------------------
void CProjectile::ScaledEffect(const SScaledEffectParams* pScaledEffect)
{
	if (!pScaledEffect)
		return;

	float lifetime = m_pAmmoParams->lifetime;
	
	IActor *local = gEnv->pGame->GetIGameFramework()->GetClientActor();
	if (local)
	{
		float dist = (GetEntity()->GetWorldPos() - local->GetEntity()->GetWorldPos()).len();
		if (m_totalLifetime < pScaledEffect->delay || pScaledEffect->radius == 0.0f)
			return;

		float fadeInAmt = 1.0f;
		float fadeOutAmt = 1.0f;
		if (pScaledEffect->fadeInTime > 0.0f)
		{
			fadeInAmt = (m_totalLifetime - pScaledEffect->delay) / pScaledEffect->fadeInTime;
			fadeInAmt = min(fadeInAmt, 1.0f);
			fadeOutAmt = 1.0f - (m_totalLifetime - (lifetime - pScaledEffect->fadeOutTime)) / pScaledEffect->fadeOutTime;
			fadeOutAmt = max(fadeOutAmt, 0.0f);
		}

		if (!m_obstructObject && pScaledEffect->aiObstructionRadius != 0.0f)
		{
			pe_params_pos pos;
			pos.scale = 0.1f;
			pos.pos = GetEntity()->GetWorldPos() + Vec3(0,0,pScaledEffect->aiObstructionRadius/4 * pos.scale);
			m_obstructObject = gEnv->pPhysicalWorld->CreatePhysicalEntity(PE_STATIC, &pos);
			if (m_obstructObject)
			{
				primitives::sphere sphere;
				sphere.center = Vec3(0,0,0);
				sphere.r = pScaledEffect->aiObstructionRadius;
				int obstructID = gEnv->p3DEngine->GetMaterialManager()->GetSurfaceTypeIdByName("mat_obstruct");
				IGeometry *pGeom = gEnv->pPhysicalWorld->GetGeomManager()->CreatePrimitive(primitives::sphere::type, &sphere);
				phys_geometry *geometry = gEnv->pPhysicalWorld->GetGeomManager()->RegisterGeometry(pGeom, obstructID);
				pe_geomparams params;
				params.flags = geom_colltype14;
				geometry->nRefCount = 0; // automatically delete geometry
				m_obstructObject->AddGeometry(geometry, &params);
			}
		}
		else
		{
			pe_params_pos pos;
			pos.scale = 0.1f + min(fadeInAmt, fadeOutAmt) * 0.9f;
			pos.pos = GetEntity()->GetWorldPos() + Vec3(0,0, pScaledEffect->aiObstructionRadius/4.0f * pos.scale);
			m_obstructObject->SetParams(&pos);

			// Signal the AI
			if (gEnv->pAISystem && !m_scaledEffectSignaled &&  m_totalLifetime > (pScaledEffect->delay + pScaledEffect->fadeInTime))
			{
				m_scaledEffectSignaled = true;

				IEntity* pOwnerEntity = gEnv->pEntitySystem->GetEntity(m_ownerId);
				gEnv->pAISystem->GrenadeEvent(pos.pos, pScaledEffect->aiObstructionRadius*1.5f, AIGE_SMOKE, GetEntity(), pOwnerEntity);

/*				AutoAIObjectIter it(gEnv->pAISystem->GetFirstAIObjectInRange(IAISystem::OBJFILTER_TYPE, AIOBJECT_PUPPET, pos.pos, pScaledEffect->aiObstructionRadius*1.5f, false));
				for(; it->GetObject(); it->Next())
				{
					IAIObject* pAI = it->GetObject();
					if (!pAI->IsEnabled()) continue;
					gEnv->pAISystem->SendSignal(SIGNALFILTER_SENDER, 1, "OnExposedToSmoke", pAI);
				}*/
			}
		}

		if (dist > pScaledEffect->radius)
		{
			gEnv->p3DEngine->SetPostEffectParam(pScaledEffect->ppname, 0.0f);
			return;
		}

		float effectAmt = 1.0f - (dist / pScaledEffect->radius);
		effectAmt = max(effectAmt, 0.0f);
		float effectVal = effectAmt * pScaledEffect->maxValue;
		effectVal *= fadeInAmt;
		m_scaledEffectval = effectVal;

		gEnv->p3DEngine->SetPostEffectParam(pScaledEffect->ppname, effectVal);
	}
}
//------------------------------------------------------------------------
void CProjectile::EndScaledEffect(const SScaledEffectParams* pScaledEffect)
{
	if (!pScaledEffect || m_scaledEffectval == 0.0f)
		return;

	IActor *local = gEnv->pGame->GetIGameFramework()->GetClientActor();
	if (local)
	{
		if (pScaledEffect->fadeOutTime > 0.0f)
		{
			CActor *act = (CActor *)local;
			if (act->GetScreenEffects() != 0)
			{
				CPostProcessEffect *blur = new CPostProcessEffect(local->GetEntityId(), pScaledEffect->ppname, 0.0f);
				CLinearBlend *linear = new CLinearBlend(1.0f);
				act->GetScreenEffects()->StartBlend(blur, linear, 1.0f/pScaledEffect->fadeOutTime, 70);
			}
		}
		else
		{
			gEnv->p3DEngine->SetPostEffectParam(pScaledEffect->ppname, 0.0f);
		}
	}
}

//------------------------------------------------------------------------
void CProjectile::Ricochet(EventPhysCollision *pCollision)
{
	if (!m_pAmmoParams->pRicochet || !CanPlayFragmentSound())
		return;

	IActor *pActor = g_pGame->GetIGameFramework()->GetClientActor();
	if (!pActor)
		return;

	Vec3 dir=pCollision->vloc[0];
	dir.NormalizeSafe();

	float dot=pCollision->n.Dot(dir);

	if (dot>=0.0f) // backface
		return;

	float b=0,f=0;
	uint matPierceability=0;
	if (!gEnv->pPhysicalWorld->GetSurfaceParameters(pCollision->idmat[1], b, f, matPierceability))
		return;

	matPierceability&=sf_pierceable_mask;
	float probability=0.25+0.25*(MAX(0,7-matPierceability)/7.0f);
	if ((matPierceability && matPierceability>=8) || Random()>probability)
		return;

	f32 cosine = dir.Dot(-pCollision->n);
	if (cosine>1.0f)cosine=1.0f;
	if (cosine<-1.0f)	cosine=-1.0f;
	float angle=RAD2DEG( cry_fabsf(cry_acosf(cosine)) );
	if (angle<10.0f)
		return;

	Vec3 ricochetDir = -2.0f*dot*pCollision->n+dir;
	ricochetDir.NormalizeSafe();

	Ang3 angles=Ang3::GetAnglesXYZ(Matrix33::CreateRotationVDir(ricochetDir));

	float rx=Random()-0.5f;
	float rz=Random()-0.5f;

	angles.x+=rx*DEG2RAD(10.0f);
	angles.z+=rz*DEG2RAD(10.0f);

	ricochetDir=Matrix33::CreateRotationXYZ(angles).GetColumn(1).normalized();

	Lineseg line(pCollision->pt, pCollision->pt+ricochetDir*20.0f);
	Vec3 player = pActor->GetEntity()->GetWorldPos();

	float t;
	float distanceSq=Distance::Point_LinesegSq(player, line, t);

	if (distanceSq < 7.5*7.5 && (t>=0.0f && t<=1.0f))
	{
		if (distanceSq >= 0.25*0.25)
		{
			Sphere s;
			s.center = player;
			s.radius = 6.0f;

			Vec3 entry,exit;
			int intersect=Intersect::Lineseg_Sphere(line, s, entry,exit);
			if (intersect) // one entry or one entry and one exit
			{
				if (intersect==0x2)
					entry=pCollision->pt;
				RicochetSound(entry, ricochetDir);

				//gEnv->pRenderer->GetIRenderAuxGeom()->DrawLine(entry, ColorB(255, 255, 255, 255), entry+ricochetDir, ColorB(255, 255, 255, 255), 2);
			}
		}
	}
}


CWeapon *CProjectile::GetWeapon()
{
	if (m_weaponId)
	{
		IItem *pItem=g_pGame->GetIGameFramework()->GetIItemSystem()->GetItem(m_weaponId);
		if (pItem)
			return static_cast<CWeapon *>(pItem->GetIWeapon());
	}
	return 0;
}

EntityId CProjectile::GetOwnerId()const
{
    return m_ownerId;
}

float CProjectile::GetSpeed() const
{ 
	return m_pAmmoParams->speed;
}

//==================================================================
void CProjectile::OnHit(const HitInfo& hit)
{
	//C4, special case
	if(m_noBulletHits)
		return;

	//Reduce hit points if hit, and explode (only for C4, AVMine and ClayMore)
	if(hit.targetId==GetEntityId() && m_hitPoints>0 && !m_destroying)
	{
		m_hitPoints -= (int)hit.damage;

		if(m_hitPoints<=0)
			Explode(true);
	}
}
//==================================================================
void CProjectile::OnExplosion(const ExplosionInfo& explosion)
{	

}
//==================================================================
void CProjectile::OnServerExplosion(const ExplosionInfo& explosion)
{
	//In case this was the same projectile that created the explosion, hitPoints should be already 0
	if(m_hitPoints<=0 || m_destroying)
		return;

	//Not explode if frozen
	if (CGameRules * pGameRules = g_pGame->GetGameRules())
		if(pGameRules->IsFrozen(GetEntityId()))
			return;

	//One check more, just in case...
	//if(CWeapon* pWep = GetWeapon())
		//if(pWep->GetEntityId()==explosion.weaponId)
			//return;

	//Stolen from SinglePlayer.lua ;p
	IPhysicalEntity *pPE = GetEntity()->GetPhysics();
	if(pPE)
	{
		float obstruction = 1.0f-gEnv->pSystem->GetIPhysicalWorld()->IsAffectedByExplosion(pPE);

	  float distance	= (GetEntity()->GetWorldPos()-explosion.pos).len();
    distance = max(0.0f, min(distance,explosion.radius));
		
		float		 effect = (explosion.radius-distance)/explosion.radius;
		effect =  max(min(1.0f, effect*effect), 0.0f);
		effect =  effect*(1.0f-obstruction*0.7f); 
		
		m_hitPoints -= (int)(effect*explosion.damage);

		if(m_hitPoints<=0)
			Explode(true);
	}

}

//---------------------------------------------------------------------------------
void CProjectile::SetDefaultParticleParams(pe_params_particle *pParams)
{
 //Use ammo params if they exist
 if(m_pAmmoParams && m_pAmmoParams->pParticleParams)
 {
	 pParams->mass = m_pAmmoParams->pParticleParams->mass; 
	 pParams->size = m_pAmmoParams->pParticleParams->size;
	 pParams->thickness = m_pAmmoParams->pParticleParams->thickness;
	 pParams->heading.Set(0.0f,0.0f,0.0f);
	 pParams->velocity = 0.0f;
	 pParams->wspin = m_pAmmoParams->pParticleParams->wspin;
	 pParams->gravity = m_pAmmoParams->pParticleParams->gravity;
	 pParams->normal.Set(0.0f,0.0f,0.0f);
	 pParams->kAirResistance = m_pAmmoParams->pParticleParams->kAirResistance;
	 pParams->accThrust = m_pAmmoParams->pParticleParams->accThrust;
	 pParams->accLift = m_pAmmoParams->pParticleParams->accLift;
	 pParams->q0.SetIdentity(); 
	 pParams->surface_idx = m_pAmmoParams->pParticleParams->surface_idx;
	 pParams->flags = m_pAmmoParams->pParticleParams->flags;
	 pParams->pColliderToIgnore = NULL;
	 pParams->iPierceability = m_pAmmoParams->pParticleParams->iPierceability;
 }
 else
 {
	 int type = pParams->type;
	 memset(pParams,0,sizeof(pe_params_particle));
	 pParams->type = type;
	 pParams->velocity = 0.0f;
	 pParams->iPierceability = 7;	  
 }
}

void CProjectile::GetMemoryStatistics(ICrySizer *s)
{
	s->Add(*this);
}

void CProjectile::PostRemoteSpawn()
{
	Launch(m_initial_pos, m_initial_vel, m_initial_dir);
}

//------------------------------------------------------------------------
void CProjectile::SerializeSpawnInfo( TSerialize ser )
{
	ser.Value("hostId", m_hostId, 'eid');
	ser.Value("ownerId", m_ownerId, 'eid');
	ser.Value("weaponId", m_weaponId, 'eid');
	ser.Value("fmId", m_fmId, 'fmod');
	ser.Value("pos", m_initial_pos, 'wrld');
	ser.Value("dir", m_initial_dir, 'dir0');
	ser.Value("vel", m_initial_vel, 'vel0');
	ser.Value("tracked", m_tracked, 'bool');

	if (ser.IsReading())
		SetParams(m_ownerId, m_hostId, m_weaponId, m_fmId, m_damage, m_hitTypeId);
}

//------------------------------------------------------------------------
ISerializableInfoPtr CProjectile::GetSpawnInfo()
{
	struct SInfo : public ISerializableInfo
	{
		EntityId hostId;
		EntityId ownerId;
		EntityId weaponId;
		int fmId;
		Vec3 pos;
		Vec3 dir;
		Vec3 vel;
		bool tracked;
		void SerializeWith( TSerialize ser )
		{
			ser.Value("hostId", hostId, 'eid');
			ser.Value("ownerId", ownerId, 'eid');
			ser.Value("weaponId", weaponId, 'eid');
			ser.Value("fmId", fmId, 'fmod');
			ser.Value("pos", pos, 'wrld');
			ser.Value("dir", dir, 'dir0');
			ser.Value("vel", vel, 'vel0');
			ser.Value("tracked", tracked, 'bool');
		}
	};

	SInfo *p = new SInfo();
	p->hostId=m_hostId;
	p->ownerId=m_ownerId;
	p->weaponId=m_weaponId;
	p->fmId=m_fmId;
	p->pos=m_initial_pos;
	p->dir=m_initial_dir;
	p->vel=m_initial_vel;
	p->tracked=m_tracked;
	
	return p;
}

uint8 CProjectile::GetDefaultProfile( EEntityAspects aspect )
{
	if (aspect == eEA_Physics)
		return m_pAmmoParams->physicalizationType;
	else
		return 0;
}


//------------------------------------------------------------------------
void CProjectile::PostSerialize()
{
//	InitWithAI();
}

//------------------------------------------------------------------------
void CProjectile::InitWithAI()
{
	// register with ai if needed
	//FIXME
	//make AI ignore grenades thrown by AI; needs proper/readable grenade reaction
	if (m_pAmmoParams->aiType!=AIOBJECT_NONE)
	{
		bool	isFriendlyGrenade(true);
		IEntity *pOwnerEntity = gEnv->pEntitySystem->GetEntity(m_ownerId);

		if (pOwnerEntity && pOwnerEntity->GetAI())
			isFriendlyGrenade = (pOwnerEntity->GetAI()->GetAIType()==AIOBJECT_PUPPET);

		if (!isFriendlyGrenade)
		{
			AIObjectParameters params;
			GetEntity()->RegisterInAISystem(m_pAmmoParams->aiType, params);
		}
	}
	GetGameObject()->SetAIActivation(eGOAIAM_Always);
}

