-- =====================================================================
-- Изолированный модуль логики костюма и визуальных эффектов ранения
-- =====================================================================

CXP_SuitLogic = {
	-- Все балансные переменные вынесены сюда для удобной настройки
	Config = {
		Modes = {
			SPEED = 0,
			POWER = 1,
			CLOAK = 2,
			ARMOR = 3
		},

		-- CVar'ы, отключающие ванильную регенерацию костюма (см. InitCVars)
		CVars = {
			HealthRegenDelay               = 9999,
			ArmorModeHealthRegenTime       = 9999,
			ArmorModeHealthRegenTimeMoving = 9999,
			HealthRegenTime                = 9999,
			HealthRegenTimeMoving          = 9999,
		},

		Health = {
			MAX = 200, -- Базовое максимальное здоровье игрока
		},

		Rates = {
			SPEED_WALK_DRAIN   = 5.0,
			ARMOR_DRAIN        = 4.5,
			REGEN_HEALT        = 8.0,
			REGEN_SUIT         = 6.0,
			REGEN_STOP_ENERGY  = 0.2, -- До какого процента энергии будет происходить лечение
			REGEN_START_ENERGY = 0.9, -- С какого процента энергии будет происходить лечение
			MAX_ENERGY         = 200,
		},

		Energy = {
			AUTO_POWER_SWITCH_THRESHOLD = 20.0, -- При энергии ниже - принудительно включаем POWER
			LOW_ENERGY_RATIO            = 0.2, -- Порог "критического заряда" (аудио искрения), доля от MAX_ENERGY
		},

		-- Модификаторы визуальных параметров под конкретный режим костюма
		ModeModifiers = {
			ARMOR_FOV_DELTA        = -10,
			SPEED_FOV_DELTA        = 10,
			SPEED_BRIGHTNESS_DELTA = 0.05,
			SPEED_CONTRAST_DELTA   = -0.02,
			SPEED_MOVE_THRESHOLD   = 0.5, -- Минимальная скорость, чтобы расход энергии в SPEED начал тратиться

			-- "Вес" оружия вне режима POWER: множитель штатного bobbing'а (cl_bob) и
			-- добавочный "ручной" шум камеры (cl_camera_noise). В POWER всегда используется
			-- базовое (ванильное) значение обоих CVar'ов - там ничего не меняется.
			BOB_MULT_OTHER         = 1.0, -- Множитель к базовому cl_bob (обычно база = 1.0)
			CAMERA_NOISE_OTHER     = -0.1, -- Абсолютное значение cl_camera_noise (<=0 - выключено)
		},

		-- Скорости плавной интерполяции CVar'ов (в единицах/сек)
		InterpSpeeds = {
			FOV          = 20.0,
			BRIGHTNESS   = 0.5,
			CONTRAST     = 0.5,
			BOB          = 1.0,
			CAMERA_NOISE = 0.5,
		},

		RegenFx = {
			TARGET    = 0.6, -- Целевая интенсивность VolumetricScattering во время лечения
			RAMP_TIME = 0.4, -- Сек. на полный разгон/затухание эффекта
		},

		Glitch = {
			DAMAGE_TRIGGER  = 1.0, -- Мин. урон за хит, чтобы вызвать спайк глитча
			SPIKE_VALUE     = 1.0, -- Величина спайка глитча при попадании
			DECAY_RATE      = 1.5, -- Скорость затухания глитча в сек. (спадает почти мгновенно, за 0.6 сек)
			BLUR_MULTIPLIER = 0.5, -- Множитель влияния глитча на blur/хромааберрацию
		},

		-- Зона резкости DOF для пульса сердцебиения/глитча. FocusMin/Max - резкая зона,
		-- FocusLimit - дистанция полного размытия за её пределами.
		Dof = {
			FOCUS_MIN   = 0,
			FOCUS_MAX   = 20,
			FOCUS_LIMIT = 40,
		},
		AlienInterference = {
			ENERGY_RATIO_TRIGGER = 0.35, -- Помехи начинают расти, когда энергия падает ниже этой доли
			TRANSITION_SPEED     = 1.5, -- Скорость нарастания/затухания помех при смене режима
		},

		LowEnergyAudio = {
			FADE_RATE = 1.5, -- Скорость затухания громкости звука искрения при восполнении энергии
		},

		Visuals = {
			DEFAULT_FOV        = 60,
			DEFAULT_BRIGHTNESS = 0.45,
			DEFAULT_CONTRAST   = 0.6,

			Health             = {
				THRESHOLD           = 190, -- Порог начала эффектов от ранения

				-- НАСТРОЙКИ СЕРДЦЕБИЕНИЯ
				PulseAberration     = 0.8, -- Максимальная интенсивность аберрации на пике "тука"
				BeatDuration        = 0.12, -- Длительность одного "тука" (проход от низа до верха и обратно)
				BeatDelay           = 0.22, -- Пауза от старта первого "тука" до старта второго
				MaxCycleTime        = 1.5, -- Время полного цикла (тук-тук ... пауза) при THRESHOLD ХП
				MinCycleTime        = 0.5, -- Время полного цикла при смерти (пульс учащается)
				SecondBeatAmplitude = 0.8, -- Множитель амплитуды второго "тука" относительно первого
			},
		},

		Sounds = {
			Heartbeat    = "sounds/custom:body:heartbeat",
			LowEnergy    = "sounds/physics:player_foley:alien_feedback",
			RepairHealth = "sounds/interface:suit:suit_medical_repair",
		},
	}
}

