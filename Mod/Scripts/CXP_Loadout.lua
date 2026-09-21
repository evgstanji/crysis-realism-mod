-- =====================================================================
-- Изолированный модуль веса снаряжения и производимого игроком шума
--
-- Что делает:
--   1. Считает суммарный вес носимого арсенала (по таблице Weights).
--   2. Замедляет игрока в зависимости от веса (через cvar g_walkMultiplier).
--      Режим СИЛЫ (POWER) "списывает" часть веса - в нём ходить легче.
--   3. Генерирует слышимый ИИ шум (AI.SoundEvent) в зависимости от
--      скорости движения и веса: быстрее бежишь / больше несёшь - дальше слышно.
--   4. Учитывает вес патронов и гранат (таблица AmmoWeights).
--   5. Понижает высоту прыжка с ростом веса (gameParams.jumpHeight).
--   6. Вес ускоряет расход энергии в режиме СКОРОСТИ (хук в CXP_SuitLogic),
--      а прыжок в режиме СИЛЫ дополнительно тратит энергию (хук в BasicActor).
--
-- Подключение:
--   player.lua     -> Script.ReloadScript + CXP_Loadout:Update(self, frameTime)
--   BasicActor.lua -> событие "jumped" -> CXP_Loadout:OnJump(self)
--   CXP_SuitLogic  -> расход SPEED умножается на CXP_Loadout:GetSpeedDrainMult()
-- =====================================================================

