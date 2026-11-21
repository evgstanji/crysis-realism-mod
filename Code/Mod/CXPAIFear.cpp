// CXP: страх солдат ИИ - разброс от страха, укрытие от страха и огонь по площади. Описание - в CXPAIFear.h.
#include "StdAfx.h"
#include "CXPAIFear.h"
#include "Game.h"
#include "GameCVars.h"
#include <IAgent.h>
#include <IAISystem.h>
#include <IEntitySystem.h>
#include <IRenderer.h>
#include <IActorSystem.h>
#include <IGameFramework.h>
#include <IVehicleSystem.h>
#include <IViewSystem.h>
#include <IScriptSystem.h>
#include "Actor.h"
#include "Player.h"
#include "Item.h"
#include <map>
#include <vector>

namespace
{
	// Сколько страха даёт событие (потом делится на храбрость солдата 0,75..1,25).
	// Пули и ранения от стрелка, которого солдат не видит, - ещё в g_cxpAIFearUnseen раз больше.
	// Прямое (огонь прямо по солдату, ранение, взрыв вплотную) - в полную силу; косвенное (пули и взрывы
	// рядом, гибель товарищей) делится ещё на поддержку своих рядом: солдаты, нанокостюмы, живая техника.
	const float kBulletClose = 12.0f;       // вражеская пуля прошла ближе kBulletCloseDist - прямой огонь
	const float kBulletNear = 6.0f;         // ... ближе kBulletNearDist - рядом (косвенное)
	const float kBulletPerSecond = 30.0f;   // пули рядом дают не больше этого за секунду (до множителя)
	const float kWoundBase = 15.0f;         // ранение: 15 + 50 * урон / наибольшее здоровье,
	const float kWoundPerHealth = 50.0f;    // но не больше 60 (до множителя)
	const float kWoundMax = 60.0f;
	const float kComradeClose = 35.0f;      // товарищ погиб ближе kComradeCloseDist (прямое: на глазах)
	const float kComradeNear = 12.0f;       // ... ближе kComradeNearDist
	const float kExplosionClose = 30.0f;    // взрыв ближе kExplosionCloseDist
	const float kExplosionNear = 15.0f;     // ... ближе kExplosionNearDist

	const float kBulletCloseDist = 1.5f;    // м
	const float kBulletNearDist = 4.0f;
	// поддержка: множитель = 1 + 0,15 за солдата ближе 15 м (до 6) + 0,4 за нанокостюм ближе 25 м (до 2)
	// + 0,75 за живую технику своих ближе 30 м (до 2); косвенный страх делится на него
	const float kSupportSoldier = 0.15f, kSupportSoldierDist = 15.0f;
	const float kSupportSuit = 0.4f, kSupportSuitDist = 25.0f;
	const float kSupportVehicle = 0.75f, kSupportVehicleDist = 30.0f;
	const float kComradeCloseDist = 10.0f;
	const float kComradeNearDist = 25.0f;
	const float kExplosionCloseDist = 8.0f;
	const float kExplosionNearDist = 20.0f;
	const float kAreaFireStart = 1.0f;      // круг огня по площади сразу после потери цели, м
	const float kHideRepeat = 5.0f;         // пока страх высокий, сигнал укрытия повторяется раз в столько секунд
	const float kCalmDrop = 30.0f;          // укрытие снимается, когда страх упал на столько от пика
	const float kRehideDelay = 6.0f;        // после этого столько секунд снова не прячется
	const float kBulletDamageRef = 80.0f;   // урон пули, при котором её страх как есть; меньше - до x0,5, больше - до x3
	const float kFlankAfter = 5.0f;         // обход: столько секунд бьёт по месту, где цели не видно
	const float kFlankCooldown = 15.0f;     // ... и не чаще раза в столько секунд
	const float kHideSecond = 0.7f;         // второй сигнал укрыться - через столько после первого (спокойные сперва идут в Cover2Hide)
	// CXP_AI_7: реакция и поиск
	const float kSnapDist = 25.0f;          // цель ближе этого - огонь сразу, м
	const float kSnapAlert = 0.2f;          // ... через столько секунд, если бой уже идёт
	const float kSnapSurprise = 0.45f;      // ... и через столько, если цель появилась неожиданно
	const float kSnapFightMemory = 15.0f;   // "бой идёт" - видел цель не позже столько секунд назад
	const float kSnapNoFire = 0.7f;         // не вмешиваться, если стрелял за последние столько секунд
	const float kSnapRepeat = 0.5f;         // включать огонь не чаще раза в столько секунд
	const float kHuntAfterLost = 8.0f;      // поиск: цели не видно столько секунд
	const float kHuntIdle = 5.0f;           // ... и столько секунд стоит на месте
	const float kHuntIdleDist = 1.5f;       // "на месте" - сдвинулся меньше чем на столько, м
	const float kHuntCooldown = 15.0f;      // ... идти искать не чаще раза в столько секунд
	const float kHuntMaxAge = 90.0f;        // цель потеряна раньше - уже не ищет
	const int   kHuntMaxTries = 3;          // сколько раз подряд идти искать после одной потери цели
	// CXP_AI_8: паника, связь, прямой огонь, трупы
	const float kPanicDrop = 20.0f;         // паника кончается, когда страх упал на столько от пика
	const float kPanicDecaySlow = 2.0f;     // в панике страх спадает во столько раз медленнее
	const float kPanicCloseDist = 8.0f;     // враг ближе этого - солдат вскакивает и отбивается, м
	const float kPanicHeartbeat = 3.0f;     // пока паника идёт, сигнал повторяется раз в столько секунд
	const float kPanicRearm = 8.0f;         // после паники столько секунд новой нет
	const float kPanicSquadDist = 20.0f;    // отделение для правила "в панике не больше половины", м
	const float kRadioAfter = 1.5f;         // связь: видит цель столько секунд - передаёт её место
	const float kRadioCooldown = 5.0f;      // ... не чаще раза в столько секунд
	const float kRadioHearCooldown = 8.0f;  // услышавший реагирует не чаще раза в столько секунд
	const int   kRadioMaxListeners = 5;     // ... и за один раз слышат столько ближайших (радиус - g_cxpAIRadioDist)
	const float kCloseFireBurst = 0.8f;     // прямой огонь вблизи держится столько секунд
	const float kCloseFireGap = 0.35f;      // вблизи вмешиваться, если не стрелял столько секунд
	const float kCorpseRestSpeed = 0.5f;    // труп считается лёгшим, м/с
	const float kCorpseFlySpeed = 3.0f;     // труп снова летит (взрыв, бросок), м/с
	// CXP_AI_9: граната рядом
	const float kGrenadeDangerDist = 10.0f; // граната игрока ближе этого и на виду - бежать, м
	const float kGrenadeRepeat = 2.0f;      // один солдат получает сигнал не чаще раза в столько секунд
	const float kDebugDrawDist = 150.0f;    // g_cxpAIFearDebug: подписи над солдатами ближе этого к камере, м
	const float kDebugLogDist = 300.0f;     // g_cxpAIDebugLog: журнал [CXP_AI_T] по солдатам ближе этого к игроку, м
	const float kDebugNearDist = 25.0f;     // g_cxpAIFearDebug 1: ближе этого подпись видна всегда
	const float kDebugCrossCos = 0.9945f;   // g_cxpAIFearDebug 1: дальше - только в пределах 6 градусов от прицела

	struct SCXPFear
	{
		float value;          // страх на момент time
		float time;           // время игры последнего изменения, с
		float bulletWindow;   // начало секунды, за которую считаются пули рядом
		float bulletAdded;    // сколько страха пули рядом уже дали за эту секунду (до множителя)
		float lastSeenTime;   // когда солдат последний раз видел свою цель (-1 - не видел)
		bool  areaFireLogged; // строка "огонь по площади" уже записана после этой потери цели
		bool  hiding;         // солдату послан CXP_FEAR_HIDE, CXP_FEAR_CALM ещё не послан
		float hideSignalTime; // когда последний раз послан CXP_FEAR_HIDE
		float support;        // поддержка своих рядом (1 - никого), пересчёт раз в секунду
		float supportTime;
		float hidePeak;       // наибольший страх с начала укрытия
		float areaFireStart;  // с какого момента бьёт по месту, где цели не видно (-1 - не бьёт)
		float flankTime;      // когда последний раз послан CXP_FLANK
		float calmTime;       // когда последний раз снято укрытие

		// журнал поведения (g_cxpAIDebugLog): видит ли цель, решения (номер пайпа), очереди, бег, поза
		float dbgNext;        // следующий замер (4 раза в секунду)
		bool  dbgSees;
		float dbgSeenTime;
		bool  dbgFirstShot;   // после этого "увидел" уже стрелял
		int   dbgPipe;
		float dbgPipeTime;
		bool  dbgFiring;
		float dbgFireStart;
		float dbgLastShot;
		int   dbgShots;
		bool  dbgMoving;
		bool  dbgMoveLogged;
		float dbgMoveStart;
		float dbgMaxSpeed;
		float dbgSpeedSum;
		int   dbgSpeedN;
		int   dbgStance;