-- =====================================================================
-- 0. ИНИЦИАЛИЗАЦИЯ ПАРАМЕТРОВ (Перенесено из SinglePlayer.lua)
-- =====================================================================
function CXP_SuitLogic:InitCVars()
	local cvars = self.Config.CVars;
	System.LogAlways("$4Initialization CVars");
	System.SetCVar("g_playerSuitHealthRegenDelay", cvars.HealthRegenDelay);
	System.SetCVar("g_playerSuitArmorModeHealthRegenTime", cvars.ArmorModeHealthRegenTime);
	System.SetCVar("g_playerSuitArmorModeHealthRegenTimeMoving", cvars.ArmorModeHealthRegenTimeMoving);
	System.SetCVar("g_playerSuitHealthRegenTime", cvars.HealthRegenTime);
	System.SetCVar("g_playerSuitHealthRegenTimeMoving", cvars.HealthRegenTimeMoving);
	-- System.SetCVar("g_playerHealthValue", 200.0); не работает
end

function CXP_SuitLogic.SetHelthValue(player)
	local maxHealth = CXP_SuitLogic.Config.Health.MAX;
	player.actor:SetMaxHealth(maxHealth);
	player.actor:SetHealth(maxHealth);
	System.LogAlways("$4[CXP_TEST] After set value: Health=" ..
		tostring(player.actor:GetHealth()) .. " MaxHealth=" .. tostring(player.actor:GetMaxHealth()));
end

-- =====================================================================
-- Перехватчик мгновенного урона
-- =====================================================================
function CXP_SuitLogic:OnHit(player, hit)
	local glitchCfg = self.Config.Glitch;
	if (hit.damage and hit.damage > glitchCfg.DAMAGE_TRIGGER) then
		-- Задаем спайк (резкий скачок) глитча системы на 100%
		player.glitchSpike = glitchCfg.SPIKE_VALUE;
	end
	System.LogAlways("$4[CXP_TEST] ПHealth=" ..
		tostring(player.actor:GetHealth()) .. " MaxHealth=" .. tostring(player.actor:GetMaxHealth()));
end

-- =====================================================================
-- 1. ЛОГИКА ЗДОРОВЬЯ, ЭНЕРГИИ И FOV
-- =====================================================================

