// -------------------------------------------------------------------------
// Crytek Source File.
// Copyright (C) Crytek GmbH, 2001-2008.
// -------------------------------------------------------------------------
#include "StdAfx.h"
#include "PlayerRotation.h"
#include "GameUtils.h"
#include "GameCVars.h"
#include "Item.h"
#include "Weapon.h"
#include "IronSight.h"
#include "CXPCoopRules.h"
#include "CoopAgent.h"

#define ENABLE_NAN_CHECK

#ifdef ENABLE_NAN_CHECK
#define CHECKQNAN_FLT(x) \
	assert(((*(unsigned*)&(x))&0xff000000) != 0xff000000u && (*(unsigned*)&(x) != 0x7fc00000))
#else
#define CHECKQNAN_FLT(x) (void*)0
#endif

#define CHECKQNAN_VEC(v) \
	CHECKQNAN_FLT(v.x); CHECKQNAN_FLT(v.y); CHECKQNAN_FLT(v.z)

#define CHECKQNAN_MAT33(v) \
	CHECKQNAN_VEC(v.GetColumn(0)); \
	CHECKQNAN_VEC(v.GetColumn(1)); \
	CHECKQNAN_VEC(v.GetColumn(2))

#define CHECKQNAN_QUAT(q) \
	CHECKQNAN_VEC(q.v); \
	CHECKQNAN_FLT(q.w)

//-----------------------------------------------------------------------------------------------
//-----------------------------------------------------------------------------------------------
CPlayerRotation::CPlayerRotation( const CPlayer& player, const SActorFrameMovementParams& movement, float m_frameTime ) : 
	m_frameTime(m_frameTime),
	m_params(player.m_params),
	m_stats(player.m_stats),
	m_viewQuat(player.m_viewQuat),
	m_baseQuat(player.m_baseQuat),
	m_viewQuatFinal(player.m_viewQuatFinal),
	m_baseQuatLinked(player.m_linkStats.baseQuatLinked),
	m_viewQuatLinked(player.m_linkStats.viewQuatLinked),
	m_player(player),
	m_viewRoll(player.m_viewRoll),
	m_upVector(player.m_upVector),
	m_viewAnglesOffset(player.m_viewAnglesOffset),
	m_leanAmount(player.m_stats.leanAmount),
	m_actions(player.m_actions),	  
	m_absRoll(0.0f),
	m_angularImpulseTime(m_stats.angularImpulseTime),
	m_angularImpulse(m_stats.angularImpulse),
	m_angularImpulseDelta(m_stats.angularImpulse),
	m_angularVel(m_stats.angularVel),
	m_desiredLeanAmount(movement.desiredLean)
{
	m_deltaAngles = movement.deltaAngles;
	CHECKQNAN_FLT(m_deltaAngles);
	m_cxpFreeAim = player.m_cxpFreeAim;
	m_cxpFreeAimTarget = player.m_cxpFreeAimTarget;
	m_cxpFreeAimVel = player.m_cxpFreeAimVel;
	m_cxpFreeAimWeaponId = player.m_cxpFreeAimWeaponId;
	m_cxpFreeAimCamPending = player.m_cxpFreeAimCamPending;
	m_cxpRecoilHands = player.m_cxpRecoilHands;	// CXP_IMM W08
	m_cxpRecoilShare = player.m_cxpRecoilShare;
	m_cxpRecoilLimit = player.m_cxpRecoilLimit;
}

//------------------------------------------------------------------------
// CXP: свободный прицел (проба, одиночная игра, cl_cxpFreeAim). Без прицела мышь показывает, куда
// вести оружие (m_cxpFreeAimTarget). Внутри "мёртвой зоны" (cl_cxpFreeAimYaw / cl_cxpFreeAimPitch,
// градусы) камера берёт малую долю движения мыши (cl_cxpFreeAimZoneCamera) и всё большую к краю, у
// самого края - всё движение; обратно к центру - снова малую долю. Камера движется только вместе с
// мышью: без инерции и без доезда (инерция камеры за краем пользователю неудобна - убрана).
// Само оружие (m_cxpFreeAim) догоняет мышь с весом рук и ствола (cl_cxpFreeAimWeaponInertia,
// секунды; CXP_Loadout.lua ставит по весу ствола): плавный разгон и торможение без перелёта, за зону
// не уходит. Оружие рисуется с этим поворотом (CPlayer::PostUpdateView), и пули летят туда же
// (CPlayerMovementController).
// В прицеле (мушка, коллиматор, штурмовой прицел) прицел подтягивается под глаз, а не глаз к прицелу:
// камера идёт за мышью один к одному (обычная чувствительность прицела), а мушка при повороте
// отстаёт и догоняет центр примерно за cl_cxpFreeAimZoomInertia секунд (CXP_Loadout.lua ставит это
// время по весу ствола), отставая не дальше cl_cxpFreeAimZoomLag градусов. При входе в прицел и
// выходе, в снайперском прицеле и у LAW (их рамка нарисована поверх экрана) оружие плавно
// поднимается к центру взгляда (cl_cxpFreeAimCenterSpeed), камера при этом не поворачивается.
// Отдача и принудительный взгляд (кат-сцены) - по-прежнему камере: они добавляются к повороту позже.
namespace
{
	// Насколько оружие ещё отстаёт после кадра. lag - насколько оно отстаёт до кадра (вместе с
	// поворотом камеры за этот кадр). Оружие догоняет со скоростью (e / inertia) / (1 - e / band):
	// вдали от стенки band - как e / inertia, у стенки всё быстрее, так что дальше стенки оружие не
	// отстаёт, и упора нет. Считается сразу для конца кадра (квадратное уравнение) - не разносит ни
	// при каком времени кадра.
	float CXP_FreeAimExcess(float lag, float band, float inertia, float frameTime)
	{
		if (lag <= 0.0f || band <= 0.0f || inertia <= 0.0f)
			return 0.0f;	// без инерции оружие сразу на месте
		const float k = frameTime / inertia;
		const float p = lag + band * (1.0f + k);
		const float d = max(0.0f, p * p - 4.0f * lag * band);
		return 2.0f * lag * band / (p + cry_sqrtf(d));
	}

	// Оружие плавно поднимается к центру взгляда: за кадр проходит долю k оставшегося пути.
	// Камера при этом не поворачивается - прицел идёт под глаз, а не глаз к прицелу.
	void CXP_FreeAimCenterAxis(float &offset, float k)
	{
		offset -= offset * k;
	}

	// Сглаживание рывков (cl_cxpFreeAimSmooth, секунды), одна ось: поворот камеры доходит до оружия не
	// сразу, а плавно. Мелкие рывки мыши при медленном ведении оружие повторяет вместе с камерой, как
	// приклеенное, и на экране не дёргается; отставать от поворота (вес) оно начинает только при плавном
	// повороте - при ровном повороте отставание то же, что без сглаживания. Возвращает, какую часть
	// поворота камеры отдать оружию в этом кадре; остаток копится в pending и доходит позже - ничего не
	// теряется.
	float CXP_FreeAimSmoothCamera(float &pending, float delta, float smooth, float frameTime)
	{
		pending += delta;
		if (smooth <= 0.0f)
		{
			const float all = pending;
			pending = 0.0f;
			return all;
		}
		const float part = pending * (1.0f - expf(-max(0.0f, frameTime) / smooth));
		pending -= part;
		return part;
	}