CXP_Loadout = {
	-- Все балансные переменные вынесены сюда для удобной настройки
	Config = {
		DEBUG = false, -- true = писать в лог вес/множитель скорости/радиус шума

		-- Как часто (сек) пересчитывать содержимое инвентаря.
		-- Каждый кадр не нужно: оружие не появляется чаще, чем раз в полсекунды.
		POLL_PERIOD = 0.5,

		-- -------------------------------------------------------------
		-- ВЕС ПРЕДМЕТОВ (кг). Ключ = имя класса предмета (name="..." в XML предмета).
		-- Предмета нет в таблице = вес 0 (кулаки, бинокль можно не указывать).
		-- Учитывается количество: два SOCOM'а весят вдвое больше одного.
		-- -------------------------------------------------------------
		Weights = {
			-- Пистолеты
			SOCOM       = 1.2,
			DualSOCOM   = 2.4,

			-- Лёгкое автоматическое
			SMG         = 3.5,

			-- Штурмовые винтовки
			FY71        = 4.3,
			SCAR        = 4.9,

			-- Тяжёлое / специальное
			Shotgun     = 5.7,
			DSG1        = 6.5, -- снайперская винтовка
			GaussRifle  = 7.4,
			Hurricane   = 10.0, -- пулемёт
			LAW         = 9.5, -- ракетница
			TACGun      = 15.0,

			-- Взрывчатка и снаряжение
			C4          = 2.0,
			Claymore    = 2.0,
			AVMine      = 3.0,
			Detonator   = 0.3,
			RepairKit   = 2.0,
			RadarKit    = 1.0,
			LockpickKit = 0.5,
			NightVision = 0.4,
		},

		-- -------------------------------------------------------------
		-- ВЕС БОЕЗАПАСА (кг ЗА ШТУКУ). Ключ = имя класса патрона
		-- (name="..." в XML патрона, в нижнем регистре - как в ammoCapacity).
		-- Гранаты в Crysis - тоже "патроны" (explosivegrenade и т.д.), так что
		-- подсумок гранат учитывается здесь же.
		-- Считается запас в инвентаре; патроны в магазине ствола не считаются
		-- (движок отдаёт их отдельно, погрешность в один магазин - несущественна).
		-- -------------------------------------------------------------
		AmmoWeights = {
			-- Патроны (за штуку)
			-- bullet            = 0.012, -- SCAR 5.56
			-- fybullet          = 0.017, -- FY71 7.62
			-- incendiarybullet  = 0.017,
			-- smgbullet         = 0.012,
			-- lightbullet       = 0.009, -- пистолетные
			-- shotgunshell      = 0.045,
			-- sniperbullet      = 0.12, -- крупный калибр DSG1
			-- gaussbullet       = 0.10,
			-- hurricanebullet   = 0.025, -- лента пулемёта: полный запас 400 шт = 10 кг!
			-- tacbullet         = 0.06,
			-- tagbullet         = 0.01,
			-- rubberbullet      = 0.01,

			-- Гранаты подсумка
			explosivegrenade  = 0.45,
			flashbang         = 0.25,
			smokegrenade      = 0.35,
			empgrenade        = 0.35,
			scargrenade       = 0.23, -- 40мм для подствольника

			-- Ракеты и заряды (вес САМОГО заряда; девайс - в Weights выше)
			rocket            = 2.5,
			c4explosive       = 0.5,
			claymoreexplosive = 1.0,
			avexplosive       = 1.5,
			tacgunprojectile  = 4.0,
		},

		-- -------------------------------------------------------------
		-- ВЛИЯНИЕ ВЕСА НА СКОРОСТЬ
		-- Формула:
		--   эффВес  = максимум(0, суммВес - POWER_WEIGHT_BONUS если режим СИЛА)
		--   перегруз = максимум(0, эффВес - FREE_WEIGHT)
		--   множитель = ограничить(1 - перегруз * SLOWDOWN_PER_KG, MIN_MULT, 1)
		-- Итог пишется в cvar CVAR (базовое значение BASE_VALUE * множитель).
		-- -------------------------------------------------------------
		Speed = {
			FREE_WEIGHT        = 5.0,       -- кг, которые носятся "бесплатно" (пистолет + калаш + мелочь)
			SLOWDOWN_PER_KG    = 0.025,     -- -2.5% скорости за каждый кг сверх FREE_WEIGHT
			MIN_MULT           = 0.45,      -- ниже этой доли скорость не падает (иначе игрок "встанет")
			POWER_WEIGHT_BONUS = 12.0,      -- сколько кг "не считается" в режиме СИЛЫ

			CVAR               = "g_walkMultiplier", -- каким cvar'ом замедляем игрока
			BASE_VALUE         = 1.0,       -- базовое значение CVAR (ваниль = 1.0)
			INTERP_SPEED       = 1.5,       -- ед/сек - плавность изменения множителя (без рывков при смене оружия)
		},

		-- -------------------------------------------------------------
		-- ШУМ ДЛЯ ИИ
		-- Раз в PERIOD секунд, если игрок движется быстрее MIN_SPEED,
		-- генерируется звуковое событие для ИИ радиусом:
		--   радиус = (BASE_RADIUS + скорость * RADIUS_PER_SPEED)
		--            * (1 + эффВес * WEIGHT_NOISE_PER_KG) * заглушение
		-- Заглушение (soundDamp) - штатный коэффициент движка: присед/маскировка
		-- делают игрока тише, если USE_SOUND_DAMP = true.
		-- -------------------------------------------------------------
		Noise = {
			PERIOD              = 0.4, -- сек между звуковыми событиями для ИИ
			MIN_SPEED           = 0.7, -- м/с; медленнее - считаем, что игрок крадётся бесшумно
			BASE_RADIUS         = 1.5, -- метров слышимости при минимальном движении
			RADIUS_PER_SPEED    = 3.5, -- +метров радиуса за каждый м/с скорости (бег ~4 м/с = ~15.5 м)
			WEIGHT_NOISE_PER_KG = 0.02, -- +2% радиуса за каждый кг эффективного веса (звенит снаряга)
			MAX_RADIUS          = 55, -- потолок радиуса (спринт с полным обвесом)
			USE_SOUND_DAMP      = true, -- учитывать штатное заглушение (присед и т.п.)
		},

		-- -------------------------------------------------------------
		-- ВЛИЯНИЕ ВЕСА НА ПРЫЖОК
		-- Высота: базовая (из gameParams актёра) * доля, зависящая от веса:
		--   доля = максимум(MIN_FRACTION, 1 - эффВес * REDUCE_PER_KG)
		-- Энергия: за прыжок в режиме СИЛЫ дополнительно списывается
		--   POWER_EXTRA_COST + эффВес * POWER_COST_PER_KG
		-- (сверх штатного расхода силового прыжка, который остаётся как был)
		-- -------------------------------------------------------------
		Jump = {
			REDUCE_PER_KG        = 0.015, -- -1.5% высоты прыжка за кг эффективного веса
			MIN_FRACTION         = 0.5, -- ниже половины базовой высоты прыжок не проседает
			BASE_HEIGHT_FALLBACK = 1.0, -- метры; если в gameParams высоты нет (ваниль BasicActor = 1.0)

			-- ВЫКЛЮЧЕНО (июль 2026): обычный прыжок в СИЛЕ должен быть бесплатным.
			-- Усиленный прыжок теперь только по удержанию кнопки (C++ мод MyMod,
			-- cvar g_strengthJumpHoldTime) и платит свои -70 энергии сам.
			POWER_EXTRA_COST     = 0.0, -- доп. энергия за сам факт прыжка в СИЛЕ
			POWER_COST_PER_KG    = 0.0, -- + столько энергии за каждый кг эффективного веса
		},

		-- -------------------------------------------------------------
		-- ВЛИЯНИЕ ВЕСА НА РАСХОД ЭНЕРГИИ РЕЖИМА СКОРОСТИ
		-- Штатный расход из CXP_SuitLogic (Rates.SPEED_WALK_DRAIN) умножается на:
		--   1 + эффВес * SPEED_DRAIN_PER_KG
		-- При нулевом весе множитель = 1, т.е. базовый баланс не меняется.
		-- -------------------------------------------------------------
		Energy = {
			SPEED_DRAIN_PER_KG = 0.05, -- +5% расхода энергии СКОРОСТИ за кг эффективного веса
		},

		-- -------------------------------------------------------------
		-- ИНЕРЦИЯ ОРУЖИЯ (C++ мод MyMod, cvar g_weaponInertiaMult)
		-- В отличие от Speed/Jump/Energy выше, тут важен вес ТОЛЬКО текущего
		-- ствола в руках (не всей выкладки) - тяжёлый пулемёт должен качаться
		-- сильнее лёгкого пистолета, даже если за спиной болтается ещё пушка.
		-- Формула: множитель = clamp(вес / REFERENCE_KG, MIN_MULT, MAX_MULT).
		-- REFERENCE_KG подобран так, чтобы SCAR/FY71 давали множитель ~1
		-- (т.е. "как задумано" в C++), лёгкий SOCOM - меньше, тяжёлые стволы - больше.
		-- -------------------------------------------------------------
		WeaponInertia = {
			CVAR           = "g_weaponInertiaMultiplayer",
			REFERENCE_KG   = 2.0, -- вес, при котором множитель = 1.0 (примерно SCAR/FY71)
			MIN_MULT       = 0.3, -- пистолет: инерция заметно слабее, но не выключена совсем
			MAX_MULT       = 4.5, -- потолок (пулемёт/ракетница): не улетать в дичь
			POWER_FACTOR   = 0.1, -- в режиме СИЛЫ костюм гасит инерцию сильнее (держит ствол сам)
		},

		IronSightInertia = {
			CVAR           = "g_ironSightInertiaMultiplayer",
			REFERENCE_KG   = 2.0, -- вес, при котором множитель = 1.0 (примерно SCAR/FY71)
			MIN_MULT       = 0.8, -- пистолет: инерция заметно слабее, но не выключена совсем
			MAX_MULT       = 1.9, -- потолок (пулемёт/ракетница): не улетать в дичь
			POWER_FACTOR   = 0.1, -- в режиме СИЛЫ костюм гасит инерцию сильнее (держит ствол сам)
		},

		-- Режимы нанокостюма (движковые константы, менять не нужно)
		Modes = {
			SPEED = 0,
			POWER = 1, -- режим СИЛЫ
			CLOAK = 2,
			ARMOR = 3,
		},
	}
}