		// CXP_AI_7: реакция и поиск
		float lastShotTime;   // последний свой выстрел
		float snapSeenTime;   // с какого момента видит цель (-1 - не видит)
		float snapSawAt;      // когда последний раз видел цель
		float snapDelay;      // через сколько после "увидел" открыть огонь
		float snapTime;       // когда последний раз включён огонь
		Vec3  lastTargetPos;  // где последний раз видел цель
		bool  hasTargetPos;
		float huntTime;       // когда последний раз послан CXP_HUNT
		int   huntTries;      // сколько раз ходил искать после этой потери цели
		Vec3  idlePos;        // где стоит
		float idleSince;      // с какого момента там стоит

		// CXP_AI_8: паника, связь, прямой огонь, труп
		bool  panic;          // в панике
		float panicPeak;      // наибольший страх с начала паники
		float panicSignalTime;
		float panicEndTime;
		float panicCheckTime;
		float radioTime;      // когда сам передал место цели
		float radioHeardTime; // когда услышал от своих
		float killUntil;      // до какого момента держится прямой огонь (0 - нет)
		bool  corpseNoCollide;// труп лёг: живые сквозь него проходят
		float corpseCheck;

		// CXP_AI_9: граната и огонь вслепую
		float grenadeTime;    // когда последний раз получил сигнал о гранате
		float blindFireStart; // с какого момента стреляет, не видя цели (-1 - не стреляет)
		bool  blindFireDone;  // отстрелял положенное вслепую и ждёт, пока снова увидит цель
		int   blindFireMode;  // какой режим огня выключен; вернуть, когда снова увидит цель

		SCXPFear() : value(0.0f), time(0.0f), bulletWindow(-100.0f), bulletAdded(0.0f), lastSeenTime(-1.0f),
			areaFireLogged(false), hiding(false), hideSignalTime(-100.0f), support(1.0f), supportTime(-100.0f), hidePeak(0.0f), areaFireStart(-1.0f), flankTime(-100.0f), calmTime(-100.0f),
			dbgNext(-100.0f), dbgSees(false), dbgSeenTime(0.0f), dbgFirstShot(false), dbgPipe(0), dbgPipeTime(0.0f), dbgFiring(false),
			dbgFireStart(0.0f), dbgLastShot(-100.0f), dbgShots(0), dbgMoving(false), dbgMoveLogged(false), dbgMoveStart(0.0f),
			dbgMaxSpeed(0.0f), dbgSpeedSum(0.0f), dbgSpeedN(0), dbgStance(-2), lastShotTime(-100.0f), snapSeenTime(-1.0f), snapSawAt(-100.0f), snapDelay(0.0f),
			snapTime(-100.0f), lastTargetPos(ZERO), hasTargetPos(false), huntTime(-100.0f), huntTries(0), idlePos(ZERO), idleSince(0.0f),
			panic(false), panicPeak(0.0f), panicSignalTime(-100.0f), panicEndTime(-100.0f), panicCheckTime(-100.0f),
			radioTime(-100.0f), radioHeardTime(-100.0f), killUntil(0.0f), corpseNoCollide(false), corpseCheck(-100.0f),
			grenadeTime(-100.0f), blindFireStart(-1.0f), blindFireDone(false), blindFireMode(FIREMODE_OFF) {}
	};

	typedef std::map<EntityId, SCXPFear> TCXPFearMap;
	TCXPFearMap s_fear;

	float Now()
	{
		return gEnv->pTimer->GetCurrTime();
	}

	bool FearEnabled()
	{
		return g_pGameCVars && g_pGameCVars->g_cxpAIFear != 0 && gEnv->bServer;
	}

	bool IsSoldierClass(IEntity *pEntity)
	{
		return pEntity && pEntity->GetClass() && stricmp(pEntity->GetClass()->GetName(), "Grunt") == 0;
	}

	// Солдат, которому положен страх: живой (ИИ включён) управляемый ИИ актёр класса Grunt.
	bool IsLivingSoldier(IEntity *pEntity)
	{
		if (!IsSoldierClass(pEntity))
			return false;
		IAIObject *pAI = pEntity->GetAI();
		return pAI && pAI->GetAIType() != AIOBJECT_PLAYER && pAI->IsEnabled();
	}

	// Видит ли солдат этого стрелка прямо сейчас: стрелок - его цель, и цель видна.
	bool SeesShooter(IAIObject *pAI, IAIObject *pShooterAI)
	{
		IPipeUser *pPipeUser = pAI ? pAI->CastToIPipeUser() : 0;
		return pPipeUser && pShooterAI && pPipeUser->GetAttentionTarget() == pShooterAI &&
			pPipeUser->GetAttentionTargetType() == AITARGET_VISUAL;
	}

	float UnseenScale()
	{
		return max(1.0f, g_pGameCVars->g_cxpAIFearUnseen);
	}

	// Солдат в технике: за бронёй и занят машиной - страха нет.
	bool InVehicle(IEntity *pEntity)
	{
		CActor *pActor = static_cast<CActor *>(g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(pEntity->GetId()));
		return pActor && pActor->GetLinkedVehicle() != 0;
	}

	int Band(float fear)
	{
		return fear >= 75.0f ? 3 : (fear >= 50.0f ? 2 : (fear >= 25.0f ? 1 : 0));
	}

	// Страх сейчас, со спадом.
	float CurrentFear(SCXPFear &f, float now)
	{
		if (now < f.time) // время игры ушло назад - загрузили сохранение
		{
			f = SCXPFear();
			f.time = now;
			return 0.0f;
		}
		float halfLife = max(0.5f, g_pGameCVars->g_cxpAIFearHalfLife);
		if (f.panic)
			halfLife *= kPanicDecaySlow;	// CXP_AI_8: в панике страх спадает медленнее
		return f.value * powf(0.5f, (now - f.time) / halfLife);
	}

	// Храбрость 0,75..1,25: своя у каждого солдата и не меняется, чтобы не все боялись одинаково.
	float Bravery(EntityId id)
	{
		unsigned int h = (unsigned int)id * 2654435761u;
		return 0.75f + 0.5f * (float)((h >> 8) & 0xffff) / 65535.0f;
	}

	// Сигнал ИИ солдату; в data.fValue - страх.
	void SendFearSignal(IEntity *pEntity, const char *signal, float fear)
	{
		IAIObject *pAI = pEntity->GetAI();
		if (!pAI || !gEnv->pAISystem)
			return;
		IAISignalExtraData *pData = gEnv->pAISystem->CreateSignalExtraData(); // владелец - система ИИ
		if (pData)
			pData->fValue = fear;
		gEnv->pAISystem->SendSignal(SIGNALFILTER_SENDER, 1, signal, pAI, pData);
	}

	// Сигнал ИИ солдату с целым числом в data.iValue.
	void SendSignalInt(IEntity *pEntity, const char *signal, int value)
	{
		IAIObject *pAI = pEntity->GetAI();
		if (!pAI || !gEnv->pAISystem)
			return;
		IAISignalExtraData *pData = gEnv->pAISystem->CreateSignalExtraData();
		if (pData)
			pData->iValue = value;
		gEnv->pAISystem->SendSignal(SIGNALFILTER_SENDER, 1, signal, pAI, pData);
	}

	float HideThreshold()
	{
		return (g_pGameCVars && g_pGameCVars->g_cxpAIFearHide > 0.0f) ? g_pGameCVars->g_cxpAIFearHide : 0.0f;
	}

	// Страх дошёл до порога - в укрытие (первый сигнал; повторы - в Update).
	void CheckHide(IEntity *pEntity, SCXPFear &f, float fear, float now)
	{
		float threshold = HideThreshold();
		if (threshold <= 0.0f || f.hiding || fear < threshold)
			return;
		if (now >= f.calmTime && now - f.calmTime < kRehideDelay)
			return;
		f.hiding = true;
		f.hidePeak = fear;
		f.hideSignalTime = now - (kHideRepeat - kHideSecond);
		CryLogAlways("[CXP_AI] fear %s: %.0f - hide signal (threshold %.0f)", pEntity->GetName(), fear, threshold);
		SendFearSignal(pEntity, "CXP_FEAR_HIDE", fear);
	}