-- Гарантирует, что здоровье игрока инициализировано корректным стартовым значением
function CXP_SuitLogic:EnsureHealthInitialized(player)
	if (not player.cxpHealthInitialized) then
		local maxHealth = self.Config.Health.MAX;
		player.actor:SetMaxHealth(maxHealth);
		player.actor:SetHealth(maxHealth);
		player.cxpHealthInitialized = true;
		System.LogAlways("$4[CXP_TEST] Health forced to " .. tostring(maxHealth) .. " via UpdateRegen fallback");
	end
end

-- Принудительно переключает костюм в POWER, если энергия упала ниже порога
function CXP_SuitLogic:HandleAutoPowerSwitch(player, nanoMode, currentEnergy)
	local cfg = self.Config;
	if (currentEnergy <= cfg.Energy.AUTO_POWER_SWITCH_THRESHOLD and nanoMode ~= cfg.Modes.POWER) then
		player.actor:SetNanoSuitMode(cfg.Modes.POWER);
		nanoMode = cfg.Modes.POWER;
	end
	return nanoMode;
end

-- Кэширует базовые (исходные) значения FOV/яркости/контраста при первом вызове
function CXP_SuitLogic:EnsureVisualBaselines(player)
	local cfg = self.Config.Visuals;
	if (not player.baseFOV) then
		player.baseFOV = System.GetCVar("cl_fov") or cfg.DEFAULT_FOV;
		player.currentFOV = player.baseFOV;
	end
	if (not player.baseBrightness) then
		player.baseBrightness = System.GetCVar("r_Brightness") or cfg.DEFAULT_BRIGHTNESS;
		player.currentBrightness = player.baseBrightness;
	end
	if (not player.baseContrast) then
		player.baseContrast = System.GetCVar("r_Contrast") or cfg.DEFAULT_CONTRAST;
		player.currentContrast = player.baseContrast;
	end
	if (not player.baseBob) then
		player.baseBob = System.GetCVar("cl_bob") or 1.0;
		player.currentBob = player.baseBob;
	end
	if (not player.baseCameraNoise) then
		player.baseCameraNoise = System.GetCVar("cl_camera_noise") or -1.0;
		player.currentCameraNoise = player.baseCameraNoise;
	end
end

-- Универсальный накопительный расход энергии (используется и ARMOR, и SPEED режимами)
function CXP_SuitLogic:DrainEnergy(player, bufferKey, currentEnergy, rate, frameTime)
	player[bufferKey] = (player[bufferKey] or 0) + (rate * frameTime);
	if (player[bufferKey] >= 1.0) then
		local drainAmount = math.floor(player[bufferKey]);
		player[bufferKey] = player[bufferKey] - drainAmount;
		currentEnergy = math.max(0, currentEnergy - drainAmount);
		player.actor:SetNanoSuitEnergy(currentEnergy);
	end
	return currentEnergy;
end