-- =====================================================================
-- 1. ПОДСЧЁТ ВЕСА
-- =====================================================================

-- Суммирует вес всех носимых предметов из таблицы Weights (кг)
function CXP_Loadout:GetTotalWeight(player)
	local total = 0.0;
	if (not player.inventory) then return total; end

	for class, weight in pairs(self.Config.Weights) do
		local count = player.inventory:GetCountOfClass(class) or 0;
		if (count > 0) then
			total = total + (weight * count);
		end
	end

	-- System.LogAlways("Total weight of player %s is %.2");

	-- Боезапас: патроны, гранаты, заряды (кг за штуку, см. AmmoWeights)
	for ammo, weight in pairs(self.Config.AmmoWeights) do
		local count = player.inventory:GetAmmoCount(ammo) or 0;
		if (count > 0) then
			total = total + (weight * count);
		end
	end
	return total;
end

-- Эффективный вес: режим СИЛЫ "берёт на себя" часть килограммов
function CXP_Loadout:GetEffectiveWeight(player, totalWeight)
	local cfg = self.Config;
	local nanoMode = player.actor:GetNanoSuitMode();

	if (nanoMode == cfg.Modes.POWER) then
		return math.max(0, totalWeight - cfg.Speed.POWER_WEIGHT_BONUS);
	end
	return totalWeight;