	// В прицеле, одна ось. Камера (глаз) уже повернулась на delta вместе с мышью; оружие в мире
	// осталось на месте, то есть относительно глаза отстало (поворот камеры доходит до оружия
	// сглаженно, см. CXP_FreeAimSmoothCamera). Дальше оно подтягивается под глаз: догоняет примерно за
	// inertia секунд и отстаёт не дальше band.
	void CXP_FreeAimZoomAxis(float &offset, float &pending, float delta, float band, float inertia,
		float smooth, float frameTime)
	{
		const float behind = offset - CXP_FreeAimSmoothCamera(pending, delta, smooth, frameTime);
		const float lag = CXP_FreeAimExcess(fabsf(behind), band, inertia, frameTime);
		offset = (behind > 0.0f) ? lag : -lag;
	}

	// Вес рук и ствола, одна ось. lag - насколько мышь впереди оружия, vel - скорость оружия.
	// Оружие догоняет мышь с плавным разгоном и торможением и без перелёта: критически затухающая
	// пружина, time - примерное время догона (чем тяжелее ствол, тем больше). Устойчивая схема SmoothCD
	// (Game Programming Gems 4) - не разносит ни при каком времени кадра. Возвращает, на сколько
	// повернулось оружие за кадр.
	float CXP_FreeAimWeight(float lag, float &vel, float time, float frameTime)
	{
		if (time <= 0.0f)
		{
			vel = 0.0f;
			return lag;	// без веса оружие сразу там, куда показала мышь
		}
		if (frameTime <= 0.0f)
			return 0.0f;
		const float omega = 2.0f / time;
		const float x = omega * frameTime;
		const float e = 1.0f / (1.0f + x + 0.48f * x * x + 0.235f * x * x * x);
		const float change = -lag;	// где оружие относительно того места, куда показала мышь
		const float temp = (vel + omega * change) * frameTime;
		vel = (vel - omega * temp) * e;
		return (change + temp) * e - change;
	}

	// Мягкая зона люфта, одна ось. target - куда показала мышь относительно камеры, delta - движение
	// мыши за кадр; на выходе delta - на сколько повернуть камеру.
	// К краю: камера берёт долю движения мыши share + (1 - share) * u^2, где u = target / zone - в центре
	// зоны малую долю share, у края почти всё. Мышь подходит к краю, но не переходит его, и камера
	// разгоняется плавно, без рывка. Это уравнение du/dмыши = (1 - share)(1 - u^2), его точное решение -
	// u = tanh(atanh(u) + (1 - share) * мышь / zone): не зависит ни от частоты кадров, ни от скорости мыши.
	// К центру: камера берёт постоянную малую долю share, и оружие свободно идёт обратно через зону
	// (иначе после поворота оно «прилипало» бы к краю).
	void CXP_FreeAimSoftZone(float &target, float &delta, float zone, float share)
	{
		const float start = target;
		if (zone <= 0.0f)
		{
			target = 0.0f;	// зоны нет - камера берёт всё
			delta -= (target - start);
			return;
		}
		const float free = 1.0f - clamp(share, 0.0f, 0.99f);	// доля, которая в центре зоны идёт в оружие
		const float edge = 0.999999f;
		float u = clamp(target / zone, -edge, edge);
		float m = delta / zone;	// движение мыши в долях зоны
		if (u * m < 0.0f)
		{
			// к центру - постоянная доля, пока не дошли до центра; остаток движения - дальше от центра
			const float du = free * m;
			if (fabsf(du) <= fabsf(u))
			{
				u += du;
				m = 0.0f;
			}
			else
			{
				m += u / free;
				u = 0.0f;
			}
		}
		if (m != 0.0f)
		{
			const float a = 0.5f * logf((1.0f + u) / (1.0f - u));	// atanh(u)
			u = clamp(tanhf(a + free * m), -edge, edge);
		}
		target = u * zone;
		delta -= (target - start);	// всё, что не ушло в оружие, - камере
	}

	// Без прицела, одна ось. target - куда показала мышь, offset - куда смотрит оружие (оба
	// относительно камеры), vel - скорость оружия, delta - движение мыши за кадр; на выходе delta -
	// на сколько повернуть камеру.
	// Зону и камеру ведёт мышь (CXP_FreeAimSoftZone): камера идёт малой долей в центре зоны и всё
	// большей к краю. Само оружие догоняет target с весом рук и ствола, поэтому тяжесть чувствуется в
	// руках, а поворот камеры не запаздывает.
	void CXP_FreeAimHipAxis(float &target, float &offset, float &vel, float &pending, float &delta, float zone,
		float share, float handsTime, float smooth, float frameTime)
	{
		CXP_FreeAimSoftZone(target, delta, zone, share);
		// камера повернулась - оружие относительно неё сдвинулось назад (сглаженно: мелкие рывки камеры
		// оружие повторяет вместе с ней)
		offset -= CXP_FreeAimSmoothCamera(pending, delta, smooth, frameTime);
		offset += CXP_FreeAimWeight(target - offset, vel, handsTime, frameTime);
		// оружие не уходит за зону: при быстром повороте отстающее оружие тянется камерой за её край
		offset = clamp(offset, -zone, zone);
	}

