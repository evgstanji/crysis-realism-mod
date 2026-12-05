/*************************************************************************
CXP_VIS 04: the helmet visor, three light screen effects.
Description and checks: Game\Mod\_staging\visual\04_visor\README.md

Fringe   - the engine's own FilterChromaShift pass. The CXP heartbeat in
           CXP_SuitLogic.lua is the only writer of its parameter, because the
           engine averages several writers in one frame. So this code only
           tells Lua the floor to use: the global CXP_VISOR_FRINGE.
Vignette - one 2D quad with a small texture, under every layer of the HUD.
Noise    - the grain of the color grading pass, raised while night vision
           is on. No extra pass.

cl_cxpVisorFringe, cl_cxpVisorVignette, cl_cxpVisorNVGrain: strength, 0 = off.
They start at 0. Scripts/CXP_Visual.lua sets them (cxp_vis, key F11).
*************************************************************************/
#include "StdAfx.h"
#include "CXPVisor.h"
#include "Game.h"
#include "IUIDraw.h"
#include "IVehicleSystem.h"

namespace
{
	const char *const VIGNETTE_TEXTURE = "Libs/CXP/visor_vignette.dds";

	ICVar *s_pFringe = 0;
	ICVar *s_pVignette = 0;
	ICVar *s_pNVGrain = 0;

	float s_fringeSent = 0.0f;	// CXP_VISOR_FRINGE as Lua has it
	float s_grainSent = 0.0f;	// ColorGrading_GrainAmount_Offset as this code set it

	ITexture *s_pTexture = 0;
	bool s_textureTried = false;

	inline float NotNegative(float value)
	{
		return value > 0.0f ? value : 0.0f;
	}

	// This machine's player, alive, looking through his own helmet (also from a vehicle seat)
	bool IsVisorView()
	{
		IActor *pActor = g_pGame->GetIGameFramework()->GetClientActor();
		if (!pActor || pActor->GetHealth() <= 0 || pActor->IsThirdPerson())
			return false;

		if (IVehicle *pVehicle = pActor->GetLinkedVehicle())
		{
			if (IVehicleSeat *pSeat = pVehicle->GetSeatForPassenger(pActor->GetEntityId()))
			{
				IVehicleView *pView = pSeat->GetView(pSeat->GetCurrentView());
				if (pView && pView->IsThirdPerson())
					return false;
			}
		}
		return true;
	}

	// A texture that failed to load would be drawn as the engine's "missing texture"
	bool HaveTexture()
	{
		if (!s_textureTried)
		{
			s_textureTried = true;
			s_pTexture = gEnv->pRenderer->EF_LoadTexture(VIGNETTE_TEXTURE, FT_DONT_ANISO | FT_DONT_RELEASE | FT_DONT_STREAM, eTT_2D);
			if (s_pTexture && s_pTexture->IsTextureLoaded())
			{
				s_pTexture->SetClamp(true);
				CryLogAlways("[CXP_VIS] visor vignette: %s, %dx%d", VIGNETTE_TEXTURE, s_pTexture->GetWidth(), s_pTexture->GetHeight());
			}
			else
			{
				CryLogAlways("[CXP_VIS] visor vignette: %s did not load, the vignette stays off", VIGNETTE_TEXTURE);
				SAFE_RELEASE(s_pTexture);
			}
		}
		return s_pTexture != 0;
	}
}

void CXPVisor_Init()
{
	IConsole *pConsole = gEnv->pConsole;
	CryLogAlways("[CXP_VIS] visor init");
	s_pFringe = pConsole->RegisterFloat("cl_cxpVisorFringe", 0.0f, 0,
		"CXP visor: colored fringe towards the screen edges, 0 - off. The engine ignores values up to 0.005. Set by cxp_vis fringe");
	s_pVignette = pConsole->RegisterFloat("cl_cxpVisorVignette", 0.0f, 0,
		"CXP visor: darkening of the screen corners, 0 - off, 0.2 - 20% in the very corner. Set by cxp_vis vignette");
	s_pNVGrain = pConsole->RegisterFloat("cl_cxpVisorNVGrain", 0.0f, 0,
		"CXP visor: extra amplifier noise while night vision is on, 0 - off. Set by cxp_vis nvgrain");
}

void CXPVisor_Update(IUIDraw *pUIDraw, bool nightVision, bool blocked)
{
	if (!s_pFringe || !s_pVignette || !s_pNVGrain || !gEnv->pRenderer || !gEnv->p3DEngine)
		return;

	const bool visor = !blocked && IsVisorView();

	// 1. Fringe. Night vision is one color: nothing there to split into a fringe.
	const float fringe = (visor && !nightVision) ? NotNegative(s_pFringe->GetFVal()) : 0.0f;
	if (fringe != s_fringeSent && gEnv->pScriptSystem)
	{
		s_fringeSent = fringe;
		gEnv->pScriptSystem->SetGlobalValue("CXP_VISOR_FRINGE", fringe);
	}

	// 2. Amplifier noise. In a cutscene the parameter belongs to the view system.
	if (!blocked)
	{
		const float grain = nightVision ? NotNegative(s_pNVGrain->GetFVal()) : 0.0f;
		if (grain != s_grainSent)
		{
			s_grainSent = grain;
			gEnv->p3DEngine->SetPostEffectParam("ColorGrading_GrainAmount_Offset", grain);
		}
	}

	// 3. Vignette. Night vision darkens its edges by itself.
	const float strength = NotNegative(s_pVignette->GetFVal());
	if (!visor || nightVision || strength < 0.001f || !pUIDraw || !HaveTexture())
		return;

	pUIDraw->PreRender();
	gEnv->pRenderer->Draw2dImage(0.0f, 0.0f, 800.0f, 600.0f, s_pTexture->GetTextureID(),
		0.0f, 1.0f, 1.0f, 0.0f,	// tex coords
		0.0f,					// angle
		0.0f, 0.0f, 0.0f, strength < 1.0f ? strength : 1.0f);
	pUIDraw->PostRender();
}