-- Считает целевые FOV/яркость/контраст/"вес" оружия под текущий режим костюма
-- и расходует энергию при необходимости.
-- Возвращает: targetFOV, targetBrightness, targetContrast, targetBob, targetCameraNoise, currentEnergy
function CXP_SuitLogic:ComputeModeVisualTargets(player, nanoMode, currentEnergy, frameTime)
	local cfg = self.Config;
	local mod = cfg.ModeModifiers;

	local targetFOV = player.baseFOV;
	local targetBrightness = player.baseBrightness;
	local targetContrast = player.baseContrast;

	-- "Вес" оружия: в POWER - как в ваниле (базовые значения), во всех остальных режимах - тяжелее
	local targetBob, targetCameraNoise;
	if (nanoMode == cfg.Modes.POWER) then
		targetBob = player.baseBob;
		targetCameraNoise = player.baseCameraNoise;
	else
		targetBob = player.baseBob * mod.BOB_MULT_OTHER;
		targetCameraNoise = mod.CAMERA_NOISE_OTHER;
	end

	if (nanoMode == cfg.Modes.ARMOR) then
		targetFOV = player.baseFOV + mod.ARMOR_FOV_DELTA;
		if (currentEnergy > 0) then
			currentEnergy = self:DrainEnergy(player, "energyDrainBuffer", currentEnergy, cfg.Rates.ARMOR_DRAIN, frameTime);
		end
	elseif (nanoMode == cfg.Modes.SPEED) then
		targetFOV = player.baseFOV + mod.SPEED_FOV_DELTA;
		targetBrightness = player.baseBrightness + mod.SPEED_BRIGHTNESS_DELTA;
		targetContrast = player.baseContrast + mod.SPEED_CONTRAST_DELTA;

		local velocity = player:GetVelocity();
		local currentSpeed = math.sqrt(velocity.x ^ 2 + velocity.y ^ 2);

		if (currentSpeed > mod.SPEED_MOVE_THRESHOLD) then
			-- Вес снаряжения ускоряет расход энергии в СКОРОСТИ (см. CXP_Loadout.Config.Energy)
			local drainRate = cfg.Rates.SPEED_WALK_DRAIN;
			if (CXP_Loadout) then
				drainRate = drainRate * CXP_Loadout:GetSpeedDrainMult(player);
			end
			currentEnergy = self:DrainEnergy(player, "energyDrainBuffer", currentEnergy, drainRate,
				frameTime);
		else
			player.energyDrainBuffer = 0;
		end
	else
		player.energyDrainBuffer = 0;
	end

	return targetFOV, targetBrightness, targetContrast, targetBob, targetCameraNoise, currentEnergy;
end

-- Плавно подводит один CVar игрока (хранящийся в player[stateKey]) к target с заданной скоростью
function CXP_SuitLogic:InterpolateCVar(player, stateKey, cvarName, target, speed, frameTime)
	if (player[stateKey] ~= target) then
		player[stateKey] = (player[stateKey] < target) and
			math.min(target, player[stateKey] + (speed * frameTime)) or
			math.max(target, player[stateKey] - (speed * frameTime));
		System.SetCVar(cvarName, player[stateKey]);
	end
end

function CXP_SuitLogic:InterpolateVisualCVars(player, targetFOV, targetBrightness, targetContrast, targetBob,
											  targetCameraNoise, frameTime)
	local speeds = self.Config.InterpSpeeds;
	self:InterpolateCVar(player, "currentFOV", "cl_fov", targetFOV, speeds.FOV, frameTime);
	self:InterpolateCVar(player, "currentBrightness", "r_Brightness", targetBrightness, speeds.BRIGHTNESS, frameTime);
	self:InterpolateCVar(player, "currentContrast", "r_Contrast", targetContrast, speeds.CONTRAST, frameTime);
	self:InterpolateCVar(player, "currentBob", "cl_bob", targetBob, speeds.BOB, frameTime);
	self:InterpolateCVar(player, "currentCameraNoise", "cl_camera_noise", targetCameraNoise, speeds.CAMERA_NOISE,
		frameTime);
end

-- Определяет, разрешено ли сейчас лечение (CanRepairHealth) по режиму костюма/энергии/здоровью
function CXP_SuitLogic:UpdateHealthRegenState(player, nanoMode, currentEnergy, currentHealth, maxHealth)
	local cfg = self.Config;

	if (currentEnergy >= cfg.Rates.MAX_ENERGY * cfg.Rates.REGEN_START_ENERGY) then
		player.CanRepairHealth = true;
	elseif (currentEnergy <= cfg.Rates.MAX_ENERGY * cfg.Rates.REGEN_STOP_ENERGY) then
		player.CanRepairHealth = false;
	end
	if (nanoMode ~= cfg.Modes.POWER) then player.CanRepairHealth = false; end
	if (currentHealth >= maxHealth or currentHealth <= 0) then player.CanRepairHealth = false; end
