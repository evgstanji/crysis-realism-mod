/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2007.
-------------------------------------------------------------------------
$Id$
$DateTime$
Description: Binocular/Scopes HUD object (refactored from old HUD code)

-------------------------------------------------------------------------
History:
- 17:04:2007  17:30 : Created by Jan Muller

*************************************************************************/

#include "StdAfx.h"
#include "HUDScopes.h"
#include "HUD.h"
#include "HUDRadar.h"
#include "HUDSilhouettes.h"
#include "GameFlashAnimation.h"
#include "../Actor.h"
#include "IWorldQuery.h"
#include "GameRules.h"
#include "GameCVars.h"
#include "CoopAI.h"
#include "Weapon.h"

//-----------------------------------------------------------------------------------------------------

#undef HUD_CALL_LISTENERS
#define HUD_CALL_LISTENERS(func) \
{ \
	if (g_pHUD->m_hudListeners.empty() == false) \
	{ \
	g_pHUD->m_hudTempListeners = g_pHUD->m_hudListeners; \
	for (std::vector<CHUD::IHUDListener*>::iterator tmpIter = g_pHUD->m_hudTempListeners.begin(); tmpIter != g_pHUD->m_hudTempListeners.end(); ++tmpIter) \
	(*tmpIter)->func; \
	} \
}

//-----------------------------------------------------------------------------------------------------

CHUDScopes::CHUDScopes(CHUD *pHUD) : g_pHUD(pHUD)
{
	m_eShowScope = ESCOPE_NONE;
	m_fBinocularDistance = 0.0f;
	m_bShowBinoculars = false;
	m_bShowBinocularsNoHUD = false;
	m_bThirdPerson = false;
	m_bDestroyBinocularsAtNextFrame = false;
	m_iZoomLevel = 0;
	LoadFlashFiles();
}

//-----------------------------------------------------------------------------------------------------

CHUDScopes::~CHUDScopes()
{
	m_animBinoculars.Unload();
	m_animSniperScope.Unload();
}

//-----------------------------------------------------------------------------------------------------

void CHUDScopes::LoadFlashFiles(bool force)
{
	m_animSniperScope.Load("Libs/UI/HUD_ScopeSniper.gfx",eFD_Center, eFAF_ManualRender|eFAF_ThisHandler);
	// Everything which is overlapped by the binoculars / scopes MUST be created before them
	if(force)
	{
		m_animBinoculars.Load("Libs/UI/HUD_Binoculars.gfx",eFD_Center,eFAF_ManualRender|eFAF_ThisHandler);
	}
	else
	{
		m_animBinoculars.Init("Libs/UI/HUD_Binoculars.gfx",eFD_Center,eFAF_ManualRender|eFAF_ThisHandler);
	}
}

//-----------------------------------------------------------------------------------------------------

// CXP_IMM 05 (21.11.2026): with hud_cxpBinocularScan 1 the binoculars outline only what the camera can see: there must be
// a clear line to the head or the chest. One soldier is re-checked at most 5 times a second.
// Leaves have no collision, so a soldier in a bush still counts as seen.
// CXP coop: a client has no AI objects, the head is then taken from the actor's own eyes.
namespace
{
	struct SCXPBinocularSeen
	{
		float time;
		bool seen;
	};
}

static Vec3 CXPBinocularHead(IEntity *pEntity, IActor *pActor)
{
	if(IAIObject *pAIObject = pEntity->GetAI())
		return pAIObject->GetPos();
	if(IMovementController *pMC = pActor ? pActor->GetMovementController() : 0)
	{
		SMovementState state;
		pMC->GetMovementState(state);
		if(!state.eyePosition.IsZero())
			return state.eyePosition;
	}
	return pEntity->GetWorldPos() + Vec3(0.0f, 0.0f, 1.6f);
}

