/*************************************************************************
CXP_VIS 04: the helmet visor, three light screen effects.
Description and checks: Game\Mod\_staging\visual\04_visor\README.md
Log tag: [CXP_VIS]
*************************************************************************/
#ifndef __CXPVISOR_H__
#define __CXPVISOR_H__

#pragma once

struct IUIDraw;

// CGame::Init: registers cl_cxpVisorFringe, cl_cxpVisorVignette, cl_cxpVisorNVGrain
void CXPVisor_Init();

// CHUD::OnPostUpdate, every frame, before the HUD draws anything.
// nightVision: night vision is on. blocked: the view is not through the visor
// right now (menu, cutscene, scope, binoculars).
void CXPVisor_Update(IUIDraw *pUIDraw, bool nightVision, bool blocked);

#endif // __CXPVISOR_H__