end

-- Применяет собственно лечение: визуальный эффект, звук, прибавку здоровья и расход энергии костюма
function CXP_SuitLogic:ApplyHealthRegen(player, frameTime, currentHealth, maxHealth, currentEnergy)
	local cfg = self.Config;
	local regenFxTarget = cfg.RegenFx.TARGET;
	local regenFxSpeed = regenFxTarget / cfg.RegenFx.RAMP_TIME;

	if (player.CanRepairHealth) then
		-- Визуальный эффект - плавный разгон к целевому значению
		player.regenFxAmount = math.min(regenFxTarget, (player.regenFxAmount or 0) + regenFxSpeed * frameTime);
		System.SetPostProcessFxParam("VolumetricScattering_Amount", player.regenFxAmount);
		System.SetPostProcessFxParam("VolumetricScattering_Tilling", 1.0);
		System.SetPostProcessFxParam("VolumetricScattering_Speed", 1.0);
		System.SetPostProcessFxParam("VolumetricScattering_Type", 0);

		-- Проигрывание звука восстановления здоровья
		if (not player.soundRepairHealth) then
			player.soundRepairHealth = player:PlaySoundEvent(cfg.Sounds.RepairHealth,
				g_Vectors.v000,
				g_Vectors.v010,
				SOUND_2D,
				SOUND_SEMANTIC_PLAYER_FOLEY);
		end

		-- Прибавление здоровья
		player.regenBuffer = (player.regenBuffer or 0) + (cfg.Rates.REGEN_HEALT * frameTime);

		if (player.regenBuffer >= 1.0) then
			local healAmount   = math.floor(player.regenBuffer);
			player.regenBuffer = player.regenBuffer - healAmount;
			player.actor:SetHealth(math.min(maxHealth, currentHealth + healAmount));
		end

		-- Списание энергии
		player.regenSuitBuffer = (player.regenSuitBuffer or 0) + (cfg.Rates.REGEN_SUIT * frameTime);

		if (player.regenSuitBuffer >= 1.0) then
			local energyDrain      = math.floor(player.regenSuitBuffer);
			player.regenSuitBuffer = player.regenSuitBuffer - energyDrain;
			player.actor:SetNanoSuitEnergy(math.max(0, currentEnergy - energyDrain));
		end
	else
		player.regenSuitBuffer = 0;
		player.regenBuffer = 0;

		if (player.soundRepairHealth) then
			player:StopSound(player.soundRepairHealth);
			player.soundRepairHealth = nil;
		end

		-- Плавное затухание эффекта, даже если лечение прервалось резко
		if (player.regenFxAmount and player.regenFxAmount > 0) then
			player.regenFxAmount = math.max(0, player.regenFxAmount - regenFxSpeed * frameTime);
			System.SetPostProcessFxParam("VolumetricScattering_Amount", player.regenFxAmount);
		end
	end
end

-- Точка входа: контроль массы/расхода энергии, FOV/яркость/контраст под режим и лечение
function CXP_SuitLogic:UpdateRegen(player, frameTime)
	self:EnsureHealthInitialized(player);

	local nanoMode = player.actor:GetNanoSuitMode();
	local currentHealth = player.actor:GetHealth();
	local maxHealth = player.actor:GetMaxHealth();
	local currentEnergy = player.actor:GetNanoSuitEnergy();

	-- ПЕРЕХВАТ ЭНЕРГИИ
	nanoMode = self:HandleAutoPowerSwitch(player, nanoMode, currentEnergy);

	-- КОНТРОЛЬ МАССЫ И РАСХОДА
	self:EnsureVisualBaselines(player);
	local targetFOV, targetBrightness, targetContrast, targetBob, targetCameraNoise;
	targetFOV, targetBrightness, targetContrast, targetBob, targetCameraNoise, currentEnergy =
		self:ComputeModeVisualTargets(player, nanoMode, currentEnergy, frameTime);

	-- ИНТЕРПОЛЯЦИИ CVAR'ов
	self:InterpolateVisualCVars(player, targetFOV, targetBrightness, targetContrast, targetBob, targetCameraNoise,
		frameTime);

	------------------------------------------------------
	-- ################# Лечение #######################--
	------------------------------------------------------
	self:UpdateHealthRegenState(player, nanoMode, currentEnergy, currentHealth, maxHealth);
	self:ApplyHealthRegen(player, frameTime, currentHealth, maxHealth, currentEnergy);
	------------------------------------------------------
	-- #################################################--
	------------------------------------------------------