	void AddFear(IEntity *pEntity, float amount, const char *reason)
	{
		if (amount <= 0.0f || InVehicle(pEntity))
			return;
		EntityId id = pEntity->GetId();
		SCXPFear &f = s_fear[id];
		float now = Now();
		float before = CurrentFear(f, now);
		float after = min(100.0f, before + amount / Bravery(id));
		f.value = after;
		f.time = now;
		if (f.hiding)
			f.hidePeak = max(f.hidePeak, after);
		if (f.panic)
			f.panicPeak = max(f.panicPeak, after);

		// в журнал - только переход через 25, 50 и 75, чтобы не засорять его в большом бою
		if (Band(after) > Band(before))
			CryLogAlways("[CXP_AI] fear %s: %.0f -> %.0f (%s), spread %.1f deg", pEntity->GetName(), before, after, reason,
				g_pGameCVars->g_cxpAIFearSpread * after / 100.0f);

		CheckHide(pEntity, f, after, now);
	}

	bool HasNanoSuit(IEntity *pEntity)
	{
		IActor *pActor = g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(pEntity->GetId());
		if (!pActor)
			return false;
		CActor *pCActor = static_cast<CActor *>(pActor);
		if (strcmp(pCActor->GetActorClass(), CPlayer::GetActorClassType()) != 0)
			return false;
		return static_cast<CPlayer *>(pCActor)->GetNanoSuit() != 0;
	}

	// Поддержка своих рядом: 1 - никого; на неё делится косвенный страх. g_cxpAIFearSupport 0 - всегда 1.
	float Support(IEntity *pEntity, SCXPFear &f, float now)
	{
		if (!g_pGameCVars->g_cxpAIFearSupport || !gEnv->pAISystem)
			return 1.0f;
		if (now >= f.supportTime && now - f.supportTime < 1.0f)
			return f.support;
		f.supportTime = now;
		IAIObject *pAI = pEntity->GetAI();
		Vec3 pos = pEntity->GetWorldPos();
		int soldiers = 0, suits = 0, vehicles = 0;

		IAIObjectIter *pIt = gEnv->pAISystem->GetFirstAIObjectInRange(IAISystem::OBJFILTER_TYPE, AIOBJECT_PUPPET, pos, kSupportSuitDist, false);
		if (pIt)
		{
			AutoAIObjectIter it(pIt);
			for (; it->GetObject(); it->Next())
			{
				IAIObject *pOther = it->GetObject();
				IEntity *pOtherEntity = pOther->GetEntity();
				if (!pOtherEntity || pOtherEntity == pEntity || !IsLivingSoldier(pOtherEntity) || pAI->IsHostile(pOther, false))
					continue;
				float d = (pOtherEntity->GetWorldPos() - pos).GetLength();
				if (HasNanoSuit(pOtherEntity))
					++suits;
				else if (d <= kSupportSoldierDist)
					++soldiers;
			}
		}

		pIt = gEnv->pAISystem->GetFirstAIObjectInRange(IAISystem::OBJFILTER_TYPE, AIOBJECT_VEHICLE, pos, kSupportVehicleDist, false);
		if (pIt)
		{
			AutoAIObjectIter it(pIt);
			for (; it->GetObject(); it->Next())
			{
				IAIObject *pOther = it->GetObject();
				IEntity *pVehicleEntity = pOther->GetEntity();
				if (!pVehicleEntity || !pOther->IsEnabled() || pAI->IsHostile(pOther, false))
					continue;
				IVehicle *pVehicle = g_pGame->GetIGameFramework()->GetIVehicleSystem()->GetVehicle(pVehicleEntity->GetId());
				if (pVehicle && !pVehicle->IsDestroyed())
					++vehicles;
			}
		}

		f.support = 1.0f + kSupportSoldier * min(soldiers, 6) + kSupportSuit * min(suits, 2) + kSupportVehicle * min(vehicles, 2);
		return f.support;
	}

	// Косвенный страх с поддержкой: прибавка делится на поддержку, в причину дописывается множитель.
	void AddIndirectFear(IEntity *pEntity, float amount, const char *reason)
	{
		SCXPFear &f = s_fear[pEntity->GetId()];
		float support = Support(pEntity, f, Now());
		if (support > 1.05f)
		{
			char buf[96];
			_snprintf(buf, sizeof(buf), "%s, support x%.1f", reason, support);
			buf[sizeof(buf) - 1] = 0;
			AddFear(pEntity, amount / support, buf);
		}
		else
			AddFear(pEntity, amount, reason);
	}

	// CXP_AI_7: ошибка прицела зависит от оружия: снайперка точнее, пистолет и пулемёт с рук хуже.
	float AimScale(IEntity *pWeapon)
	{
		const char *name = (pWeapon && pWeapon->GetClass()) ? pWeapon->GetClass()->GetName() : "";
		if (!stricmp(name, "DSG1")) return 0.25f;
		if (!stricmp(name, "GaussRifle")) return 0.4f;
		if (!stricmp(name, "SOCOM")) return 1.6f;
		if (!stricmp(name, "Hurricane")) return 1.5f;
		if (!stricmp(name, "SMG")) return 1.3f;
		return 1.0f;
	}

	// Цель - игрок в режиме невидимости: на него реагирует штатная логика Crytek.
	bool TargetCloaked(IAIObject *pTargetAI)
	{
		IEntity *pTarget = pTargetAI ? pTargetAI->GetEntity() : 0;
		IActor *pActor = pTarget ? g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(pTarget->GetId()) : 0;
		if (!pActor)
			return false;
		CActor *pCActor = static_cast<CActor *>(pActor);
		if (strcmp(pCActor->GetActorClass(), CPlayer::GetActorClassType()) != 0)
			return false;
		CNanoSuit *pSuit = static_cast<CPlayer *>(pCActor)->GetNanoSuit();
		return pSuit && pSuit->GetMode() == NANOMODE_CLOAK;
	}

	// CXP_AI_8: связь. Солдат, который видит цель дольше kRadioAfter, передаёт её место своим рядом:
	// кто цели не видит и не прячется, идёт туда (сигнал CXP_CONTACT, точка - в refpoint).
	void ShareContact(IEntity *pSender, const Vec3 &targetPos, float now)
	{
		IAIObject *pSenderAI = pSender->GetAI();
		Vec3 from = pSender->GetWorldPos();
		float radius = max(1.0f, g_pGameCVars->g_cxpAIRadioDist);
		IAIObjectIter *pIt = gEnv->pAISystem->GetFirstAIObjectInRange(IAISystem::OBJFILTER_TYPE, AIOBJECT_PUPPET, from, radius, false);
		if (!pIt)
			return;

		// слышат ближайшие: порядок обхода случайный, и при большом радиусе лимит иначе достался бы дальним
		IEntity *nearest[kRadioMaxListeners];
		float nearestDist2[kRadioMaxListeners];
		int told = 0;
		{
			AutoAIObjectIter it(pIt);
			for (; it->GetObject(); it->Next())
			{
				IAIObject *pOther = it->GetObject();
				IEntity *pOtherEntity = pOther->GetEntity();
				if (!pOtherEntity || pOtherEntity == pSender || !IsLivingSoldier(pOtherEntity)
					|| pSenderAI->IsHostile(pOther, false) || InVehicle(pOtherEntity))
					continue;
				IPipeUser *pOtherPipe = pOther->CastToIPipeUser();
				if (!pOtherPipe || pOtherPipe->GetAttentionTargetType() == AITARGET_VISUAL)
					continue;
				SCXPFear &fo = s_fear[pOtherEntity->GetId()];
				if (fo.hiding || (now >= fo.radioHeardTime && now - fo.radioHeardTime < kRadioHearCooldown))
					continue;
				float d2 = (pOtherEntity->GetWorldPos() - from).GetLengthSquared();
				if (d2 > radius * radius)
					continue;
				int slot = told;
				if (told == kRadioMaxListeners)
				{
					if (d2 >= nearestDist2[told - 1])
						continue;
					slot = told - 1;
				}
				else
					++told;
				while (slot > 0 && nearestDist2[slot - 1] > d2)
				{
					nearestDist2[slot] = nearestDist2[slot - 1];
					nearest[slot] = nearest[slot - 1];
					--slot;
				}
				nearestDist2[slot] = d2;
				nearest[slot] = pOtherEntity;
			}
		}
		if (told <= 0)
			return;
		for (int i = 0; i < told; ++i)
		{
			SCXPFear &fo = s_fear[nearest[i]->GetId()];
			fo.radioHeardTime = now;
			fo.lastTargetPos = targetPos;
			fo.hasTargetPos = true;
			fo.snapSawAt = now;
			fo.huntTries = 0;
			if (IPipeUser *pOtherPipe = nearest[i]->GetAI()->CastToIPipeUser())
				pOtherPipe->SetRefPointPos(targetPos);
			SendSignalInt(nearest[i], "CXP_CONTACT", 0);
		}
		CryLogAlways("[CXP_AI] radio %s: reported the target to %d soldiers, farthest %.0f m", pSender->GetName(), told, sqrtf(nearestDist2[told - 1]));
		SendSignalInt(pSender, "CXP_CONTACT_SENT", told);
	}