	// Журнал для проверки (cl_cxpFreeAimDebug 1): смена режима с текущими настройками; время по весу
	// ствола (его пишет CXP_Loadout.lua) при каждой смене ствола или времени - с режимом костюма; итог
	// каждого движения: без прицела - насколько оружие отставало от мыши (вес рук), в прицеле -
	// насколько мушка забегала вперёд камеры. Вызывается только для своего игрока (в коопе - игрока этого
	// компьютера), поэтому хватает статических переменных.
	// mode: 0 - выключен, 1 - без прицела, 2 - в прицеле, 3 - к центру (вход в прицел и выход, оптика).
	void CXP_FreeAimDebugLog(int mode, const char *weapon, const char *suit, float handsTime, float zoomTime,
		const Ang3 &offset, const Ang3 &target, float zoneYaw, float zonePitch, float inertia, float band)
	{
		static int s_mode = -1;
		static float s_maxYaw = 0.0f;
		static float s_maxPitch = 0.0f;
		static float s_handsTime = -1.0f;
		static float s_zoomTime = -1.0f;
		static string s_weapon;

		if (mode != 0 && (handsTime != s_handsTime || zoomTime != s_zoomTime || s_weapon != weapon))
		{
			s_handsTime = handsTime;
			s_zoomTime = zoomTime;
			s_weapon = weapon;
			CryLogAlways("[CXP] free aim: %s, suit %s - hands %.2f s, sights %.2f s", weapon, suit, handsTime, zoomTime);
		}

		if (mode != s_mode)
		{
			s_mode = mode;
			s_maxYaw = s_maxPitch = 0.0f;
			if (mode == 1)
				CryLogAlways("[CXP] free aim: hip (%s), dead zone %.1f/%.1f deg, camera in the zone %.2f",
					weapon, RAD2DEG(zoneYaw), RAD2DEG(zonePitch), inertia);
			else if (mode == 2)
				CryLogAlways("[CXP] free aim: sights (%s), sight comes back under the eye in %.2f s, lags up to %.1f deg",
					weapon, inertia, RAD2DEG(band));
			else if (mode == 3)
				CryLogAlways("[CXP] free aim: raising the weapon to the eye (%s)", weapon);
			else
				CryLogAlways("[CXP] free aim: off");
			return;
		}
		if (mode != 1 && mode != 2)
			return;

		// без прицела - насколько оружие отстаёт от мыши; в прицеле - насколько мушка отстаёт от центра взгляда
		const float yaw = (mode == 1) ? fabsf(target.z - offset.z) : fabsf(offset.z);
		const float pitch = (mode == 1) ? fabsf(target.x - offset.x) : fabsf(offset.x);
		s_maxYaw = max(s_maxYaw, yaw);
		s_maxPitch = max(s_maxPitch, pitch);

		// оружие почти догнало мышь (в прицеле - мушка почти под глазом): итог движения
		const float peak = max(s_maxYaw, s_maxPitch);
		if (peak > DEG2RAD(0.2f) && max(yaw, pitch) < peak * 0.1f)
		{
			if (mode == 2)
				CryLogAlways("[CXP] free aim: sight lagged behind the eye by up to %.1f deg left/right, %.1f deg up/down",
					RAD2DEG(s_maxYaw), RAD2DEG(s_maxPitch));
			else
				CryLogAlways("[CXP] free aim: weapon lagged behind the mouse by up to %.1f deg left/right, %.1f deg up/down",
					RAD2DEG(s_maxYaw), RAD2DEG(s_maxPitch));
			s_maxYaw = s_maxPitch = 0.0f;
		}
	}
}

void CPlayerRotation::ProcessCXPFreeAim()
{
	// CXP coop: в одиночной игре и в кооп-кампании (не в настоящем мультиплеере) - только у игрока ЭТОГО
	// компьютера (IsClient: у чужих игроков и солдат ИИ на хосте его нет) и не у бота-напарника
	// (CoopAgent: его взгляд ведёт программа, свободный прицел сбил бы ему стрельбу).
	bool active = g_pGameCVars->cl_cxpFreeAim != 0 && !CXP_UseMPSuitRules() && !CoopAgent::IsCompanion()
		&& m_player.IsClient() && !m_player.IsThirdPerson();
	bool center = false;
	bool zoomed = false;
	bool zooming = false;
	bool snap = false;	// оружие сразу по центру взгляда, без доводки (оптика, ствол без отставания в прицеле)
	const char *weaponName = "";
	if (active)
	{
		// кат-сцена, техника или станковое оружие, смерть, невесомость, падение - оружие по центру
		if (m_player.m_stats.forceLookVector.len2() > 0.001f || m_player.m_linkStats.linkID || m_stats.mountedWeaponID
			|| m_player.GetHealth() <= 0 || (m_stats.inAir && m_stats.inZeroG) || m_stats.inFreefall.Value() != 0)
			active = false;
		else
		{
			IItem *pItem = m_player.GetCurrentItem();
			IWeapon *pWeapon = pItem ? pItem->GetIWeapon() : 0;
			if (pItem)
				weaponName = pItem->GetEntity()->GetClass()->GetName();

			// в руках другой ствол - он достаётся по центру взгляда, а не туда, куда смотрел прежний;
			// камера не двигается, сброс прячется за анимацией доставания
			const EntityId weaponId = pItem ? pItem->GetEntityId() : 0;
			if (weaponId != m_cxpFreeAimWeaponId)
			{
				m_cxpFreeAimWeaponId = weaponId;
				m_cxpFreeAim.Set(0,0,0);
				m_cxpFreeAimTarget.Set(0,0,0);
				m_cxpFreeAimVel.Set(0,0,0);
				m_cxpFreeAimCamPending.Set(0,0,0);
				if (g_pGameCVars->cl_cxpFreeAimDebug)
					CryLogAlways("[CXP] free aim: new weapon in hand (%s) - pointing at the centre", weaponName);
			}

			if (!pWeapon)
				active = false;
			else if (pWeapon->IsZooming() || pWeapon->IsZoomed())
			{
				// снайперский прицел и LAW: рамка нарисована поверх экрана и не двигается - мушка по центру.
				// Другие режимы прицела - только CIronSight (WeaponSystem.cpp), CScope - его наследник.
				CWeapon *pCWeapon = static_cast<CWeapon *>(pWeapon);
				CIronSight *pZoom = static_cast<CIronSight *>(pCWeapon->GetZoomMode(pCWeapon->GetCurrentZoomMode()));
				// Оптика с рамкой (снайперский прицел, Гаусс, LAW) и ствол без отставания в прицеле
				// (cl_cxpFreeAimZoomLag 0 - снайперка): оружие встаёт по центру сразу, а не доводкой. Раньше пуля,
				// выпущенная сразу после входа в оптику, летела с остатком люфта (20.11.2026, кооп: «в снайперском
				// прицеле всё летит криво»).
				if (!pZoom || pZoom->IsScope() || g_pGameCVars->cl_cxpFreeAimZoomLag <= 0.0f)
					snap = true;
				if (pWeapon->IsZooming())
				{
					center = true;	// вход в прицел и выход из него
					zooming = true;
				}
				else if (!pZoom || pZoom->IsScope() || g_pGameCVars->cl_cxpFreeAimZoomInertia <= 0.0f)
					center = true;
				else
					zoomed = true;
			}
		}
	}

	int mode = 0;	// для журнала: 0 - выключен, 1 - без прицела, 2 - в прицеле, 3 - к центру
	float zoneYaw = 0.0f, zonePitch = 0.0f, lead = 0.0f, inertia = 0.0f;
	const float handsTime = max(0.0f, g_pGameCVars->cl_cxpFreeAimWeaponInertia);
	const float smooth = max(0.0f, g_pGameCVars->cl_cxpFreeAimSmooth);
	if (!active)
		m_cxpFreeAim.Set(0,0,0);
	else
	{
		// в прицеле мушка отстаёт от центра взгляда не дальше lead; с увеличением угол меньше, на экране -
		// столько же
		if (zoomed)
		{
			lead = DEG2RAD(max(0.0f, g_pGameCVars->cl_cxpFreeAimZoomLag)) * m_params.viewFoVScale;
			// только что вошли в прицел, а оружие ещё не поднялось под глаз - сначала поднять
			if (fabsf(m_cxpFreeAim.z) > lead || fabsf(m_cxpFreeAim.x) > lead)
				center = true;
		}

		if (center)
		{
			// оружие поднимается к центру взгляда, камера идёт за мышью как обычно; у оптики и ствола без
			// отставания в прицеле - сразу (snap)
			mode = 3;
			const float k = snap ? 1.0f : min(1.0f, g_pGameCVars->cl_cxpFreeAimCenterSpeed * m_frameTime);
			CXP_FreeAimCenterAxis(m_cxpFreeAim.z, k);
			CXP_FreeAimCenterAxis(m_cxpFreeAim.x, k);
		}
		else if (zoomed)
		{
			// в прицеле глаз идёт за мышью один к одному, мушка подтягивается под глаз с весом ствола
			mode = 2;
			inertia = g_pGameCVars->cl_cxpFreeAimZoomInertia;
			CXP_FreeAimZoomAxis(m_cxpFreeAim.z, m_cxpFreeAimCamPending.z, m_deltaAngles.z, lead, inertia, smooth, m_frameTime);
			CXP_FreeAimZoomAxis(m_cxpFreeAim.x, m_cxpFreeAimCamPending.x, m_deltaAngles.x, lead, inertia, smooth, m_frameTime);
		}
		else
		{
			// без прицела: зону и камеру ведёт мышь, оружие догоняет мышь с весом рук и ствола
			mode = 1;
			zoneYaw = DEG2RAD(max(0.0f, g_pGameCVars->cl_cxpFreeAimYaw));
			zonePitch = DEG2RAD(max(0.0f, g_pGameCVars->cl_cxpFreeAimPitch));
			const float share = clamp(g_pGameCVars->cl_cxpFreeAimZoneCamera, 0.0f, 0.99f);	// ход камеры в центре зоны
			inertia = share;	// для журнала
			CXP_FreeAimHipAxis(m_cxpFreeAimTarget.z, m_cxpFreeAim.z, m_cxpFreeAimVel.z, m_cxpFreeAimCamPending.z,
				m_deltaAngles.z, zoneYaw, share, handsTime, smooth, m_frameTime);
			CXP_FreeAimHipAxis(m_cxpFreeAimTarget.x, m_cxpFreeAim.x, m_cxpFreeAimVel.x, m_cxpFreeAimCamPending.x,
				m_deltaAngles.x, zonePitch, share, handsTime, smooth, m_frameTime);
		}
		m_cxpFreeAim.y = 0.0f;
	}

	// вне режима без прицела мышь и оружие совпадают: веса нет (в прицеле вес - в инерции камеры за
	// мушкой, у оптики с рамкой его нет), при возврате без прицела оружие начнёт с того места, где оно есть
	if (mode != 1)
	{
		m_cxpFreeAimTarget = m_cxpFreeAim;
		m_cxpFreeAimVel.Set(0,0,0);
	}
	// сглаживание рывков копит поворот камеры только без прицела и в прицеле; при подъёме оружия к
	// глазу и без свободного прицела оружие и так идёт вместе с камерой
	if (mode != 1 && mode != 2)
		m_cxpFreeAimCamPending.Set(0,0,0);
	m_cxpFreeAimTarget.y = 0.0f;
	m_cxpFreeAimCamPending.y = 0.0f;

	// только свой игрок: CPlayerRotation считается и для всех солдат ИИ
	if (g_pGameCVars->cl_cxpFreeAimDebug && m_player.IsClient())
	{
		const char *suit = "-";
		if (CNanoSuit *pSuit = m_player.GetNanoSuit())
		{
			switch (pSuit->GetMode())
			{
			case NANOMODE_SPEED:		suit = "speed"; break;
			case NANOMODE_STRENGTH:	suit = "strength"; break;
			case NANOMODE_CLOAK:		suit = "cloak"; break;
			case NANOMODE_DEFENSE:	suit = "armor"; break;
			default: break;
			}
		}
		CXP_FreeAimDebugLog(mode, weaponName, suit, handsTime, g_pGameCVars->cl_cxpFreeAimZoomInertia,
			m_cxpFreeAim, m_cxpFreeAimTarget, zoneYaw, zonePitch, inertia, lead);
	}
}