static bool CXPBinocularSees(IEntity *pEntity, IActor *pActor, IPhysicalEntity *pViewerPhysics)
{
	static std::map<EntityId, SCXPBinocularSeen> s_seen;
	static float s_lastLog = -100.0f;

	const float now = gEnv->pTimer->GetFrameStartTime().GetSeconds();
	const EntityId id = pEntity->GetId();

	std::map<EntityId, SCXPBinocularSeen>::iterator it = s_seen.find(id);
	if(it != s_seen.end() && fabsf(now - it->second.time) < 0.2f)
		return it->second.seen;

	const Vec3 camera = gEnv->pSystem->GetViewCamera().GetPosition();
	const Vec3 head = CXPBinocularHead(pEntity, pActor);
	const Vec3 chest = (head + pEntity->GetWorldPos()) * 0.5f;
	const Vec3 points[2] = {head, chest};

	bool seen = false;
	for(int i = 0; i < 2 && !seen; ++i)
	{
		ray_hit hit;
		memset(&hit, 0, sizeof(hit));
		hit.dist = -1.0f;
		const int hits = gEnv->pPhysicalWorld->RayWorldIntersection(camera, points[i] - camera,
			ent_static|ent_terrain|ent_rigid|ent_sleeping_rigid, (13&rwi_pierceability_mask), &hit, 1,
			pViewerPhysics, pEntity->GetPhysics());
		seen = (hits <= 0 || hit.dist < 0.0f);
	}

	if(it == s_seen.end())
	{
		if(s_seen.size() > 128)
			s_seen.clear();
		SCXPBinocularSeen entry = {now, seen};
		s_seen[id] = entry;
	}
	else
	{
		if(it->second.seen != seen && fabsf(now - s_lastLog) > 1.0f)
		{
			s_lastLog = now;
			CryLogAlways("[CXP_IMM] 05 binoculars: %s %s", pEntity->GetName(), seen ? "in clear view, outlined" : "behind cover, no outline");
		}
		it->second.time = now;
		it->second.seen = seen;
	}
	return seen;
}

//-----------------------------------------------------------------------------------------------------

bool CHUDScopes::GetEnemyAlertness(IEntity *pEntity,IAIObject *pAIPlayer,int &iAlertnessState)
{
	iAlertnessState = 0;
	IAIObject *pAIObject = pEntity->GetAI();
	if(pAIObject)
	{
		// Display only enemies
		if(!pAIObject->IsHostile(pAIPlayer,false) || !pAIObject->IsEnabled())
			return false;
		IUnknownProxy *pUnknownProxy = pAIObject->GetProxy();
		iAlertnessState = pUnknownProxy ? pUnknownProxy->GetAlertnessState() : 0;
		return true;
	}
	bool hostile = false;
	bool enabled = false;
	return CoopAI::GetMirroredAI(pEntity->GetId(), hostile, iAlertnessState, &enabled) && hostile && enabled;
}

void CHUDScopes::SetSilhouette(IActor *pActor,int iAlertnessState)
{
	// CXP_IMM 05: one colour for everybody, the alert state of the enemy is not shown. hud_cxpBinocularScan 2 = as in vanilla
	if(g_pGameCVars->hud_cxpBinocularScan != 2)
		iAlertnessState = 0;
	if(0 == iAlertnessState)
	{
		float r = ((unsigned char) ((g_pGameCVars->hud_colorLine >> 16)	& 0xFF)) / 255.0f;
		float g = ((unsigned char) ((g_pGameCVars->hud_colorLine >> 8)	& 0xFF)) / 255.0f;
		float b = ((unsigned char) ((g_pGameCVars->hud_colorLine >> 0)	& 0xFF)) / 255.0f;
		g_pHUD->m_pHUDSilhouettes->SetSilhouette(pActor,r,g,b,1.0f,-1);
	}
	else if(1 == iAlertnessState)
	{
		g_pHUD->m_pHUDSilhouettes->SetSilhouette(pActor,0.86274f,0.7f,0.4745f,1.0f,-1);
	}
	else
	{
		g_pHUD->m_pHUDSilhouettes->SetSilhouette(pActor,0.5f,0.19215f,0.17647f,1.0f,-1);
	}
}

//-----------------------------------------------------------------------------------------------------

void CHUDScopes::Update(float fDeltaTime)
{
	if(m_bDestroyBinocularsAtNextFrame)
	{
		m_animBinoculars.Unload();
		m_bDestroyBinocularsAtNextFrame = false;
	}
	if(m_animSniperScope.GetVisible())
	{
		m_animSniperScope.GetFlashPlayer()->Advance(fDeltaTime);
		m_animSniperScope.GetFlashPlayer()->Render();
	}
	if(m_animBinoculars.GetVisible())
	{
		m_animBinoculars.GetFlashPlayer()->Advance(fDeltaTime);
		m_animBinoculars.GetFlashPlayer()->Render();
	}
}