	// CXP_AI_8: в панику уходит не больше половины отделения (считая его самого), иначе одна очередь
	// укладывает всех и игрок спокойно подходит.
	bool PanicAllowed(IEntity *pEntity)
	{
		IAIObject *pAI = pEntity->GetAI();
		IAIObjectIter *pIt = gEnv->pAISystem->GetFirstAIObjectInRange(IAISystem::OBJFILTER_TYPE, AIOBJECT_PUPPET,
			pEntity->GetWorldPos(), kPanicSquadDist, false);
		if (!pIt)
			return true;
		int friends = 0, panicking = 0;
		AutoAIObjectIter it(pIt);
		for (; it->GetObject(); it->Next())
		{
			IAIObject *pOther = it->GetObject();
			IEntity *pOtherEntity = pOther->GetEntity();
			if (!pOtherEntity || pOtherEntity == pEntity || !IsLivingSoldier(pOtherEntity) || pAI->IsHostile(pOther, false))
				continue;
			++friends;
			TCXPFearMap::iterator o = s_fear.find(pOtherEntity->GetId());
			if (o != s_fear.end() && o->second.panic)
				++panicking;
		}
		return panicking < (friends + 2) / 2;
	}

	void StopPanic(IEntity *pEntity, SCXPFear &f, float fear, float now, const char *why)
	{
		f.value = fear;		// дальше страх спадает с обычной скоростью от этого значения
		f.time = now;
		f.panic = false;
		f.panicEndTime = now;
		f.hideSignalTime = now - (kHideRepeat - kHideSecond);	// страх ещё высокий - обычное укрытие
		CryLogAlways("[CXP_AI] panic %s: over (%s), fear %.0f", pEntity->GetName(), why, fear);
		SendFearSignal(pEntity, "CXP_FEAR_PANIC_END", fear);
	}

	// CXP_AI_8: паника от g_cxpAIFearPanic (95). Солдат с криком даёт очередь куда попало, бежит в ближайшее
	// укрытие, а если его нет - падает, и лежит, не высовываясь. Страх в панике спадает вдвое медленнее;
	// конец - страх упал на kPanicDrop от пика (около 13 с после последней пули) или враг ближе kPanicCloseDist.
	void UpdatePanic(IEntity *pEntity, SCXPFear &f, float fear, float now, bool enabled)
	{
		float threshold = g_pGameCVars->g_cxpAIFearPanic;
		if (f.panic)
		{
			if (!enabled || threshold <= 0.0f)
			{
				StopPanic(pEntity, f, fear, now, "off");
				return;
			}
			if (fear <= f.panicPeak - kPanicDrop)
			{
				StopPanic(pEntity, f, fear, now, "fear down");
				return;
			}
			// только враг, которого он видит: звук пули рядом тоже бывает "целью", но это не враг в 8 м
			IAIObject *pAI = pEntity->GetAI();
			IPipeUser *pPipeUser = pAI->CastToIPipeUser();
			IAIObject *pTargetAI = (pPipeUser && pPipeUser->GetAttentionTargetType() == AITARGET_VISUAL) ? pPipeUser->GetAttentionTarget() : 0;
			if (pTargetAI && pAI->IsHostile(pTargetAI, false)
				&& (pTargetAI->GetPos() - pEntity->GetWorldPos()).GetLengthSquared() < kPanicCloseDist * kPanicCloseDist)
			{
				StopPanic(pEntity, f, fear, now, "enemy close");
				return;
			}
			if (now < f.panicSignalTime || now - f.panicSignalTime >= kPanicHeartbeat)
			{
				f.panicSignalTime = now;
				SendFearSignal(pEntity, "CXP_FEAR_PANIC", fear);
			}
			return;
		}
		if (!enabled || threshold <= 0.0f || fear < threshold || InVehicle(pEntity))
			return;
		if (now >= f.panicEndTime && now - f.panicEndTime < kPanicRearm)
			return;
		if (now >= f.panicCheckTime && now - f.panicCheckTime < 0.5f)
			return;
		f.panicCheckTime = now;
		if (!PanicAllowed(pEntity))
			return;
		f.value = fear;
		f.time = now;
		f.panic = true;
		f.panicPeak = fear;
		f.panicSignalTime = now;
		f.hiding = true;
		f.hidePeak = max(f.hidePeak, fear);
		CryLogAlways("[CXP_AI] panic %s: fear %.0f", pEntity->GetName(), fear);
		SendFearSignal(pEntity, "CXP_FEAR_PANIC", fear);
	}

	// CXP_AI_8: лёгший труп не мешает живым. Трупы в моде втрое тяжелее (g_ragdollMassScale), сдвинуть их на бегу
	// нельзя, и солдаты о них спотыкались. Пули, взрывы и земля действуют на труп как раньше.
	// Если он снова летит (взрыв, бросок), столкновение с живыми возвращается.
	void UpdateCorpse(IEntity *pEntity, SCXPFear &f, float now)
	{
		if (now >= f.corpseCheck && now - f.corpseCheck < 0.25f)
			return;
		f.corpseCheck = now;
		IActor *pActor = g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(pEntity->GetId());
		IPhysicalEntity *pPhysics = pEntity->GetPhysics();
		if (!pActor || pActor->GetHealth() > 0 || !pPhysics || pPhysics->GetType() != PE_ARTICULATED)
			return;
		pe_status_dynamics dyn;
		if (!pPhysics->GetStatus(&dyn))
			return;
		float speed2 = dyn.v.GetLengthSquared();
		bool on = g_pGameCVars->g_cxpCorpseNoCollide != 0;
		if (on && !f.corpseNoCollide && speed2 < kCorpseRestSpeed * kCorpseRestSpeed)
		{
			pe_params_part pp;
			pp.flagsCond = geom_colltype_player;
			pp.flagsAND = ~geom_colltype_player;
			pPhysics->SetParams(&pp);
			f.corpseNoCollide = true;
		}
		else if (f.corpseNoCollide && (!on || speed2 > kCorpseFlySpeed * kCorpseFlySpeed))
		{
			pe_params_part pp;
			pp.flagsCond = geom_colltype_ray;
			pp.flagsOR = geom_colltype_player;
			pPhysics->SetParams(&pp);
			f.corpseNoCollide = false;
		}
	}

	// CXP_AI_9: огонь вслепую не вечный. Настройка сложности растягивает его в 40 раз (ai_RODCoverFireTimeMod),
	// и пулемётчик (10 с в описании оружия) поливал пустое место почти 7 минут. Отстреляв g_cxpAICoverFireMax
	// секунд, не видя цели, солдат прекращает огонь, пока снова её не увидит.
	void UpdateBlindFire(IEntity *pEntity, IPipeUser *pPipeUser, SCXPFear &f, bool sees, float now)
	{
		float maxTime = g_pGameCVars->g_cxpAICoverFireMax;
		if (sees || maxTime <= 0.0f)
		{
			// снова видит цель - сразу вернуть огонь: пайп станка сам включит его только на следующем круге, до 12 с
			if (f.blindFireMode != FIREMODE_OFF && !f.hiding && !f.panic && pPipeUser->GetFireMode() == FIREMODE_OFF)
				pPipeUser->SetFireMode(static_cast<EFireMode>(f.blindFireMode));
			f.blindFireMode = FIREMODE_OFF;
			f.blindFireStart = -1.0f;
			f.blindFireDone = false;
			return;
		}
		if (!f.blindFireDone)
		{
			bool shooting = now >= f.lastShotTime && now - f.lastShotTime < 1.0f;
			if (!shooting)
				f.blindFireStart = -1.0f;
			else if (f.blindFireStart < 0.0f || now < f.blindFireStart)
				f.blindFireStart = now;
			else if (now - f.blindFireStart >= maxTime)
			{
				f.blindFireDone = true;
				CryLogAlways("[CXP_AI] hold fire %s: fired for %.0f s at a spot he does not see", pEntity->GetName(), maxTime);
			}
		}
		if (f.blindFireDone)
		{
			EFireMode mode = pPipeUser->GetFireMode();
			if (mode == FIREMODE_BURST || mode == FIREMODE_CONTINUOUS || mode == FIREMODE_BURST_WHILE_MOVING || mode == FIREMODE_BURST_DRAWFIRE)
			{
				f.blindFireMode = mode;
				pPipeUser->SetFireMode(FIREMODE_OFF);
			}
		}
	}

	// CXP_AI_9: солдат уходит от опасности (граната, техника) - быстрый огонь ему не включаем.
	bool InAvoidBehaviour(IEntity *pEntity)
	{
		IScriptTable *pScript = pEntity->GetScriptTable();
		SmartScriptTable behaviour;
		const char *name = 0;
		return pScript && pScript->GetValue("Behaviour", behaviour) && behaviour->GetValue("Name", name) && name && strstr(name, "Avoid");
	}

