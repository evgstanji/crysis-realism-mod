// CXP: страх солдат ИИ (шаг 3 правок ИИ, 20.11.2026).
//
// Разброс от страха. У каждого солдата (класс сущности Grunt: корейцы и свои морпехи) свой страх
// 0..100. Он растёт от вражеских пуль, пролетевших рядом, от ранений, от гибели товарищей рядом и
// от взрывов, а спадает вдвое за g_cxpAIFearHalfLife секунд. Пули и ранения от стрелка, которого
// солдат сейчас не видит, пугают в g_cxpAIFearUnseen раз сильнее. Разброс выстрелов солдата - от
// нуля у спокойного до g_cxpAIFearSpread градусов при страхе 100. У ИИ Crytek разброс оружия всегда
// ноль: промахи ему делает сама система ИИ, поэтому очередь и шла "в одну точку".
//
// Поддержка своих. Прямое (пуля ближе 1,5 м, ранение, взрыв ближе 8 м) бьёт в полную силу. Косвенное
// (пули в 1,5-4 м, взрывы в 8-20 м, гибель товарищей) делится на поддержку: 1 + 0,15 за солдата ближе
// 15 м (до 6) + 0,4 за нанокостюм ближе 25 м (до 2) + 0,75 за живую технику своих ближе 30 м (до 2).
// Выключить: g_cxpAIFearSupport 0.
//
// Укрытие от страха. Когда страх поднимается до g_cxpAIFearHide, солдату приходит сигнал ИИ
// CXP_FEAR_HIDE (и повторно раз в 5 с, пока страх высокий): Lua (AI_Utils:CXP_FearHide, пайп
// cxp_fear_hide) уводит его в ближайшее укрытие, кладёт и держит там. Когда страх опускается ниже
// половины порога, приходит CXP_FEAR_CALM - солдат возвращается в бой.
//
// Огонь по площади. Когда солдат стреляет по цели, которую сейчас не видит (по месту, где видел её
// последний раз, или на звук), каждая пуля летит в случайную точку круга вокруг этого места. Круг
// начинается с 1 м и растёт на g_cxpAIAreaFireGrow м/с, но не больше g_cxpAIAreaFire м.
//
// Пакет 4: страх пули растёт с её уроном (x0,5..x3 от урона 80); в технике страха нет; свои и собственные
// взрывы не пугают; гибель товарища от невидимого стрелка пугает вдвое; укрытие снимается, когда страх
// упал на 30 от пика или ниже половины порога, и 6 с после этого не включается снова.
//
// Журнал поведения (g_cxpAIDebugLog 1): по солдатам ближе 80 м к игроку - когда увидел и потерял цель,
// через сколько открыл огонь, смена решения (номер пайпа), очереди, бег (скорость), поза: строки [CXP_AI_T].
//
// Всё считается только на сервере. В сейв не пишется: после загрузки все солдаты спокойны.
// CXP coop: страх и реакции считает хост для солдат рядом с любым живым игроком; выстрелы, пролёты пуль и
// гранаты подключившихся игроков приходят из CSingle::NetShootEx и CShotgun::NetShootEx, попадания - через
// CGameRules::ServerHit, взрывы - через ClientExplosion на сервере.
// Переключатели: g_cxpAIFear 0/1, g_cxpAIFearHide 0 (без укрытия) или порог, g_cxpAIAreaFire 0 (выкл.)
// или радиус; g_cxpAIFearDebug 1 - числа над солдатами.
#ifndef __CXPAIFEAR_H__
#define __CXPAIFEAR_H__

#pragma once

struct IEntity;

namespace CXPAIFear
{
	// События (сервер).
	// Пуля пролетела от pos по dir до probableHit (ноль - до конца дальности); shooterId - стрелок.
	void OnBulletPassed(EntityId shooterId, const Vec3 &pos, const Vec3 &dir, const Vec3 &probableHit, float damage);
	// Попадание по актёру: здоровье до и после обработки попадания.
	void OnActorHit(EntityId targetId, EntityId shooterId, float healthBefore, float healthAfter, float maxHealth);
	// Выстрел ИИ (для журнала поведения g_cxpAIDebugLog).
	void OnShotFired(EntityId shooterId);
	// Взрыв.
	void OnExplosion(const Vec3 &pos, float radius, EntityId shooterId);

	// Оружие ИИ.
	// Добавка к разбросу от страха стрелка, градусы (полная ширина); 0 - не солдат или страх выключен.
	float GetSpread(IEntity *pShooter, IEntity *pWeapon = 0);
	// Огонь по площади: true и новая точка прицела в outTarget, если стрелок бьёт по цели, которую не видит.
	bool ApplyAreaFire(IEntity *pShooter, const Vec3 &fireTarget, Vec3 &outTarget);
	// CXP_AI_7: вблизи (g_cxpAICloseAim) солдат целит прямо в корпус видимой цели, без промаха Crytek в метрах
	bool ApplyCloseAim(IEntity *pShooter, Vec3 &outTarget);
	// A held sniper shot uses the visible target. ZERO means hold fire.
	bool GetSniperAim(IEntity *pShooter, Vec3 &outTarget, EntityId &outTargetId);
	void LogSniperHold(IEntity *pShooter, const char *reason);

	// Каждый кадр (сервер): укрытие от страха (сигналы), числа над солдатами при g_cxpAIFearDebug 1,
	// уборка удалённых сущностей.
	void Update();
	// Новый уровень: забыть всех.
	void Reset();
}

#endif