end

-- =====================================================================
-- ПОДСИСТЕМА 1: ФАЗОВОЕ СЕРДЦЕБИЕНИЕ (АБЕРРАЦИЯ, РАСФОКУС И ЗВУК)
-- =====================================================================

-- Проигрывает удар сердцебиения (с остановкой предыдущего звука, если он ещё играет)
function CXP_SuitLogic:PlayHeartbeatSound(player)
	local cfg = self.Config;
	if (player.heartbeatSoundHandle) then
		player:StopSound(player.heartbeatSoundHandle);
	end
	player.heartbeatSoundHandle = player:PlaySoundEvent(cfg.Sounds.Heartbeat,
		g_Vectors.v000,
		g_Vectors.v010,
		SOUND_2D,
		SOUND_SEMANTIC_PLAYER_FOLEY);
end

-- Считает текущую фазу двойного "тук-тук" удара сердца и проигрывает звук в нужный момент.
-- Возвращает суммарное значение beatValue (0..1, с учётом амплитуды второго удара).
function CXP_SuitLogic:UpdateHeartbeatPhase(player, t)
	local vCfg = self.Config.Visuals.Health;
	local beatValue = 0.0;

	-- ПЕРВЫЙ УДАР
	if (t < vCfg.BeatDuration) then
		if (not player.firstBeatPlayed) then
			self:PlayHeartbeatSound(player);
			player.firstBeatPlayed = true;
		end

		local progress = t / vCfg.BeatDuration;
		beatValue = math.sin(progress * math.pi);
	end

	-- ВТОРОЙ УДАР
	if (t > vCfg.BeatDelay and t < (vCfg.BeatDelay + vCfg.BeatDuration)) then
		if (not player.secondBeatPlayed) then
			self:PlayHeartbeatSound(player);
			player.secondBeatPlayed = true;
		end

		local progress = (t - vCfg.BeatDelay) / vCfg.BeatDuration;
		beatValue = math.sin(progress * math.pi) * vCfg.SecondBeatAmplitude;
	end

	return beatValue;
end

-- Применяет хромааберрацию/DOF к пост-процессу на основе итоговой интенсивности blur.
-- Пишет ЧЕРЕЗ player:SetDofFxAmount/SetDofFxLimits и синхронизирует внутреннее
-- состояние ванильного интерполятора (player.lua Player:UpdateDofFx), чтобы он
-- не перетягивал значение обратно к своей старой цели на следующем кадре.
function CXP_SuitLogic:ApplyPulseBlur(player, blurAmount)
	local dofCfg = self.Config.Dof;

	System.SetPostProcessFxParam("FilterChromaShift_Amount", blurAmount);

	player.dof_amount_speed   = 0;
	player.current_dof_amount = blurAmount;
	player.target_dof_amount  = blurAmount;
	player:SetDofFxAmount(blurAmount);

	player.dof_distance_speed = 0;
	player.current_dof_min    = dofCfg.FOCUS_MIN;
	player.current_dof_max    = dofCfg.FOCUS_MAX;
	player.current_dof_lim    = dofCfg.FOCUS_LIMIT;
	player.target_dof_min     = dofCfg.FOCUS_MIN;
	player.target_dof_max     = dofCfg.FOCUS_MAX;
	player.target_dof_lim     = dofCfg.FOCUS_LIMIT;
	player:SetDofFxLimits(dofCfg.FOCUS_MIN, dofCfg.FOCUS_MAX, dofCfg.FOCUS_LIMIT);