	// CXP_AI_9: граната игрока рядом и на виду. Штатный сигнал движка доходит далеко не до всех (2 реакции на 13 гранат),
	// поэтому шлём тот же OnGrenadeDanger сами. Гранаты самих солдат в системе ИИ не регистрируются, их это не касается.
	// CXP coop: все гранаты игроков, а не только рядом с хостом; граната клиента регистрируется в ИИ в CSingle::NetShootEx.
	void UpdateGrenadeDanger(float now)
	{
		IAIObjectIter *pGrenades = gEnv->pAISystem->GetFirstAIObject(IAISystem::OBJFILTER_TYPE, AIOBJECT_GRENADE);
		if (!pGrenades)
			return;
		AutoAIObjectIter grenades(pGrenades);
		for (; grenades->GetObject(); grenades->Next())
		{
			Vec3 grenadePos = grenades->GetObject()->GetPos();
			IAIObjectIter *pSoldiers = gEnv->pAISystem->GetFirstAIObjectInRange(IAISystem::OBJFILTER_TYPE, AIOBJECT_PUPPET, grenadePos, kGrenadeDangerDist, false);
			if (!pSoldiers)
				continue;
			AutoAIObjectIter soldiers(pSoldiers);
			for (; soldiers->GetObject(); soldiers->Next())
			{
				IAIObject *pAI = soldiers->GetObject();
				IEntity *pEntity = pAI->GetEntity();
				if (!pEntity || !IsLivingSoldier(pEntity) || InVehicle(pEntity))
					continue;
				SCXPFear &f = s_fear[pEntity->GetId()];
				if (now >= f.grenadeTime && now - f.grenadeTime < kGrenadeRepeat)
					continue;
				Vec3 eye = pAI->GetPos();
				Vec3 delta = grenadePos - eye;
				float dist = delta.GetLength();
				if (dist > kGrenadeDangerDist)
					continue;
				ray_hit hit;
				if (gEnv->pPhysicalWorld->RayWorldIntersection(eye, delta, ent_static | ent_terrain, rwi_stop_at_pierceable | rwi_colltype_any, &hit, 1) > 0
					&& hit.dist < dist * 0.9f)
					continue;	// за стеной
				f.grenadeTime = now;
				IAISignalExtraData *pData = gEnv->pAISystem->CreateSignalExtraData();
				if (pData)
				{
					pData->point = grenadePos;
					pData->iValue = 1;
				}
				gEnv->pAISystem->SendSignal(SIGNALFILTER_SENDER, 1, "OnGrenadeDanger", pAI, pData);
			}
		}
	}

	// CXP_AI_7: быстрая реакция и поиск потерянной цели (каждый кадр, на солдат рядом с игроком).
	// Реакция: солдат видит врага ближе kSnapDist, а пайп держит огонь выключенным (бежит, меняет позу,
	// машет отряду рукой) - огонь включается сразу, а пайп продолжает своё.
	// Поиск: цели давно не видно, а солдат стоит - идёт к месту, где видел её последний раз.
	void UpdateReaction(IEntity *pEntity, SCXPFear &f, float now, IAIObject *pClientAI)
	{
		IAIObject *pAI = pEntity->GetAI();
		IPipeUser *pPipeUser = pAI->CastToIPipeUser();
		if (!pPipeUser || !pClientAI || !pAI->IsHostile(pClientAI, false) || InVehicle(pEntity))
			return;
		CActor *pActor = static_cast<CActor *>(g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(pEntity->GetId()));
		if (!pActor || pActor->GetHealth() <= 0 || pActor->IsFallen())
			return;
		IAIObject *pTargetAI = pPipeUser->GetAttentionTarget();
		bool sees = pTargetAI && pPipeUser->GetAttentionTargetType() == AITARGET_VISUAL
			&& pPipeUser->GetAttentionTargetThreat() == AITHREAT_AGGRESSIVE && pAI->IsHostile(pTargetAI, false);

		UpdateBlindFire(pEntity, pPipeUser, f, sees, now);	// CXP_AI_9: и у пулемётчиков на станке

		CItem *pItem = static_cast<CItem *>(pActor->GetCurrentItem());
		if (pItem && pItem->IsMounted())
			return;

		// CXP_AI_8: прямой огонь вблизи держится недолго, дальше снова обычные очереди
		if (f.killUntil > 0.0f && (!sees || now >= f.killUntil || now < f.killUntil - kCloseFireBurst))
		{
			if (pPipeUser->GetFireMode() == FIREMODE_KILL)
				pPipeUser->SetFireMode(FIREMODE_BURST);
			f.killUntil = 0.0f;
		}

		Vec3 pos = pEntity->GetWorldPos();
		if (now < f.idleSince || (pos - f.idlePos).GetLengthSquared() > kHuntIdleDist * kHuntIdleDist)
		{
			f.idlePos = pos;
			f.idleSince = now;
		}

		if (sees)
		{
			if (f.snapSeenTime < 0.0f || now < f.snapSeenTime)
			{
				f.snapDelay = (now >= f.snapSawAt && now - f.snapSawAt < kSnapFightMemory) ? kSnapAlert : kSnapSurprise;
				f.snapSeenTime = now;
			}
			f.snapSawAt = now;
			f.lastTargetPos = pTargetAI->GetPos();
			f.hasTargetPos = true;
			f.huntTries = 0;

			// CXP_AI_8: вблизи - режим прямого огня Crytek: без прицеливания и нарочных промахов
			float dist = (f.lastTargetPos - pos).GetLength();
			bool closeFire = g_pGameCVars->g_cxpAICloseFire > 0.0f && dist < g_pGameCVars->g_cxpAICloseFire;
			if (g_pGameCVars->g_cxpAISnapFire && !f.hiding && now - f.snapSeenTime >= f.snapDelay
				&& (now < f.lastShotTime || now - f.lastShotTime >= (closeFire ? kCloseFireGap : kSnapNoFire))
				&& (now < f.snapTime || now - f.snapTime >= kSnapRepeat))
			{
				EFireMode mode = pPipeUser->GetFireMode();
				bool idleMode = mode == FIREMODE_OFF || mode == FIREMODE_AIM;
				bool burstMode = mode == FIREMODE_BURST || mode == FIREMODE_BURST_WHILE_MOVING || mode == FIREMODE_BURST_DRAWFIRE;
				if ((idleMode || (closeFire && burstMode)) && dist < kSnapDist && !TargetCloaked(pTargetAI) && !InAvoidBehaviour(pEntity))
				{
					f.snapTime = now;
					if (closeFire)
						f.killUntil = now + kCloseFireBurst;
					pPipeUser->SetFireMode(closeFire ? FIREMODE_KILL : FIREMODE_BURST);
					if (g_pGameCVars->g_cxpAIDebugLog)
						CryLogAlways("[CXP_AI_T] %.1f %s: snap fire%s, %.0f m, %.1f s after seeing", now, pEntity->GetName(),
							closeFire ? " direct" : "", dist, now - f.snapSeenTime);
				}
			}
			// CXP_AI_8: связь - видит цель уже какое-то время, передаёт её место своим
			if (g_pGameCVars->g_cxpAIRadio && !f.panic && now - f.snapSeenTime >= kRadioAfter
				&& (now < f.radioTime || now - f.radioTime >= kRadioCooldown))
			{
				f.radioTime = now;
				ShareContact(pEntity, f.lastTargetPos, now);
			}
			return;
		}

		f.snapSeenTime = -1.0f;
		if (!g_pGameCVars->g_cxpAIHunt || f.hiding || !f.hasTargetPos || f.huntTries >= kHuntMaxTries)
			return;
		if (now < f.snapSawAt)	// загрузили сохранение: время ушло назад
		{
			f.hasTargetPos = false;
			return;
		}
		float lost = now - f.snapSawAt;
		if (lost < kHuntAfterLost || lost > kHuntMaxAge || now - f.idleSince < kHuntIdle)
			return;
		if (now >= f.huntTime && now - f.huntTime < kHuntCooldown)
			return;
		f.huntTime = now;
		++f.huntTries;
		pPipeUser->SetRefPointPos(f.lastTargetPos);
		SendSignalInt(pEntity, "CXP_HUNT", f.huntTries);
	}

	const char *StanceName(int stance)
	{
		switch (stance)
		{
		case STANCE_STAND: return "stand";
		case STANCE_CROUCH: return "crouch";
		case STANCE_PRONE: return "prone";
		case STANCE_RELAXED: return "relaxed";
		case STANCE_STEALTH: return "stealth";
		default: return "other";
		}
	}