//------------------------------------------------------------------------
// CXP_IMM W08 (21.11.2026): the recoil goes into the hands. The total angle stays the one CSingle::UpdateRecoil writes to
// m_viewAnglesOffset, so the balance and the path of the bullets do not change; it is only divided. A small kick is mostly the
// weapon moving in the view and the camera takes the rest. The weapon can go only cl_cxpRecoilHandsLimit from the centre: past
// that all further climb goes to the camera, otherwise a long burst would carry the barrel out of the view. The division is
// smooth (tanh), without a step. Scopes and LAW keep all of it in the camera: their frame is drawn over the screen. The free aim
// code is not touched: its turn and this one simply add up. Returns the part of the recoil for the camera.
Ang3 CPlayerRotation::ProcessCXPRecoilHands()
{
	const Ang3 total(m_player.m_viewAnglesOffset);

	float share = 0.0f, limit = 0.0f;
	const char *mode = "camera only";
	if (g_pGameCVars->cl_cxpRecoilHands != 0 && g_pGameCVars->cl_cxpFreeAim != 0 && !gEnv->bMultiplayer
		&& m_player.IsClient() && !m_player.IsThirdPerson()
		&& m_player.m_stats.forceLookVector.len2() <= 0.001f && !m_player.m_linkStats.linkID && !m_stats.mountedWeaponID
		&& m_player.GetHealth() > 0 && !(m_stats.inAir && m_stats.inZeroG) && m_stats.inFreefall.Value() == 0)
	{
		IItem *pItem = m_player.GetCurrentItem();
		IWeapon *pWeapon = pItem ? pItem->GetIWeapon() : 0;
		if (pWeapon)
		{
			if (pWeapon->IsZooming() || pWeapon->IsZoomed())
			{
				CWeapon *pCWeapon = static_cast<CWeapon *>(pWeapon);
				CIronSight *pZoom = static_cast<CIronSight *>(pCWeapon->GetZoomMode(pCWeapon->GetCurrentZoomMode()));
				if (pZoom && !pZoom->IsScope() && g_pGameCVars->cl_cxpFreeAimZoomLag > 0.0f)
				{
					share = clamp(g_pGameCVars->cl_cxpRecoilHandsShareZoom, 0.0f, 1.0f);
					// with the magnification the same angle is bigger on the screen
					limit = DEG2RAD(max(0.0f, g_pGameCVars->cl_cxpRecoilHandsLimitZoom)) * max(0.1f, m_params.viewFoVScale);
					mode = "sights";
				}
			}
			else
			{
				share = clamp(g_pGameCVars->cl_cxpRecoilHandsShare, 0.0f, 1.0f);
				limit = DEG2RAD(max(0.0f, g_pGameCVars->cl_cxpRecoilHandsLimit));
				mode = "no sights";
			}
		}
	}

	// entering or leaving the sights in the middle of a burst moves the weight between the hands and the camera smoothly
	const float k = min(1.0f, m_frameTime * 12.0f);
	m_cxpRecoilShare += (share - m_cxpRecoilShare) * k;
	m_cxpRecoilLimit += (limit - m_cxpRecoilLimit) * k;

	Ang3 hands(0.0f, 0.0f, 0.0f);
	float handsLen = 0.0f;
	const float len = cry_sqrtf(total.x * total.x + total.z * total.z);
	if (len > 0.00001f && m_cxpRecoilShare > 0.001f && m_cxpRecoilLimit > 0.0001f)
	{
		handsLen = m_cxpRecoilLimit * (float)tanh(m_cxpRecoilShare * len / m_cxpRecoilLimit);
		hands.x = total.x * handsLen / len;
		hands.z = total.z * handsLen / len;
	}
	m_cxpRecoilHands = hands;

	// one line per burst in the log, not more often than every 3 seconds
	if (m_player.IsClient() && g_pGameCVars->cl_cxpRecoilHands != 0)
	{
		static float s_peak = 0.0f, s_peakHands = 0.0f, s_lastLog = -100.0f;
		if (len > s_peak)
		{
			s_peak = len;
			s_peakHands = handsLen;
		}
		else if (len <= 0.00001f && s_peak > 0.0f)
		{
			const float now = gEnv->pTimer->GetCurrTime();
			if (now - s_lastLog >= 3.0f)
			{
				s_lastLog = now;
				CryLogAlways("[CXP_IMM] W08 recoil peak %.1f deg = hands %.1f + camera %.1f (%s)",
					RAD2DEG(s_peak), RAD2DEG(s_peakHands), RAD2DEG(s_peak - s_peakHands), mode);
			}
			s_peak = 0.0f;
			s_peakHands = 0.0f;
		}
	}

	return Ang3(total.x - hands.x, total.y, total.z - hands.z);
}