end

-- Выключает пульсирующий blur/DOF полностью, тем же путём через ванильные методы
function CXP_SuitLogic:ClearPulseBlur(player)
	System.SetPostProcessFxParam("FilterChromaShift_Amount", 0.0);

	player.dof_amount_speed   = 0;
	player.current_dof_amount = 0;
	player.target_dof_amount  = 0;
	player:SetDofFxAmount(0);
end

-- Сбрасывает состояние таймера сердцебиения (используется когда пульс не должен идти)
function CXP_SuitLogic:ResetHeartbeatState(player)
	player.heartTimer       = 0.0;
	player.firstBeatPlayed  = false;
	player.secondBeatPlayed = false;
end

function CXP_SuitLogic:UpdateHeartbeatAberration(player, currentHealth, glitchSpike, frameTime)
	local vCfg = self.Config.Visuals.Health;
	local glitchCfg = self.Config.Glitch;

	if (currentHealth > 0 and currentHealth <= vCfg.THRESHOLD) then
		local damageIntensity  = (vCfg.THRESHOLD - currentHealth) / vCfg.THRESHOLD;
		local currentCycleTime = vCfg.MaxCycleTime - (damageIntensity * (vCfg.MaxCycleTime - vCfg.MinCycleTime));
		player.heartTimer      = (player.heartTimer or 0.0) + frameTime;

		if (player.heartTimer >= currentCycleTime) then
			player.heartTimer       = player.heartTimer - currentCycleTime;
			player.firstBeatPlayed  = false;
			player.secondBeatPlayed = false;
		end

		local beatValue    = self:UpdateHeartbeatPhase(player, player.heartTimer);

		-- ПРИМЕНЕНИЕ ВИЗУАЛА
		local targetChroma = beatValue * vCfg.PulseAberration * (0.2 + damageIntensity * 0.8);
		local totalChroma  = targetChroma + (glitchSpike * glitchCfg.BLUR_MULTIPLIER);
		local blurAmount   = math.min(totalChroma, 1.0);

		self:ApplyPulseBlur(player, blurAmount);
	else
		self:ResetHeartbeatState(player);

		if (glitchSpike > 0) then
			local blurAmount = math.min(glitchSpike * glitchCfg.BLUR_MULTIPLIER, 1.0);
			self:ApplyPulseBlur(player, blurAmount);
		else
			self:ClearPulseBlur(player);
		end
	end
end

-- =====================================================================
-- 2. ЛОГИКА ЭКРАННЫХ ЭФФЕКТОВ
-- =====================================================================

-- Плавно гасит спайк глитча от попадания и возвращает его текущее значение
function CXP_SuitLogic:UpdateGlitchSpike(player, frameTime)
	local decayRate = self.Config.Glitch.DECAY_RATE;
	local glitchSpike = player.glitchSpike or 0.0;
	if (glitchSpike > 0) then
		player.glitchSpike = math.max(0, glitchSpike - (frameTime * decayRate));
	end
	return glitchSpike;
end