	// Журнал поведения солдата (g_cxpAIDebugLog): 4 замера в секунду, строка - только когда что-то изменилось.
	void LogTimeline(IEntity *pEntity, SCXPFear &f, float fear, float now, const Vec3 &playerPos)
	{
		if (now >= f.dbgNext - 1.0f && now < f.dbgNext)
			return;
		f.dbgNext = now + 0.25f;
		const char *name = pEntity->GetName();
		IPipeUser *pPipeUser = pEntity->GetAI()->CastToIPipeUser();

		// видит ли цель
		bool sees = pPipeUser && pPipeUser->GetAttentionTargetType() == AITARGET_VISUAL;
		if (sees && !f.dbgSees)
		{
			f.dbgSees = true;
			f.dbgSeenTime = now;
			f.dbgFirstShot = false;
			CryLogAlways("[CXP_AI_T] %.1f %s: sees the target, %.0f m from you, fear %.0f", now, name, (pEntity->GetWorldPos() - playerPos).GetLength(), fear);
		}
		else if (!sees && f.dbgSees)
		{
			f.dbgSees = false;
			CryLogAlways("[CXP_AI_T] %.1f %s: lost the target after %.1f s", now, name, now - f.dbgSeenTime);
		}

		// решение: сменился пайп (номер; имена пайпов знает только закрытая часть движка)
		int pipe = pPipeUser ? pPipeUser->GetGoalPipeId() : 0;
		if (pipe != f.dbgPipe)
		{
			if (f.dbgPipe != 0)
				CryLogAlways("[CXP_AI_T] %.1f %s: new decision (pipe #%d), the previous one lasted %.1f s", now, name, pipe, now - f.dbgPipeTime);
			f.dbgPipe = pipe;
			f.dbgPipeTime = now;
		}

		// очередь кончилась (начало и выстрелы считает OnShotFired)
		if (f.dbgFiring && now - f.dbgLastShot > 1.0f)
		{
			f.dbgFiring = false;
			CryLogAlways("[CXP_AI_T] %.1f %s: stopped firing, %d shots in %.1f s", now, name, f.dbgShots, f.dbgLastShot - f.dbgFireStart);
		}

		// бег: скорость по земле и поза
		float speed = 0.0f;
		if (IPhysicalEntity *pPhysics = pEntity->GetPhysics())
		{
			pe_status_dynamics dyn;
			if (pPhysics->GetStatus(&dyn))
				speed = Vec2(dyn.v.x, dyn.v.y).GetLength();
		}
		CActor *pActor = static_cast<CActor *>(g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(pEntity->GetId()));
		int stance = pActor ? (int)pActor->GetStance() : -1;
		bool moving = speed > 0.8f;
		if (moving && !f.dbgMoving)
		{
			f.dbgMoving = true;
			f.dbgMoveLogged = false;
			f.dbgMoveStart = now;
			f.dbgMaxSpeed = 0.0f;
			f.dbgSpeedSum = 0.0f;
			f.dbgSpeedN = 0;
		}
		if (moving)
		{
			f.dbgMaxSpeed = max(f.dbgMaxSpeed, speed);
			f.dbgSpeedSum += speed;
			++f.dbgSpeedN;
		}
		if (f.dbgMoving && (!moving || (!f.dbgMoveLogged && now - f.dbgMoveStart >= 3.0f)))
		{
			float t = now - f.dbgMoveStart;
			if (t >= 0.5f)
				CryLogAlways("[CXP_AI_T] %.1f %s: %s %.1f s, average %.1f m/s, top %.1f m/s, %s", now, name, moving ? "running for" : "moved",
					t, f.dbgSpeedN ? f.dbgSpeedSum / f.dbgSpeedN : 0.0f, f.dbgMaxSpeed, StanceName(stance));
			if (moving)
				f.dbgMoveLogged = true;
			else
				f.dbgMoving = false;
		}
		if (stance != f.dbgStance)
		{
			if (f.dbgStance != -2)
				CryLogAlways("[CXP_AI_T] %.1f %s: stance %s -> %s", now, name, StanceName(f.dbgStance), StanceName(stance));
			f.dbgStance = stance;
		}
	}

	// Расстояние от точки p до отрезка: начало a, единичное направление dir, длина len.
	float DistanceToSegment(const Vec3 &p, const Vec3 &a, const Vec3 &dir, float len)
	{
		float t = (p - a).Dot(dir);
		t = t < 0.0f ? 0.0f : (t > len ? len : t);
		return (p - (a + dir * t)).GetLength();
	}

	// CXP coop: живые игроки этой игры - хост и все подключившиеся (в одиночной игре один). Все они
	// есть в системе ИИ на сервере (CoopAI: AI.RegisterWithAI для каждого игрока).
	struct SCXPPlayer
	{
		IEntity *pEntity;
		IAIObject *pAI;
		Vec3 pos;
	};

	void CollectPlayers(std::vector<SCXPPlayer> &out)
	{
		out.clear();
		IAIObjectIter *pIt = gEnv->pAISystem ? gEnv->pAISystem->GetFirstAIObject(IAISystem::OBJFILTER_TYPE, AIOBJECT_PLAYER) : 0;
		if (!pIt)
			return;
		IActorSystem *pActors = g_pGame->GetIGameFramework()->GetIActorSystem();
		AutoAIObjectIter it(pIt);
		for (; it->GetObject(); it->Next())
		{
			IAIObject *pAI = it->GetObject();
			IEntity *pEntity = pAI->GetEntity();
			IActor *pActor = pEntity ? pActors->GetActor(pEntity->GetId()) : 0;
			if (!pActor || !pActor->IsPlayer() || pActor->GetHealth() <= 0)
				continue;
			SCXPPlayer player;
			player.pEntity = pEntity;
			player.pAI = pAI;
			player.pos = pEntity->GetWorldPos();
			out.push_back(player);
		}
	}

	// CXP coop: ближайший живой игрок не дальше maxDist (0 - таких нет)
	const SCXPPlayer *NearestPlayer(const std::vector<SCXPPlayer> &players, const Vec3 &pos, float maxDist)
	{
		const SCXPPlayer *pBest = 0;
		float best = maxDist * maxDist;
		for (size_t i = 0; i < players.size(); ++i)
		{
			const float d2 = (players[i].pos - pos).GetLengthSquared();
			if (d2 <= best)
			{
				best = d2;
				pBest = &players[i];
			}
		}
		return pBest;
	}
}

//------------------------------------------------------------------------
void CXPAIFear::OnBulletPassed(EntityId shooterId, const Vec3 &pos, const Vec3 &dir, const Vec3 &probableHit, float damage)
{
	if (!FearEnabled() || !gEnv->pAISystem)
		return;
	IEntity *pShooter = gEnv->pEntitySystem->GetEntity(shooterId);
	IAIObject *pShooterAI = pShooter ? pShooter->GetAI() : 0;
	if (!pShooterAI)
		return;

	Vec3 d = dir.GetNormalizedSafe(Vec3(0, 1, 0));
	float len = probableHit.IsZero() ? 0.0f : (probableHit - pos).GetLength();
	if (len < 1.0f || len > 300.0f)
		len = 300.0f;
	Vec3 mid = pos + d * (len * 0.5f);
	float now = Now();

	IAIObjectIter *pIt = gEnv->pAISystem->GetFirstAIObjectInRange(IAISystem::OBJFILTER_TYPE, AIOBJECT_PUPPET, mid, len * 0.5f + kBulletNearDist, false);
	if (!pIt)
		return;
	AutoAIObjectIter it(pIt);
	for (; it->GetObject(); it->Next())
	{
		IAIObject *pAI = it->GetObject();
		IEntity *pEntity = pAI->GetEntity();
		if (!pEntity || pEntity == pShooter || !IsLivingSoldier(pEntity) || !pAI->IsHostile(pShooterAI))
			continue;

		float dist = DistanceToSegment(pEntity->GetWorldPos() + Vec3(0, 0, 1.2f), pos, d, len);
		if (dist > kBulletNearDist)
			continue;

		SCXPFear &f = s_fear[pEntity->GetId()];
		if (now < f.bulletWindow || now - f.bulletWindow > 1.0f)
		{
			f.bulletWindow = now;
			f.bulletAdded = 0.0f;
		}
		bool direct = dist < kBulletCloseDist;
		// чем больнее пуля (урон её режима), тем страшнее: пистолет до x0,5, автомат около x1, снайперка и гаусс до x3
		float damageScale = clamp_tpl(damage / kBulletDamageRef, 0.5f, 3.0f);
		float amount = min((direct ? kBulletClose : kBulletNear) * damageScale, kBulletPerSecond - f.bulletAdded);
		if (amount <= 0.0f)
			continue;
		f.bulletAdded += amount;
		bool seen = SeesShooter(pAI, pShooterAI);
		if (!seen)
			amount *= UnseenScale();
		if (direct)
			AddFear(pEntity, amount, seen ? "fire at him" : "fire at him, shooter not seen");
		else
			AddIndirectFear(pEntity, amount, seen ? "bullets nearby" : "bullets nearby, shooter not seen");
	}
}