void CPlayerRotation::Process()
{
	//FUNCTION_PROFILER(GetISystem(), PROFILE_GAME);

	ProcessCXPFreeAim();

	//
	float forceLookLen2(m_player.m_stats.forceLookVector.len2());
	if (forceLookLen2>0.001f)
	{
		float forceLookLen(cry_sqrtf(forceLookLen2));
		Vec3 forceLook(m_player.m_stats.forceLookVector);
		forceLook *= 1.0f/forceLookLen;
		forceLook = m_player.m_viewQuatFinal.GetInverted() * forceLook;

		float smoothSpeed(6.6f * forceLookLen);
		m_deltaAngles.x += asin(forceLook.z) * min(1.0f,m_frameTime*smoothSpeed);
		m_deltaAngles.z += cry_atan2f(-forceLook.x,forceLook.y) * min(1.0f,m_frameTime*smoothSpeed);

		CHECKQNAN_VEC(m_deltaAngles);
	}

	ProcessAngularImpulses();

	ProcessLean();
	
	if (m_stats.inAir && m_stats.inZeroG)
		ProcessFlyingZeroG();
	else if (m_stats.inFreefall.Value()==1)
		ProcessFreeFall();
	else if (m_stats.inFreefall.Value()==2)
		ProcessParachute();
	else
	{
		ProcessNormalRoll();
		ClampAngles();
		ProcessNormal();
	}

	//CHECKQNAN_MAT33(m_viewMtx);

	//update freelook when linked to an entity
	SLinkStats *pLinkStats = &m_player.m_linkStats;
	if (pLinkStats->linkID)
	{
		IEntity *pLinked = pLinkStats->GetLinked();
		if (pLinked)
		{
			//at this point m_baseQuat and m_viewQuat contain the previous frame rotation, I'm using them to calculate the delta rotation.
			m_baseQuatLinked *= m_player.m_baseQuat.GetInverted() * m_baseQuat;
			m_viewQuatLinked *= m_player.m_viewQuat.GetInverted() * m_viewQuat;

			m_baseQuat = pLinked->GetRotation() * m_baseQuatLinked;
			m_viewQuat = pLinked->GetRotation() * m_viewQuatLinked;
		}
	}
	//

	// CXP_IMM W08: the camera turns only by its part of the recoil, the weapon takes the rest
	m_viewQuatFinal = m_viewQuat * Quat::CreateRotationXYZ(ProcessCXPRecoilHands());
}

void CPlayerRotation::Commit( CPlayer& player )
{
	player.m_cxpFreeAim = m_cxpFreeAim;	// CXP: свободный прицел
	player.m_cxpFreeAimTarget = m_cxpFreeAimTarget;
	player.m_cxpFreeAimVel = m_cxpFreeAimVel;
	player.m_cxpFreeAimWeaponId = m_cxpFreeAimWeaponId;
	player.m_cxpFreeAimCamPending = m_cxpFreeAimCamPending;
	player.m_cxpRecoilHands = m_cxpRecoilHands;	// CXP_IMM W08
	player.m_cxpRecoilShare = m_cxpRecoilShare;
	player.m_cxpRecoilLimit = m_cxpRecoilLimit;
	player.m_baseQuat = m_baseQuat.GetNormalized();
	player.m_viewQuat = m_viewQuat.GetNormalized();

	CHECKQNAN_QUAT(m_baseQuat);
	CHECKQNAN_QUAT(m_viewQuat);
	if (!player.IsTimeDemo())
	{
		//CHECKQNAN_MAT33(m_baseMtx);
		//CHECKQNAN_MAT33(m_viewMtx);
		player.m_viewQuatFinal = m_viewQuatFinal.GetNormalized();
	}

	player.m_linkStats.baseQuatLinked = m_baseQuatLinked.GetNormalized();
	player.m_linkStats.viewQuatLinked = m_viewQuatLinked.GetNormalized();
	
	player.m_viewRoll = m_viewRoll;
	player.m_upVector = m_upVector;
	player.m_viewAnglesOffset = m_viewAnglesOffset;
	player.m_stats.leanAmount = m_leanAmount;	
	player.m_stats.angularImpulseTime = m_angularImpulseTime;
	player.m_stats.angularImpulse = m_angularImpulse;
	player.m_stats.angularVel = m_angularVel;

	player.m_stats.forceLookVector.zero();

	if (m_absRoll > 0.01f)
		player.CreateScriptEvent("thrusters",m_absRoll);
}