-- Считает и плавно применяет "инопланетные помехи" на экране в зависимости от заряда энергии
function CXP_SuitLogic:UpdateAlienInterference(player, frameTime, glitchSpike)
	local cfg = self.Config;
	local currentEnergy = player.actor:GetNanoSuitEnergy() or 0;
	local energyRatio = currentEnergy / cfg.Rates.MAX_ENERGY; -- значение от 0.0 до 1.0
	local trigger = cfg.AlienInterference.ENERGY_RATIO_TRIGGER;
	local targetInterference = 0.0;

	if (energyRatio <= trigger) then
		-- Насколько глубоко энергия упала внутрь опасной зоны (от 0.0 на границе до 1.0 при 0%)
		local factor = 1.0 - (energyRatio / trigger);
		targetInterference = factor * 1.0;
	end

	-- Плавное изменение текущего значения, чтобы не было резких скачков при смене режима
	player.currentInterference = player.currentInterference or 0.0;
	local diff = targetInterference - player.currentInterference;
	local transitionSpeed = cfg.AlienInterference.TRANSITION_SPEED * frameTime;

	if (math.abs(diff) > 0.005) then
		if (diff > 0) then
			player.currentInterference = math.min(targetInterference, player.currentInterference + transitionSpeed);
		else
			player.currentInterference = math.max(targetInterference, player.currentInterference - transitionSpeed);
		end
	else
		player.currentInterference = targetInterference;
	end

	local totalInterference = player.currentInterference + glitchSpike;

	if (totalInterference > 0) then
		System.SetPostProcessFxParam("AlienInterference_Active", 1);
		System.SetPostProcessFxParam("AlienInterference_Amount", math.min(totalInterference, 1.0));
	else
		System.SetPostProcessFxParam("AlienInterference_Active", 0);
		System.SetPostProcessFxParam("AlienInterference_Amount", 0.0);
	end
end

-- Включает/поддерживает/гасит звук искрения костюма при критически низком заряде (<=20%)
function CXP_SuitLogic:UpdateLowEnergyAudio(player, frameTime)
	local cfg = self.Config;
	local currentEnergy = player.actor:GetNanoSuitEnergy() or 0;
	local energyThreshold = cfg.Rates.MAX_ENERGY * cfg.Energy.LOW_ENERGY_RATIO;
	local fadeRate = cfg.LowEnergyAudio.FADE_RATE;

	if (currentEnergy <= energyThreshold) then
		-- Включаем звук искрения, если он еще не играет
		if (not player.lowEnergySound) then
			player.lowEnergySound = player:PlaySoundEvent(cfg.Sounds.LowEnergy, g_Vectors.v000,
				g_Vectors.v010, SOUND_2D, SOUND_SEMANTIC_PLAYER_FOLEY);
			player.lowEnergyVolume = 1.0;
		end
		-- Удерживаем громкость на максимуме, пока энергия низкая
		if (player.lowEnergySound) then
			player.lowEnergyVolume = 1.0;
			Sound.SetSoundVolume(player.lowEnergySound, 1.0);
		end
	else
		-- Энергия восполнилась: плавно снижаем громкость
		if (player.lowEnergySound) then
			player.lowEnergyVolume = math.max(0, player.lowEnergyVolume - (frameTime * fadeRate));
			Sound.SetSoundVolume(player.lowEnergySound, player.lowEnergyVolume);

			-- Как только громкость упала до нуля - убиваем аудио-событие
			if (player.lowEnergyVolume <= 0) then
				player:StopSound(player.lowEnergySound);
				player.lowEnergySound = nil;
			end
		end
	end
end

-- Точка входа: глитч от попадания, пульс сердцебиения, инопланетные помехи и аудио низкого заряда
function CXP_SuitLogic:UpdateScreenEffects(player, frameTime)
	local currentHealth = player.actor:GetHealth() or 0;

	-- ЗАМЕДЛЕНИЕ ГЛИТЧА от попадания
	local glitchSpike = self:UpdateGlitchSpike(player, frameTime);

	-- ВЫЗОВ ПОДСИСТЕМЫ ПУЛЬСИРУЮЩЕЙ АБЕРРАЦИИ
	self:UpdateHeartbeatAberration(player, currentHealth, glitchSpike, frameTime);

	-- СИСТЕМА ПОМЕХ (математическая интерполяция без скачков)
	self:UpdateAlienInterference(player, frameTime, glitchSpike);

	-- КРИТИЧЕСКИЙ ЗАРЯД КОСТЮМА (АУДИО) <= 20%
	self:UpdateLowEnergyAudio(player, frameTime);
end