//-----------------------------------------------------------------------------------------------------

void CHUDScopes::DisplayBinoculars(CPlayer* pPlayerActor)
{
	if(!pPlayerActor)
		return;

	CCamera &rCamera = gEnv->pSystem->GetViewCamera();

	int iZoomMode = -1;

	// We need to update zoom factor even in cinematics (Scope::Zooom functions are not called)
	IItemSystem *pItemSystem = gEnv->pGame->GetIGameFramework()->GetIItemSystem();
	IInventory *pInventory = pPlayerActor->GetInventory();
	if(pItemSystem && pInventory)
	{
		IEntityClass *pBinocularsClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass("Binoculars");
		IItem *pBinocularsItem = pBinocularsClass ? pItemSystem->GetItem(pInventory->GetItemByClass(pBinocularsClass)) : NULL;
		IWeapon *pBinocularsWeapon = pBinocularsItem ? pBinocularsItem->GetIWeapon() : NULL;

		if(pBinocularsWeapon)
		{
			IZoomMode *pZoomMode = pBinocularsWeapon->GetZoomMode("Scope");
			CRY_ASSERT(pZoomMode);

			if(pZoomMode)
			{
				int iMaxZoomSteps = pZoomMode->GetMaxZoomSteps();
				CRY_ASSERT(3 == iMaxZoomSteps);

				float fFov0 = pZoomMode->GetZoomFoVScale(0);
				float fFov1 = pZoomMode->GetZoomFoVScale(1);
				float fFov2 = pZoomMode->GetZoomFoVScale(2);
				float fFov3 = pZoomMode->GetZoomFoVScale(3);

				float fFov = rCamera.GetFov();

				if(fFov <= fFov2)
					iZoomMode = 3;
				else if(fFov <= fFov1)
					iZoomMode = 2;
				else if(fFov <= fFov0)
					iZoomMode = 1;
				else
					iZoomMode = 0;
			}
		}
	}

	m_animBinoculars.Invoke("setZoomMode",iZoomMode);

	char szY[32];
	sprintf(szY,"%f",336.0f+rCamera.GetViewdir().z*360.0f);

	m_animBinoculars.CheckedSetVariable("Root.Binoculars.Attitude._y",szY);

	wchar_t szN[32];
	wchar_t szW[32];
	g_pHUD->GetGPSPosition(szN,szW);

	SFlashVarValue args[2] = {szN, szW};
	m_animBinoculars.Invoke("setPosition", args, 2);

	IAIObject *pAIPlayer = pPlayerActor->GetEntity()->GetAI();
	if(!pAIPlayer && !gEnv->bMultiplayer)
		return;

	const std::vector<EntityId> *entitiesInProximity = g_pHUD->m_pHUDRadar->GetNearbyEntities();

	const std::deque<CHUDRadar::RadarEntity> *pEntitiesOnRadar = g_pHUD->GetRadar()->GetEntitiesList();

	if(!entitiesInProximity->empty() || !pEntitiesOnRadar->empty())
	{
		std::map<EntityId, bool> drawnEntities;

		for(std::deque<CHUDRadar::RadarEntity>::const_iterator iter=pEntitiesOnRadar->begin(); iter!=pEntitiesOnRadar->end(); ++iter)
		{
			EntityId uiEntityId = (*iter).m_id;

			IEntity *pEntity = gEnv->pEntitySystem->GetEntity(uiEntityId);
			if(!pEntity)
				continue;

			IActor *pActor = gEnv->pGame->GetIGameFramework()->GetIActorSystem()->GetActor(pEntity->GetId());
			if(!pActor)
				continue;

			int iAlertnessState = 0;
			if(!GetEnemyAlertness(pEntity,pAIPlayer,iAlertnessState))
				continue;

			// CXP_IMM 05: 0 = no outlines at all, 1 = only with a clear line to the soldier, 2 = as in vanilla
			const int cxpScan = g_pGameCVars->hud_cxpBinocularScan;
			if(cxpScan == 0 || (cxpScan == 1 && !CXPBinocularSees(pEntity, pActor, pPlayerActor->GetEntity()->GetPhysics())))
			{
				g_pHUD->m_pHUDSilhouettes->ResetSilhouette(uiEntityId);
				drawnEntities[uiEntityId] = true;
				continue;
			}

			SetSilhouette(pActor,iAlertnessState);

			drawnEntities[uiEntityId] = true;
		}

		if(g_pGameCVars->g_difficultyLevel < 3)
		{
			for(std::vector<EntityId>::const_iterator iter=entitiesInProximity->begin(); iter!=entitiesInProximity->end(); ++iter)
			{
				EntityId uiEntityId = (*iter);

				IEntity *pEntity = gEnv->pEntitySystem->GetEntity(uiEntityId);
				if(!pEntity)
					continue;

				IActor *pActor = gEnv->pGame->GetIGameFramework()->GetIActorSystem()->GetActor(pEntity->GetId());
				if(!pActor)
					continue;

				if(stl::find_in_map(drawnEntities, uiEntityId, false))
					continue;

				if(!gEnv->bMultiplayer || CoopAI::IsCoopSession())
				{
					int iAlertnessState = 0;
					if(!GetEnemyAlertness(pEntity,pAIPlayer,iAlertnessState))
						continue;

					SetSilhouette(pActor,iAlertnessState);
				}
				else
				{
					if(g_pGame->GetGameRules()->GetTeam(pPlayerActor->GetEntityId()) == g_pGame->GetGameRules()->GetTeam(pEntity->GetId()))
						continue;

					// Do not display any silouhette in MP (Eric's request)
//					SetSilhouette(pActor,NULL);
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------------------------------

void CHUDScopes::DisplayScope(CPlayer* pPlayerActor)
{
	CGameFlashAnimation *pScope = NULL;
	if(m_eShowScope==ESCOPE_SNIPER)
		pScope = &m_animSniperScope;

	if(pScope)
	{
		SMovementState sMovementState;
		pPlayerActor->GetMovementController()->GetMovementState(sMovementState);

		char szY[32];
		sprintf(szY,"%f",384.0f+sMovementState.eyeDirection.z*360.0f);

		const ray_hit *pRay = pPlayerActor->GetGameObject()->GetWorldQuery()->GetLookAtPoint(500.0f);

		if(pRay)
		{
			char szDistance[32];
			sprintf(szDistance,"%.1f",pRay->dist);

			pScope->Invoke("setDistance",szDistance);
		}
		else
		{
			pScope->Invoke("setDistance","0");
		}
	}
}

//-----------------------------------------------------------------------------------------------------

void CHUDScopes::ShowBinoculars(bool bVisible, bool bShowIfNoHUD, bool bNoFadeOutOnHide)
{
	if(bVisible)
	{
		if(!m_bShowBinoculars)
		{
			g_pHUD->PlaySound(ESound_BinocularsSelect, true);
			g_pHUD->PlaySound(ESound_BinocularsAmbience, true);
		}

		m_animBinoculars.Reload();

		SFlashVarValue args[3] = {true, 1, m_bThirdPerson};
		m_animBinoculars.Invoke("setVisible", args, 3);
		m_bShowBinoculars = true;
		m_bShowBinocularsNoHUD = bShowIfNoHUD;
		m_bDestroyBinocularsAtNextFrame = false;
		g_pHUD->SetAirStrikeBinoculars(true);
	}
	else /* if(!bVisible) */
	{
		if(m_bShowBinoculars)
		{
			g_pHUD->PlaySound(ESound_BinocularsDeselect, true);
			g_pHUD->PlaySound(ESound_BinocularsAmbience, false);
		}
		m_bShowBinoculars = false;
		m_bShowBinocularsNoHUD = false;
		g_pHUD->SetAirStrikeBinoculars(false);
		if (bNoFadeOutOnHide)
			m_animBinoculars.Unload();
		else
			m_animBinoculars.Invoke("closeBinoculars");
		m_iZoomLevel = 0;
	}

	g_pHUD->m_pHUDSilhouettes->SetType((IsBinocularsShown() && !m_bThirdPerson) ? 1 : 0);

	HUD_CALL_LISTENERS(OnBinoculars(bVisible));
}

//-----------------------------------------------------------------------------------------------------

void CHUDScopes::SetBinocularsDistance(float fDistance)
{
	SFlashVarValue args[2] = {(int) fDistance, (int) (((fDistance-(int) fDistance))*100.0f)};
	m_animBinoculars.Invoke("setDistance", args, 2);
	m_fBinocularDistance = fDistance;
}

//-----------------------------------------------------------------------------------------------------

void CHUDScopes::SetBinocularsZoomMode(int iZoomMode)
{
//	m_animBinoculars.Invoke("setZoomMode", iZoomMode);
	m_iZoomLevel = iZoomMode;
}

//-----------------------------------------------------------------------------------------------------

void CHUDScopes::ShowScope(int iVisible)
{
	if(iVisible==ESCOPE_NONE)
	{
		m_animSniperScope.Invoke("setVisible", false);
		m_eShowScope = ESCOPE_NONE;
		return;
	}

	SFlashVarValue args[2] = {true, iVisible};
	m_animSniperScope.Invoke("setVisible", args, 2);
	m_eShowScope = (EScopeMode)iVisible;
	m_iZoomLevel = 0;

	IFlashPlayer* pScopePlayer = m_animSniperScope.GetFlashPlayer();
	if(pScopePlayer)
		pScopePlayer->SetCompositingDepth(0.1f);
}

//-----------------------------------------------------------------------------------------------------

void CHUDScopes::SetScopeZoomMode(int iZoomMode, string &scopeType)
{
	int type = 1;
	if(!stricmp(scopeType.c_str(), "scope_assault"))	//assault scope has no sound atm.
		type = 0;
	else if(!stricmp(scopeType.c_str(), "scope_sniper"))
		type = 2;

	if(type && m_iZoomLevel != iZoomMode)
	{
		if(iZoomMode > m_iZoomLevel)
			g_pHUD->PlaySound((type==2)?ESound_SniperZoomIn:ESound_BinocularsZoomIn);
		else
			g_pHUD->PlaySound((type==2)?ESound_SniperZoomOut:ESound_BinocularsZoomOut);
	}

	m_iZoomLevel = iZoomMode;

	m_animSniperScope.Invoke("setZoomMode", iZoomMode);
}

//-----------------------------------------------------------------------------------------------------

void CHUDScopes::OnToggleThirdPerson(bool thirdPerson)
{
	m_bThirdPerson = thirdPerson;

	SFlashVarValue args[3] = {IsBinocularsShown(), 0, m_bThirdPerson};
	m_animBinoculars.Invoke("setVisible", args, 3);

	g_pHUD->m_pHUDSilhouettes->SetType((IsBinocularsShown() && !m_bThirdPerson) ? 1 : 0);

	if(m_eShowScope==ESCOPE_NONE)
	{
		SFlashVarValue args[3] = {false, 0, m_bThirdPerson};
		m_animSniperScope.Invoke("setVisible", args, 3);
	}
	else if(m_eShowScope==ESCOPE_SNIPER)
	{
		SFlashVarValue args[3] = {false, 2, m_bThirdPerson};
		args[0] = true;
		m_animSniperScope.Invoke("setVisible",args, 3);
	}
}

//-----------------------------------------------------------------------------------------------------

void CHUDScopes::Serialize(TSerialize &ser)
{
	ser.Value("hudBinocular", m_bShowBinoculars);
	ser.Value("hudBinocularZoom", m_iZoomLevel);
	ser.Value("hudBinocularNoHUD", m_bShowBinocularsNoHUD);
	ser.Value("hudBinocularDistance", m_fBinocularDistance);

	ser.EnumValue("scopeMode", m_eShowScope, ESCOPE_NONE, ESCOPE_LAST);

	if(ser.IsReading())
	{
		if(m_eShowScope == ESCOPE_SNIPER)
			ShowScope(0); //will rezoom
			
		SetBinocularsDistance(m_fBinocularDistance);
		if(m_bShowBinoculars)
			ShowBinoculars(true);
		if(m_eShowScope == CHUDScopes::ESCOPE_NONE)
			SetBinocularsZoomMode(m_iZoomLevel);
	}
}

//-----------------------------------------------------------------------------------------------------