void CPlayerRotation::GetStanceAngleLimits(float & minAngle,float & maxAngle)
{
	EStance stance = m_player.GetStance();

	switch(stance)
	{
	default:
	case STANCE_CROUCH:
	case STANCE_STAND:
		minAngle = -80.0f;
		maxAngle = 80.0f;
		break;
	case STANCE_PRONE:
		minAngle = -35.0f;
		maxAngle = 45.0f;
		break;
	}

	//Limit camera rotation on ladders(to prevent clipping)
	if(m_player.m_stats.isOnLadder)
	{
		minAngle = -40.0f;
		maxAngle = 80.0f;
	}
	if(m_stats.grabbedHeavyEntity!=0)
	{
		minAngle = -35.0f;  //Limit angle to prevent clipping, throw objects at feet, etc...
	}

	// SNH: additional restriction based on weapon type if prone.
	if(m_player.GetStance() == STANCE_PRONE && g_pGameCVars->g_proneAimAngleRestrict_Enable != 0)
	{
		float dist = 0.0f;
		CItem* pItem = (CItem*)(m_player.GetCurrentItem());
		if(pItem)
			dist = pItem->GetParams().raise_distance;

		SMovementState movestate;
		m_player.m_pMovementController->GetMovementState(movestate);
	
		// try a cylinder intersection test
		IPhysicalEntity* pIgnore[2];
		pIgnore[0] = m_player.GetEntity()->GetPhysics();
		pIgnore[1] = pItem ? pItem->GetEntity()->GetPhysics() : NULL;

		primitives::cylinder cyl;
		cyl.r = 0.05f;
		cyl.axis = movestate.aimDirection;
		cyl.hh = dist;
		cyl.center = movestate.weaponPosition + movestate.aimDirection*cyl.hh;

		//gEnv->pRenderer->GetIRenderAuxGeom()->DrawCylinder(cyl.center, cyl.axis, cyl.r, cyl.hh, ColorF(0.4f,1.0f,0.6f, 0.2f));

		float n = 0.0f;
		geom_contact *contacts;
		intersection_params params;
		params.bStopAtFirstTri = false;
		params.bSweepTest = false;
		params.bNoBorder = true;
		params.bNoAreaContacts = true;
		n = gEnv->pPhysicalWorld->PrimitiveWorldIntersection(primitives::cylinder::type, &cyl, Vec3(0,0,2), 
			ent_static|ent_terrain, &contacts, 0,
			geom_colltype_player, &params, 0, 0, pIgnore, pIgnore[1]?2:1);
		int ret = (int)n;
		
		geom_contact *currentc = contacts;
		for (int i=0; i<ret; i++)
		{
			geom_contact *contact = currentc;
			if (contact && (fabs_tpl(contact->n.z)>0.2f))
			{
				Vec3 dir = contact->pt - movestate.weaponPosition;
				dir.NormalizeSafe();
				Vec3 horiz = dir;
				horiz.z = 0.0f;
				horiz.NormalizeSafe();
				float cosangle = dir.Dot(horiz);
				Limit(cosangle, -1.0f, 1.0f);
				float newMin = acos_tpl(cosangle);
				newMin = -newMin * 180.0f / gf_PI;
				//float col[] = {1,1,1,1};
				//gEnv->pRenderer->Draw2dLabel(100,100, 1.0f, col, false, "minangle: %.2f", newMin);
				//gEnv->pRenderer->GetIRenderAuxGeom()->DrawSphere(contact->pt, 0.03f, ColorF(1,0,0,1));
				minAngle = MAX(newMin, minAngle);
			}
			++currentc;
		}
	
		if (ret)
		{
			WriteLockCond lockColl(*params.plock, 0);
			lockColl.SetActive(1);
		}

	}

	minAngle *= gf_PI/180.0f;
	maxAngle *= gf_PI/180.0f;
}

void CPlayerRotation::ProcessFlyingZeroG()
{
	bool bEnableGyroVerticalFade = (g_pGameCVars->pl_zeroGEnableGyroFade > 0);
	bool bEnableGyroSpeedFade = (g_pGameCVars->pl_zeroGEnableGyroFade < 2);

	//thats necessary when passing from groundG to normalG
	m_baseQuat = m_viewQuat;
	//m_baseQuat = Quat::CreateSlerp(m_viewQuat,m_player.GetEntity()->GetRotation() * Quat::CreateRotationZ(gf_PI),0.5f);

	Ang3 desiredAngVel(m_deltaAngles.x,m_deltaAngles.y * 0.3f,m_deltaAngles.z);

	//view recoil in zeroG cause the player to rotate
	desiredAngVel.x += m_viewAnglesOffset.x * 0.1f;
	desiredAngVel.z += m_viewAnglesOffset.z * 0.1f;

	//so once used reset it.
	m_viewAnglesOffset.Set(0,0,0);

	//gyroscope: the gyroscope just apply the right roll speed to compensate the rotation, that way effects like
	//propulsion particles and such can be done easily just by using the angularVel
	float rotInertia(g_pGameCVars->pl_zeroGAimResponsiveness);

	if (m_player.GravityBootsOn() && m_stats.gBootsSpotNormal.len2()>0.01f)
	{
		Vec3 vRef(m_baseQuat.GetInverted() * m_stats.gBootsSpotNormal);
		Ang3 alignAngle(0,0,0);
		alignAngle.y = cry_atan2f(vRef.x, vRef.z);
		alignAngle.x = cry_atan2f(vRef.y, vRef.z);

		desiredAngVel.y += alignAngle.y * 0.05f;
		desiredAngVel.x -= alignAngle.x * 0.05f;
	}

	if (m_actions & ACTION_GYROSCOPE && desiredAngVel.y==0)
	{
		// we want to fade out the gyroscopic effect 
		Vec3 vRef(m_baseQuat.GetInverted() * m_stats.zeroGUp);
		Ang3 alignAngle(0,0,0);
		alignAngle.y = cry_atan2f(vRef.x,vRef.z);

		float gyroFade = 1.0f;
		if (bEnableGyroVerticalFade)
		{
			float gyroFadeAngleInner = g_pGameCVars->pl_zeroGGyroFadeAngleInner;
			float gyroFadeAngleOuter = g_pGameCVars->pl_zeroGGyroFadeAngleOuter;
			float gyroFadeAngleSpan = gyroFadeAngleOuter - gyroFadeAngleInner;
			float gyroFadeAngleSpanInv = 1.0f / gyroFadeAngleSpan;
			float viewVerticalAlignment = abs(m_viewQuat.GetFwdZ());
			float viewVerticalAngle = RAD2DEG(cry_asinf(viewVerticalAlignment));
			gyroFade = 1.0f - CLAMP((viewVerticalAngle - gyroFadeAngleInner) * gyroFadeAngleSpanInv, 0.0, 1.0f);
			gyroFade = cry_powf(gyroFade, g_pGameCVars->pl_zeroGGyroFadeExp);
		}

		float speedFade = 1.0f;
		if (bEnableGyroSpeedFade)
		{
			float speed = m_player.GetLastRequestedVelocity().GetLength();
			speedFade = 1.0f - std::min(1.0f, speed / 5.0f);
		}

		desiredAngVel.y += alignAngle.y * speedFade * gyroFade * m_frameTime * g_pGameCVars->pl_zeroGGyroStrength;

		//rotInertia = 3.0f;
	}

	m_absRoll = fabs(desiredAngVel.y);

	Interpolate(m_angularVel,desiredAngVel,rotInertia,m_frameTime);
	Ang3 finalAngle(m_angularVel + m_angularImpulseDelta);

	m_baseQuat *= Quat::CreateRotationZ(finalAngle.z) * Quat::CreateRotationX(finalAngle.x) * Quat::CreateRotationY(finalAngle.y);
	m_baseQuat.Normalize();

	/*IEntity *pEnt = m_player.GetEntity();
	Vec3 offsetToCenter(Vec3(0,0,m_player.GetStanceInfo(m_player.GetStance())->heightCollider));
	Vec3 finalPos(pEnt->GetWorldTM() * offsetToCenter);
	Quat newBaseQuat(m_baseQuat * Quat::CreateRotationZ(finalAngle.z) * Quat::CreateRotationX(finalAngle.x) * Quat::CreateRotationY(finalAngle.y));
	Vec3 newPos(pEnt->GetWorldPos() + m_baseQuat * offsetToCenter);
	pEnt->SetPos(pEnt->GetWorldPos() + (finalPos - newPos),ENTITY_XFORM_USER);*/
	
	//CHECKQNAN_MAT33(m_baseMtx);

	m_viewQuat = m_baseQuat;
	m_viewRoll = 0;
	m_upVector = m_baseQuat.GetColumn2();
}