end

-- Периодический пересчёт инвентаря (не каждый кадр - см. POLL_PERIOD)
function CXP_Loadout:PollWeight(player, frameTime)
	player.cxpWeightPollTimer = (player.cxpWeightPollTimer or 0) - frameTime;
	if (player.cxpWeightPollTimer <= 0 or player.cxpTotalWeight == nil) then
		player.cxpWeightPollTimer = self.Config.POLL_PERIOD;
		player.cxpTotalWeight = self:GetTotalWeight(player);
	end

	-- Эффективный вес считаем каждый кадр: смена режима костюма должна
	-- действовать мгновенно, без ожидания пересчёта инвентаря
	player.cxpEffWeight = self:GetEffectiveWeight(player, player.cxpTotalWeight);
end

-- =====================================================================
-- 2. ЗАМЕДЛЕНИЕ ОТ ВЕСА
-- =====================================================================

-- Целевой множитель скорости по эффективному весу
function CXP_Loadout:ComputeSpeedMult(effWeight)
	local sCfg = self.Config.Speed;
	local overload = math.max(0, effWeight - sCfg.FREE_WEIGHT);
	local mult = 1.0 - overload * sCfg.SLOWDOWN_PER_KG;
	return math.max(sCfg.MIN_MULT, math.min(1.0, mult));
end

-- Плавно подводит cvar скорости к целевому значению
function CXP_Loadout:UpdateSpeed(player, frameTime)
	local sCfg = self.Config.Speed;
	local target = sCfg.BASE_VALUE * self:ComputeSpeedMult(player.cxpEffWeight or 0);

	player.cxpCurSpeedMult = player.cxpCurSpeedMult or sCfg.BASE_VALUE;
	if (player.cxpCurSpeedMult ~= target) then
		local step = sCfg.INTERP_SPEED * frameTime;
		player.cxpCurSpeedMult = (player.cxpCurSpeedMult < target) and
			math.min(target, player.cxpCurSpeedMult + step) or
			math.max(target, player.cxpCurSpeedMult - step);
		System.SetCVar(sCfg.CVAR, player.cxpCurSpeedMult);
	end
end

-- =====================================================================
-- 3. ПРЫЖОК И ЭНЕРГИЯ
-- =====================================================================