//------------------------------------------------------------------------
void CXPAIFear::OnActorHit(EntityId targetId, EntityId shooterId, float healthBefore, float healthAfter, float maxHealth)
{
	if (!FearEnabled() || healthBefore <= 0.0f)
		return;
	IEntity *pTarget = gEnv->pEntitySystem->GetEntity(targetId);
	if (!IsSoldierClass(pTarget))
		return;

	// Ранение самого солдата.
	float damage = healthBefore - healthAfter;
	if (damage > 0.0f && healthAfter > 0.0f && shooterId != targetId && IsLivingSoldier(pTarget))
	{
		float amount = min(kWoundMax, kWoundBase + kWoundPerHealth * damage / max(1.0f, maxHealth));
		IEntity *pShooter = shooterId ? gEnv->pEntitySystem->GetEntity(shooterId) : 0;
		if (pShooter && pShooter->GetAI() && !SeesShooter(pTarget->GetAI(), pShooter->GetAI()))
			AddFear(pTarget, amount * UnseenScale(), "wounded, shooter not seen");
		else
			AddFear(pTarget, amount, "wounded");
	}

	// Гибель: страшно товарищам рядом.
	if (healthAfter > 0.0f || !gEnv->pAISystem)
		return;
	IAIObject *pTargetAI = pTarget->GetAI();
	IEntity *pKiller = shooterId ? gEnv->pEntitySystem->GetEntity(shooterId) : 0;
	IAIObject *pKillerAI = pKiller ? pKiller->GetAI() : 0;
	Vec3 at = pTarget->GetWorldPos();
	IAIObjectIter *pIt = gEnv->pAISystem->GetFirstAIObjectInRange(IAISystem::OBJFILTER_TYPE, AIOBJECT_PUPPET, at, kComradeNearDist, false);
	if (!pIt)
		return;
	AutoAIObjectIter it(pIt);
	for (; it->GetObject(); it->Next())
	{
		IAIObject *pAI = it->GetObject();
		IEntity *pEntity = pAI->GetEntity();
		if (!pEntity || pEntity == pTarget || !IsLivingSoldier(pEntity))
			continue;
		if (pTargetAI && pAI->IsHostile(pTargetAI, false))
			continue; // погиб враг, а не товарищ
		float dist = (pEntity->GetWorldPos() - at).GetLength();
		if (dist > kComradeNearDist)
			continue;
		// убийцу не видно (снайпер, из кустов) - вдвое страшнее
		bool seen = pKillerAI && SeesShooter(pAI, pKillerAI);
		float scale = seen ? 1.0f : UnseenScale();
		if (dist < kComradeCloseDist)
			AddFear(pEntity, kComradeClose * scale, seen ? "comrade killed close by" : "comrade killed close by, killer not seen");
		else
			AddIndirectFear(pEntity, kComradeNear * scale, seen ? "comrade killed" : "comrade killed, killer not seen");
	}
}

//------------------------------------------------------------------------
void CXPAIFear::OnExplosion(const Vec3 &pos, float radius, EntityId shooterId)
{
	if (!FearEnabled() || !gEnv->pAISystem || radius < 0.5f)
		return;
	IAIObjectIter *pIt = gEnv->pAISystem->GetFirstAIObjectInRange(IAISystem::OBJFILTER_TYPE, AIOBJECT_PUPPET, pos, kExplosionNearDist, false);
	if (!pIt)
		return;
	AutoAIObjectIter it(pIt);
	IEntity *pShooter = shooterId ? gEnv->pEntitySystem->GetEntity(shooterId) : 0;
	IAIObject *pShooterAI = pShooter ? pShooter->GetAI() : 0;
	for (; it->GetObject(); it->Next())
	{
		IAIObject *pAI = it->GetObject();
		IEntity *pEntity = pAI->GetEntity();
		if (!IsLivingSoldier(pEntity))
			continue;
		// своя граната и взрывы своих не пугают
		if (pShooter && (pShooter == pEntity || (pShooterAI && !pAI->IsHostile(pShooterAI, false))))
			continue;
		float dist = (pEntity->GetWorldPos() - pos).GetLength();
		if (dist > kExplosionNearDist)
			continue;
		if (dist < kExplosionCloseDist)
			AddFear(pEntity, kExplosionClose, "explosion close by");
		else
			AddIndirectFear(pEntity, kExplosionNear, "explosion nearby");
	}
}

//------------------------------------------------------------------------
float CXPAIFear::GetSpread(IEntity *pShooter, IEntity *pWeapon)
{
	if (!gEnv->bServer || !g_pGameCVars || !IsLivingSoldier(pShooter) || InVehicle(pShooter))
		return 0.0f;
	// CXP_AI_7: ошибка прицела в градусах. Промах Crytek задан в метрах: вблизи это огромный угол,
	// со 100 м почти ноль. Постоянный угол даёт наоборот: вблизи попадает, издали рассеивается.
	float spread = max(0.0f, g_pGameCVars->g_cxpAIAimError) * AimScale(pWeapon);
	if (FearEnabled() && g_pGameCVars->g_cxpAIFearSpread > 0.0f)
	{
		TCXPFearMap::iterator it = s_fear.find(pShooter->GetId());
		if (it != s_fear.end())
			spread += g_pGameCVars->g_cxpAIFearSpread * CurrentFear(it->second, Now()) / 100.0f;
	}
	return spread;
}

//------------------------------------------------------------------------
bool CXPAIFear::ApplyCloseAim(IEntity *pShooter, Vec3 &outTarget)
{
	if (!gEnv->bServer || !g_pGameCVars || g_pGameCVars->g_cxpAICloseAim <= 0.0f || !IsLivingSoldier(pShooter) || InVehicle(pShooter))
		return false;
	IAIObject *pAI = pShooter->GetAI();
	IPipeUser *pPipeUser = pAI->CastToIPipeUser();
	if (!pPipeUser || pPipeUser->GetAttentionTargetType() != AITARGET_VISUAL)
		return false;
	IAIObject *pTargetAI = pPipeUser->GetAttentionTarget();
	IEntity *pTarget = pTargetAI ? pTargetAI->GetEntity() : 0;
	if (!pTarget || !pAI->IsHostile(pTargetAI, false))
		return false;
	IActor *pActor = g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(pTarget->GetId());
	if (!pActor || pActor->GetHealth() <= 0 || pActor->GetLinkedVehicle())
		return false;
	Vec3 feet = pTarget->GetWorldPos();
	Vec3 eye = feet + Vec3(0, 0, 1.6f);
	if (IMovementController *pMC = pActor->GetMovementController())
	{
		SMovementState ms;
		pMC->GetMovementState(ms);
		eye = ms.eyePosition;
	}
	Vec3 chest = feet + (eye - feet) * 0.7f;
	if ((chest - pShooter->GetWorldPos()).GetLengthSquared() > g_pGameCVars->g_cxpAICloseAim * g_pGameCVars->g_cxpAICloseAim)
		return false;
	outTarget = chest;
	return true;
}

//------------------------------------------------------------------------
bool CXPAIFear::ApplyAreaFire(IEntity *pShooter, const Vec3 &fireTarget, Vec3 &outTarget)
{
	if (!gEnv->bServer || !g_pGameCVars || g_pGameCVars->g_cxpAIAreaFire <= 0.0f || fireTarget.IsZero() || !IsLivingSoldier(pShooter))
		return false;
	IPipeUser *pPipeUser = pShooter->GetAI()->CastToIPipeUser();
	if (!pPipeUser)
		return false;

	SCXPFear &f = s_fear[pShooter->GetId()];
	float now = Now();
	if (now < f.lastSeenTime) // загрузили сохранение
		f.lastSeenTime = -1.0f;

	EAITargetType type = pPipeUser->GetAttentionTargetType();
	if (type == AITARGET_VISUAL)
	{
		f.lastSeenTime = now;
		f.areaFireLogged = false;
		f.areaFireStart = -1.0f;
		return false;
	}
	if (type != AITARGET_MEMORY && type != AITARGET_SOUND)
		return false;
	if (f.areaFireStart < 0.0f || now < f.areaFireStart)
		f.areaFireStart = now;

	// круг растёт со временем после потери цели; точка - равномерно по площади круга
	float lost = f.lastSeenTime >= 0.0f ? now - f.lastSeenTime : 0.0f;
	float radius = min(g_pGameCVars->g_cxpAIAreaFire, kAreaFireStart + max(0.0f, g_pGameCVars->g_cxpAIAreaFireGrow) * lost);
	// вблизи знают, где ты: круг не больше десятой части расстояния (3 м - 0,3 м, 30 м - 3 м)
	radius = min(radius, 0.1f * (fireTarget - pShooter->GetWorldPos()).GetLength());
	float r = radius * sqrtf(Random());
	float a = gf_PI2 * Random();
	outTarget = fireTarget + Vec3(r * cosf(a), r * sinf(a), (Random() - 0.5f) * min(radius, 2.0f) * 0.5f);

	if (!f.areaFireLogged)
	{
		f.areaFireLogged = true;
		CryLogAlways("[CXP_AI] area fire %s: target %s %.1f s ago, circle %.1f m now, up to %.1f m", pShooter->GetName(),
			type == AITARGET_SOUND ? "heard" : "lost", lost, radius, g_pGameCVars->g_cxpAIAreaFire);
	}
	return true;
}