void CPlayerRotation::ProcessFreeFall()
{
	//thats necessary when passing from groundG to normalG
	//m_baseQuat = m_viewQuat;
	
	Ang3 desiredAngVel(m_deltaAngles.x,m_deltaAngles.y*0.5f/*+m_deltaAngles.z*0.5f*/,m_deltaAngles.z);

	float rotInertia(5.5f);

	//align to gravity vector
	Vec3 vRef(m_viewQuat.GetInverted() * Vec3(0,0,1));
	float alignAngleY = cry_atan2f(vRef.x,vRef.z);

	desiredAngVel.y += alignAngleY * 0.05f;

	Interpolate(m_angularVel,desiredAngVel,rotInertia,m_frameTime);
	Ang3 finalAngle(m_angularVel + m_angularImpulseDelta);

	//limit Z angle
	float viewPitch(GetLocalPitch());
	float zLimit(-1.3f);
	if (viewPitch + finalAngle.x < zLimit)
		finalAngle.x = zLimit - viewPitch;

	m_viewQuat *= Quat::CreateRotationZ(finalAngle.z) * Quat::CreateRotationX(finalAngle.x) * Quat::CreateRotationY(finalAngle.y);
	m_viewQuat.Normalize();

	Vec3 up(Vec3(0,0,1));
	Vec3 right(m_viewQuat.GetColumn0());
	Vec3 forward((up % right).GetNormalized());
	m_baseQuat = Quat(Matrix33::CreateFromVectors(forward % up,forward,up));

	//m_viewQuat = m_baseQuat;
	m_viewRoll = 0;
	m_upVector = m_baseQuat.GetColumn2();
}

void CPlayerRotation::ProcessParachute()
{
	//thats necessary when passing from groundG to normalG
	//m_baseQuat = m_viewQuat;
	
	Ang3 desiredAngVel(m_deltaAngles.x,m_deltaAngles.y*0.5f-m_deltaAngles.z*1.0f,m_deltaAngles.z);

	float rotInertia(7.7f);

	//align to gravity vector
	Vec3 vRef(m_viewQuat.GetInverted() * Vec3(0,0,1));
	float alignAngleY = cry_atan2f(vRef.x,vRef.z);

	desiredAngVel.y += alignAngleY * 0.05f;

	Interpolate(m_angularVel,desiredAngVel,rotInertia,m_frameTime);
	Ang3 finalAngle(m_angularVel + m_angularImpulseDelta);

	//limit Z angle
	float viewPitch(GetLocalPitch());
	float zLimit(-1.3f);
	if (viewPitch + finalAngle.x < zLimit)
		finalAngle.x = zLimit - viewPitch;

	m_viewQuat *= Quat::CreateRotationZ(finalAngle.z) * Quat::CreateRotationX(finalAngle.x) * Quat::CreateRotationY(finalAngle.y);
	m_viewQuat.Normalize();

	Vec3 up(Vec3(0,0,1));
	Vec3 right(m_viewQuat.GetColumn0());
	Vec3 forward((up % right).GetNormalized());
	m_baseQuat = Quat(Matrix33::CreateFromVectors(forward % up,forward,up));

	//m_viewQuat = m_baseQuat;
	m_viewRoll = 0;
	m_upVector = m_baseQuat.GetColumn2();
}

void CPlayerRotation::ProcessNormalRoll()
{
	//apply lean/roll
	float rollAngleGoal(0);
	float speed2(m_stats.velocity.len2());

	//add some leaning when strafing
	if (speed2 > 0.01f && m_stats.inAir)
	{
		Vec3 velVec(m_stats.velocity);
		float maxSpeed = m_player.GetStanceMaxSpeed(STANCE_STAND);
		if (maxSpeed > 0.01f)
			velVec /= maxSpeed;

		float dotSide(m_viewQuat.GetColumn0() * velVec);

		rollAngleGoal -= dotSide * 1.5f * gf_PI/180.0f;
	}

	float tempLean = m_leanAmount;
	if(m_player.IsPlayer() && !m_player.IsThirdPerson())
	{	
		m_leanAmount *= 0.3f;
	}

	// Scale down player leaning by 50% when moving in 3rd person.
	if (m_player.IsPlayer() && m_player.IsThirdPerson())
	{
		float movementFraction = min(1.0f, speed2 / sqr(2.0f));
		m_leanAmount *= 1.0f - movementFraction * 0.5f;
	}
		
	rollAngleGoal += m_leanAmount * m_params.leanAngle * gf_PI/180.0f;
	Interpolate(m_viewRoll,rollAngleGoal,9.9f,m_frameTime);

	Interpolate(m_angularVel,Ang3(0,0,0),6.6f,m_frameTime);
	m_deltaAngles += m_stats.angularVel + m_angularImpulseDelta;

	//Restore leanAmount if reseted
	m_leanAmount = tempLean;
}

void CPlayerRotation::ProcessAngularImpulses()
{
	//update angular impulse
	if (m_angularImpulseTime>0.001f)
	{
		m_angularImpulse *= min(m_angularImpulseTime / m_stats.angularImpulseTimeMax,1.0f);
		m_angularImpulseTime -= m_frameTime;
	}
	else if (m_stats.angularImpulseDeceleration>0.001f)
	{
		Interpolate(m_angularImpulse,ZERO,m_stats.angularImpulseDeceleration, m_frameTime);
	}
	m_angularImpulseDelta -= m_angularImpulse;
}