-- Понижает высоту прыжка пропорционально эффективному весу.
-- Работает через gameParams.jumpHeight + actor:SetParams - тот же приём,
-- каким поведения скаутов меняют параметры движения на лету.
function CXP_Loadout:UpdateJumpHeight(player)
	local jCfg = self.Config.Jump;
	if (not player.gameParams) then return; end

	-- Базовая высота запоминается один раз - до наших изменений
	if (not player.cxpBaseJumpHeight) then
		player.cxpBaseJumpHeight = player.gameParams.jumpHeight or jCfg.BASE_HEIGHT_FALLBACK;
	end

	local fraction = math.max(jCfg.MIN_FRACTION, 1.0 - (player.cxpEffWeight or 0) * jCfg.REDUCE_PER_KG);
	local target = player.cxpBaseJumpHeight * fraction;

	-- SetParams дёргаем только при реальном изменении высоты
	if (math.abs((player.cxpCurJumpHeight or -1) - target) > 0.005) then
		player.cxpCurJumpHeight = target;
		player.gameParams.jumpHeight = target;
		player.actor:SetParams(player.gameParams);

		if (self.Config.DEBUG) then
			System.LogAlways("$5[CXP_Loadout] jumpHeight=" .. string.format("%.2f", target));
		end
	end
end

-- Множитель расхода энергии режима СКОРОСТИ (вызывается из CXP_SuitLogic).
-- При нулевом весе возвращает 1.0 - базовый баланс не затронут.
function CXP_Loadout:GetSpeedDrainMult(player)
	return 1.0 + (player.cxpEffWeight or 0) * self.Config.Energy.SPEED_DRAIN_PER_KG;
end

-- Доп. плата энергией за прыжок в режиме СИЛЫ (вызывается из BasicActor
-- по событию "jumped"). Штатный расход силового прыжка остаётся как был.
function CXP_Loadout:OnJump(player)
	local jCfg = self.Config.Jump;
	if (not player.actor) then return; end
	if (player.actor:GetNanoSuitMode() ~= self.Config.Modes.POWER) then return; end

	local cost = jCfg.POWER_EXTRA_COST + (player.cxpEffWeight or 0) * jCfg.POWER_COST_PER_KG;
	if (cost <= 0) then return; end

	local energy = player.actor:GetNanoSuitEnergy() or 0;
	player.actor:SetNanoSuitEnergy(math.max(0, energy - cost));

	if (self.Config.DEBUG) then
		System.LogAlways("$5[CXP_Loadout] power jump cost=" .. string.format("%.1f", cost));
	end
end

-- =====================================================================
-- 4. ШУМ ДЛЯ ИИ
-- =====================================================================

-- Текущая горизонтальная скорость игрока (м/с)
function CXP_Loadout:GetPlayerSpeed(player)
	local vel = player:GetVelocity();
	return math.sqrt(vel.x * vel.x + vel.y * vel.y);
end

-- Периодически "сообщает" ИИ о шуме игрока через AI.SoundEvent
function CXP_Loadout:UpdateNoise(player, frameTime)
	local nCfg = self.Config.Noise;

	player.cxpNoiseTimer = (player.cxpNoiseTimer or 0) - frameTime;
	if (player.cxpNoiseTimer > 0) then return; end
	player.cxpNoiseTimer = nCfg.PERIOD;

	if (not AI) then return; end

	local speed = self:GetPlayerSpeed(player);
	if (speed < nCfg.MIN_SPEED) then return; end

	-- Базовый радиус от скорости движения
	local radius = nCfg.BASE_RADIUS + speed * nCfg.RADIUS_PER_SPEED;

	-- Надбавка за вес: обвешанный игрок гремит снаряжением
	radius = radius * (1.0 + (player.cxpEffWeight or 0) * nCfg.WEIGHT_NOISE_PER_KG);

	-- Штатное заглушение движка (присед/маскировка делают тише)
	if (nCfg.USE_SOUND_DAMP and player.actorStats and player.actorStats.soundDamp) then
		radius = radius * player.actorStats.soundDamp;
	end

	radius = math.min(radius, nCfg.MAX_RADIUS);
	if (radius <= 0) then return; end

	AI.SoundEvent(player:GetWorldPos(), radius, AISE_MOVEMENT, player.id);

	if (self.Config.DEBUG) then
		System.LogAlways("$5[CXP_Loadout] noise r=" .. string.format("%.1f", radius) ..
			" speed=" .. string.format("%.1f", speed));
	end