//------------------------------------------------------------------------
void CXPAIFear::Update()
{
	if (!gEnv->pEntitySystem || !g_pGameCVars)
		return;
	bool draw = g_pGameCVars->g_cxpAIFearDebug != 0 && gEnv->pRenderer;
	bool enabled = FearEnabled();
	float threshold = HideThreshold();
	float now = Now();
	for (TCXPFearMap::iterator it = s_fear.begin(); it != s_fear.end(); )
	{
		IEntity *pEntity = gEnv->pEntitySystem->GetEntity(it->first);
		if (!pEntity)
		{
			s_fear.erase(it++);
			continue;
		}
		SCXPFear &f = it->second;
		if (!IsLivingSoldier(pEntity))
		{
			f.hiding = false;
			f.panic = false;
			UpdateCorpse(pEntity, f, now);	// CXP_AI_8: лёгший труп не мешает живым
			++it;
			continue;
		}
		float fear = CurrentFear(f, now);

		// когда солдат последний раз видел свою цель - для огня по площади
		IPipeUser *pPipeUser = pEntity->GetAI()->CastToIPipeUser();
		if (pPipeUser && pPipeUser->GetAttentionTargetType() == AITARGET_VISUAL)
		{
			f.lastSeenTime = now;
			f.areaFireLogged = false;
			f.areaFireStart = -1.0f;
		}

		// обход: kFlankAfter секунд бьёт по месту, где цели уже не видно - сменить позицию левее или правее
		// цели (половина солдат влево, половина вправо), не чаще раза в kFlankCooldown секунд; напуганные не обходят
		if (g_pGameCVars->g_cxpAIFlank && !f.hiding && f.areaFireStart >= 0.0f && now - f.areaFireStart >= kFlankAfter
			&& (now < f.flankTime || now - f.flankTime >= kFlankCooldown))
		{
			f.flankTime = now;
			f.areaFireStart = -1.0f;
			int side = (it->first & 1) ? 1 : 2;
			CryLogAlways("[CXP_AI] flank %s: suppressed the spot for %.0f s - outflank on the %s", pEntity->GetName(), kFlankAfter, side == 1 ? "left" : "right");
			SendSignalInt(pEntity, "CXP_FLANK", side);
		}

		// укрытие от страха: страх упал ниже половины порога (или укрытие выключили) - назад в бой,
		// иначе раз в kHideRepeat секунд напомнить (если его пайп чем-то сбили)
		UpdatePanic(pEntity, f, fear, now, enabled);	// CXP_AI_8
		if (f.hiding && !f.panic)
		{
			if (!enabled || threshold <= 0.0f || fear < threshold * 0.5f || fear < f.hidePeak - kCalmDrop)
			{
				f.hiding = false;
				f.calmTime = now;
				CryLogAlways("[CXP_AI] fear %s: %.0f - calm signal", pEntity->GetName(), fear);
				SendFearSignal(pEntity, "CXP_FEAR_CALM", fear);
			}
			else if (now - f.hideSignalTime >= kHideRepeat || now < f.hideSignalTime)
			{
				f.hideSignalTime = now;
				SendFearSignal(pEntity, "CXP_FEAR_HIDE", fear);
			}
		}

		++it;
	}

	// g_cxpAIFearDebug 1: короткие подписи у прицела и рядом; 2: подробные над всеми ближе kDebugDrawDist;
	// g_cxpAIDebugLog 1: журнал их поведения [CXP_AI_T]
	bool log = g_pGameCVars->g_cxpAIDebugLog != 0;
	bool react = g_pGameCVars->g_cxpAISnapFire != 0 || g_pGameCVars->g_cxpAIHunt != 0 || g_pGameCVars->g_cxpAIRadio != 0
		|| g_pGameCVars->g_cxpAICoverFireMax > 0.0f || g_pGameCVars->g_cxpAIGrenadeDodge != 0;	// CXP_AI_7..9
	if ((!draw && !log && !react) || !gEnv->pAISystem)
		return;
	// CXP coop: солдаты рядом с ЛЮБЫМ живым игроком, враждебность - к ближайшему из них (в соло это один игрок)
	static std::vector<SCXPPlayer> s_players;
	CollectPlayers(s_players);
	if (s_players.empty())
		return;
	// не во время роликов (вступление острова и т.п.)
	IViewSystem *pViewSystem = g_pGame->GetIGameFramework()->GetIViewSystem();
	if (pViewSystem && pViewSystem->IsPlayingCutScene())
		return;
	if (g_pGameCVars->g_cxpAIGrenadeDodge)
		UpdateGrenadeDanger(now);	// CXP_AI_9
	const float soldierRange = (log || react) ? kDebugLogDist : kDebugDrawDist;
	IAIObjectIter *pIt = gEnv->pAISystem->GetFirstAIObject(IAISystem::OBJFILTER_TYPE, AIOBJECT_PUPPET);
	if (!pIt)
		return;
	AutoAIObjectIter ai(pIt);
	for (; ai->GetObject(); ai->Next())
	{
		IEntity *pEntity = ai->GetObject()->GetEntity();
		if (!IsLivingSoldier(pEntity))
			continue;
		const SCXPPlayer *pNearest = NearestPlayer(s_players, pEntity->GetWorldPos(), soldierRange);
		if (!pNearest)
			continue;
		SCXPFear &f = s_fear[pEntity->GetId()];
		float fear = CurrentFear(f, now);
		if (react)
			UpdateReaction(pEntity, f, now, pNearest->pAI);
		if (log)
			LogTimeline(pEntity, f, fear, now, pNearest->pos);
		if (!draw)
			continue;
		// Режим 1: коротко и только у прицела или рядом, чтобы толпа подписей не закрывала бой.
		// Число - страх, H - укрывается, F - обходит с фланга (6 с после сигнала), A - бьёт по площади.
		const CCamera &cam = GetISystem()->GetViewCamera();
		Vec3 toSoldier = pEntity->GetWorldPos() + Vec3(0, 0, 1.5f) - cam.GetPosition();
		float dist = toSoldier.GetLength();
		if (dist > kDebugDrawDist || dist < 0.01f)
			continue;
		if (g_pGameCVars->g_cxpAIFearDebug == 1)
		{
			if (dist > kDebugNearDist && (cam.GetViewdir() | (toSoldier / dist)) < kDebugCrossCos)
				continue;
			gEnv->pRenderer->DrawLabel(pEntity->GetWorldPos() + Vec3(0, 0, 2.1f), 1.0f, "%.0f%s%s%s", fear, f.hiding ? " H" : "",
				now - f.flankTime < 6.0f ? " F" : "", f.areaFireStart >= 0.0f ? " A" : "");
			continue;
		}
		float support = Support(pEntity, f, now);
		gEnv->pRenderer->DrawLabel(pEntity->GetWorldPos() + Vec3(0, 0, 2.2f), 1.4f, "fear %.0f  spread %.1f  support x%.1f%s", fear,
			g_pGameCVars->g_cxpAIFearSpread * fear / 100.0f, support, f.hiding ? "  HIDE" : "");
	}
}

//------------------------------------------------------------------------
void CXPAIFear::OnShotFired(EntityId shooterId)
{
	if (!g_pGameCVars || !gEnv->bServer || !gEnv->pEntitySystem)
		return;
	IEntity *pShooter = gEnv->pEntitySystem->GetEntity(shooterId);
	if (!IsLivingSoldier(pShooter))
		return;
	s_fear[shooterId].lastShotTime = Now();	// CXP_AI_7: быстрая реакция - стрелял ли только что
	if (!g_pGameCVars->g_cxpAIDebugLog)
		return;
	// CXP coop: журнал - по солдатам рядом с любым живым игроком
	static std::vector<SCXPPlayer> s_shotPlayers;
	CollectPlayers(s_shotPlayers);
	if (!NearestPlayer(s_shotPlayers, pShooter->GetWorldPos(), kDebugDrawDist))
		return;
	SCXPFear &f = s_fear[shooterId];
	float now = Now();
	if (!f.dbgFiring)
	{
		f.dbgFiring = true;
		f.dbgFireStart = now;
		f.dbgShots = 0;
		if (f.dbgSees && !f.dbgFirstShot)
		{
			f.dbgFirstShot = true;
			CryLogAlways("[CXP_AI_T] %.1f %s: opened fire %.1f s after seeing the target", now, pShooter->GetName(), now - f.dbgSeenTime);
		}
		else
			CryLogAlways("[CXP_AI_T] %.1f %s: opened fire%s", now, pShooter->GetName(), f.dbgSees ? "" : " (target not visible)");
	}
	++f.dbgShots;
	f.dbgLastShot = now;
}

//------------------------------------------------------------------------
void CXPAIFear::Reset()
{
	s_fear.clear();
}