void CPlayerRotation::ClampAngles()
{
	{
		//cap up/down looking
		float minAngle,maxAngle;
		GetStanceAngleLimits(minAngle,maxAngle);

		float currentViewPitch=GetLocalPitch();
		float newPitch = currentViewPitch + m_deltaAngles.x;
		if (newPitch < minAngle)
			newPitch = minAngle;
		else if (newPitch > maxAngle)
			newPitch = maxAngle;
		m_deltaAngles.x = newPitch - currentViewPitch;

	}

	{
		//further limit the view if necessary
		float limitV = m_params.vLimitRangeV;
		float limitH = m_params.vLimitRangeH;
		Vec3  limitDir = m_params.vLimitDir;
		float limitVUp = m_params.vLimitRangeVUp;
		float limitVDown = m_params.vLimitRangeVDown;

		if (m_player.m_stats.isFrozen.Value())
		{ 
      float clampMin = g_pGameCVars->cl_frozenAngleMin;
      float clampMax = g_pGameCVars->cl_frozenAngleMax;
      float frozenLimit = DEG2RAD(clampMin + (clampMax-clampMin)*(1.f-m_player.GetFrozenAmount(true)));    

			if (limitV == 0 || limitV>frozenLimit)
				limitV = frozenLimit;
			if (limitH == 0 || limitH>frozenLimit)
				limitH = frozenLimit;

      if (g_pGameCVars->cl_debugFreezeShake)
      {
        static float color[] = {1,1,1,1};    
        gEnv->pRenderer->Draw2dLabel(100,200,1.5,color,false,"limit: %f", RAD2DEG(frozenLimit));
      }
		}

		if(m_player.m_stats.isOnLadder)
		{
			limitDir = -m_player.m_stats.ladderOrientation;
			limitH = DEG2RAD(40.0f);
		}

		if ((limitH+limitV+limitVUp+limitVDown) && limitDir.len2()>0.1f)
		{
			//A matrix is built around the view limit, and then the player view angles are checked with it.
			//Later, if necessary the upVector could be made customizable.
			Vec3 forward(limitDir);
			Vec3 up(m_baseQuat.GetColumn2());
			Vec3 right(-(up % forward));
			right.Normalize();

			Matrix33 limitMtx;
			limitMtx.SetFromVectors(right,forward,right%forward);
			//gEnv->pRenderer->GetIRenderAuxGeom()->DrawLine(m_player.GetEntity()->GetWorldPos(), ColorB(0,0,255,255), m_player.GetEntity()->GetWorldPos() + limitMtx.GetColumn(0), ColorB(0,0,255,255));
			//gEnv->pRenderer->GetIRenderAuxGeom()->DrawLine(m_player.GetEntity()->GetWorldPos(), ColorB(0,255,0,255), m_player.GetEntity()->GetWorldPos() + limitMtx.GetColumn(1), ColorB(0,255,0,255));
			//gEnv->pRenderer->GetIRenderAuxGeom()->DrawLine(m_player.GetEntity()->GetWorldPos(), ColorB(255,0,0,255), m_player.GetEntity()->GetWorldPos() + limitMtx.GetColumn(2), ColorB(255,0,0,255));
			limitMtx.Invert();

			Vec3 localDir(limitMtx * m_viewQuat.GetColumn1());
//			Vec3 localDir(limitMtx * m_player.GetEntity()->GetWorldRotation().GetColumn1());

			Ang3 limit;

			if (limitV)
			{
				limit.x = asin(localDir.z) + m_deltaAngles.x;

				float deltaX(limitV - fabs(limit.x));
				if (deltaX < 0.0f)
					m_deltaAngles.x += deltaX*(limit.x>0.0f?1.0f:-1.0f);
			}

			if (limitVUp || limitVDown)
			{
				limit.x = asin(localDir.z) + m_deltaAngles.x;

				if(limit.x>=limitVUp && limitVUp!=0)
				{
					float deltaXUp(limitVUp - limit.x);
					m_deltaAngles.x += deltaXUp;
				}
				if(limit.x<=limitVDown && limitVDown!=0)
				{
					float deltaXDown(limitVDown - limit.x);
					m_deltaAngles.x += deltaXDown;
				}
			}

			if (limitH)
			{
				limit.z = cry_atan2f(-localDir.x,localDir.y) + m_deltaAngles.z;

				float deltaZ(limitH - fabs(limit.z));
				if (deltaZ < 0.0f)
					m_deltaAngles.z += deltaZ*(limit.z>0.0f?1.0f:-1.0f);		
			}
		}
	}
}

void CPlayerRotation::ProcessNormal()
{
	m_upVector = Vec3::CreateSlerp(m_upVector,m_stats.upVector,min(5.0f*m_frameTime, 1.0f));

	//create a matrix perpendicular to the ground
	Vec3 up(m_upVector);
	//..or perpendicular to the linked object Z
	SLinkStats *pLinkStats = &m_player.m_linkStats;
	if (pLinkStats->linkID && pLinkStats->flags & LINKED_FREELOOK)
	{
		IEntity *pLinked = pLinkStats->GetLinked();
		if (pLinked)
			up = pLinked->GetRotation().GetColumn2();
	}
	
	Vec3 right(m_baseQuat.GetColumn0());
	Vec3 forward((up % right).GetNormalized());

	CHECKQNAN_VEC(up);
	CHECKQNAN_VEC(right);
	CHECKQNAN_VEC(forward);

	m_baseQuat = Quat(Matrix33::CreateFromVectors(forward % up,forward,up));
	//CHECKQNAN_MAT33(m_baseMtx);
	m_baseQuat *= Quat::CreateRotationZ(m_deltaAngles.z);
	//m_baseQuat.Normalize();

	m_viewQuat = m_baseQuat * 
		Quat::CreateRotationX(GetLocalPitch() + m_deltaAngles.x) * 
		Quat::CreateRotationY(m_viewRoll);
	//m_viewQuat.Normalize();

	//CHECKQNAN_MAT33(m_viewMtx);
}

void CPlayerRotation::ProcessLean()
{
	float leanAmt(0.0f);

	if(m_stats.isOnLadder)
		return;

	if (!m_stats.inZeroG || m_stats.inAir<0.1f)
	{
		if(float sLean = m_player.GetSpeedLean())
			leanAmt = std::min(1.0f, sLean * 0.05f);
		else if((m_actions & (ACTION_LEANLEFT|ACTION_LEANRIGHT)) != 0)
			leanAmt = ((m_actions & ACTION_LEANLEFT)?-1.0f:0.0f) + ((m_actions & ACTION_LEANRIGHT)?1.0f:0.0f);
		else if(fabsf(m_desiredLeanAmount) > 0.01f)
			leanAmt = m_desiredLeanAmount;
	}

	EStance stance = m_player.GetStance();
	if (stance == STANCE_PRONE)
		leanAmt *= 0.65f;

	m_leanAmount = leanAmt;
	
	//check if its possible
	if (m_leanAmount*m_leanAmount > 0.01f)
	{
		float noLean(0.0f);
		Vec3 headPos(m_player.GetEntity()->GetWorldPos() + m_baseQuat * m_player.GetStanceViewOffset(stance,&noLean));
		Vec3 newPos(m_player.GetEntity()->GetWorldPos() + m_baseQuat * m_player.GetStanceViewOffset(stance,&m_leanAmount));

		/*gEnv->pRenderer->GetIRenderAuxGeom()->DrawSphere(headPos, 0.05f, ColorB(0,0,255,255) );
		gEnv->pRenderer->GetIRenderAuxGeom()->DrawSphere(newPos, 0.05f, ColorB(0,0,255,255) );
		gEnv->pRenderer->GetIRenderAuxGeom()->DrawLine(headPos, ColorB(0,0,255,255), newPos, ColorB(0,0,255,255));*/

		ray_hit hit;
		int rayFlags(rwi_stop_at_pierceable|rwi_colltype_any);//COLLISION_RAY_PIERCABILITY & rwi_pierceability_mask);
		IPhysicalEntity *pSkip(m_player.GetEntity()->GetPhysics());

		float distMult(3.0f);

		if (gEnv->pPhysicalWorld->RayWorldIntersection(headPos + m_viewQuat.GetColumn1() * 0.25f, (newPos - headPos)*distMult, ent_terrain|ent_static|ent_rigid|ent_sleeping_rigid, rayFlags, &hit, 1, &pSkip, 1))
		{
			float dist((headPos - newPos).len2() * distMult);
			m_leanAmount *= ((hit.pt - headPos).len2() / dist) / distMult;

			//gEnv->pRenderer->GetIRenderAuxGeom()->DrawSphere(hit.pt, 0.05f, ColorB(0,255,0,255) );
		}
	}
}