end

-- =====================================================================
-- ИНЕРЦИЯ ОРУЖИЯ (мост в C++ через cvar g_weaponInertiaMultiplayer)
-- =====================================================================

-- Вес ТЕКУЩЕГО ствола в руках (кг), по той же таблице Weights - единый
-- источник правды, XML-параметр "mass" для этого эффекта не используется.
function CXP_Loadout:GetCurrentWeaponWeight(player)
	if (not player.inventory) then return 0; end
	local item = player.inventory:GetCurrentItem();
	if (not item or not item.class) then return 0; end
	return self.Config.Weights[item.class] or 0;
end

-- Считает и выставляет g_weaponInertiaMultiplayer по весу текущего ствола.
-- Не каждый кадр - только когда ствол реально сменился (дёшево и незачем чаще).
function CXP_Loadout:UpdateWeaponInertia(player)
	local wCfg = self.Config.WeaponInertia;
	local weight = self:GetCurrentWeaponWeight(player);

	-- if (player.actor:GetNanoSuitMode() == self.Config.Modes.POWER) then
	-- 	weight = weight * wCfg.POWER_FACTOR;
	-- end

	if (player.cxpLastInertiaWeapon == weight) then return; end
	player.cxpLastInertiaWeapon = weight;

	local mult = weight / wCfg.REFERENCE_KG;
	mult = math.max(wCfg.MIN_MULT, math.min(wCfg.MAX_MULT, mult));
	System.SetCVar(wCfg.CVAR,  mult * -1);

	if (self.Config.DEBUG) then
		System.LogAlways("$5[CXP_Loadout] weaponInertiaMult=" .. string.format("%.2f", mult) ..
			" (weaponKg=" .. string.format("%.1f", weight) .. ")");
	end
end

function CXP_Loadout:UpdateIronSightInertia(player)
	local isCfg = self.Config.IronSightInertia;
	local weight = self:GetCurrentWeaponWeight(player);

	if (player.actor:GetNanoSuitMode() == self.Config.Modes.POWER) then
		weight = weight * isCfg.POWER_FACTOR;
	end

	if (player.cxpLastInertiaIronSight == weight) then return; end
	player.cxpLastInertiaIronSight = weight;

	local mult = weight / isCfg.REFERENCE_KG;
	mult = math.max(isCfg.MIN_MULT, math.min(isCfg.MAX_MULT, mult));
	System.SetCVar(isCfg.CVAR,  mult);

	if (self.Config.DEBUG) then
		System.LogAlways("$5[CXP_Loadout] weaponInertiaIronSightMult=" .. string.format("%.2f", mult) ..
			" (weaponKg=" .. string.format("%.1f", weight) .. ")");
	end
end

-- =====================================================================
-- ТОЧКА ВХОДА (вызывается из player.lua каждый кадр)
-- =====================================================================
function CXP_Loadout:Update(player, frameTime)
	if (not player.actor or not frameTime) then return; end

	self:PollWeight(player, frameTime);
	self:UpdateSpeed(player, frameTime);
	self:UpdateJumpHeight(player);
	self:UpdateWeaponInertia(player);
	self:UpdateIronSightInertia(player);
	self:UpdateNoise(player, frameTime);

	if (self.Config.DEBUG and player.cxpDbgWeight ~= player.cxpEffWeight) then
		player.cxpDbgWeight = player.cxpEffWeight;
		System.LogAlways("$5[CXP_Loadout] weight=" .. string.format("%.1f", player.cxpTotalWeight or 0) ..
			" eff=" .. string.format("%.1f", player.cxpEffWeight or 0) ..
			" mult=" .. string.format("%.2f", self:ComputeSpeedMult(player.cxpEffWeight or 0)));
	end
end
