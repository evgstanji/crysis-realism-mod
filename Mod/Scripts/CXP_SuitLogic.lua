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
		Rates = {
			SPEED_WALK_DRAIN 		= 6.0,
			ARMOR_DRAIN 			= 5.0,
			REGEN_HEALT 			= 8.0, 
			REGEN_SUIT 				= 6.0,	
			REGEN_STOP_ENERGY 		= 0.2,	-- До какого процента энергии будет происходить лечение
			REGEN_START_ENERGY		= 0.9,	-- С какого процента энергии будет происходить лечение
			MAX_ENERGY			 	= 200, 
			
		},
		Visuals = {
			DEFAULT_FOV 		= 60,
			DEFAULT_BRIGHTNESS 	= 0.45,
			DEFAULT_CONTRAST 	= 0.6,

			Health = {
				THRESHOLD = 190, 	   			-- Порог начала эффектов от ранения     
				
				-- НАСТРОЙКИ СЕРДЦЕБИЕНИЯ
				PulseAberration = 	0.8,    -- Максимальная интенсивность аберрации на пике "тука"
				BeatDuration 	= 	0.12,   -- Длительность одного "тука" (проход от низа до верха и обратно)
				BeatDelay 		= 	0.22,   -- Пауза от старта первого "тука" до старта второго
				MaxCycleTime 	= 	1.5,    -- Время полного цикла (тук-тук ... пауза) при THRESHOLD ХП
				MinCycleTime	= 	0.5     -- Время полного цикла при смерти (пульс учащается)
			},
		}
	}
}

-- =====================================================================
-- 0. ИНИЦИАЛИЗАЦИЯ ПАРАМЕТРОВ (Перенесено из SinglePlayer.lua)
-- =====================================================================
function CXP_SuitLogic:InitCVars()
	System.SetCVar("g_playerSuitHealthRegenDelay", 				9999);
	System.SetCVar("g_playerSuitArmorModeHealthRegenTime", 		9999);
	System.SetCVar("g_playerSuitArmorModeHealthRegenTimeMoving",9999);
	System.SetCVar("g_playerSuitHealthRegenTime", 				9999);
	System.SetCVar("g_playerSuitHealthRegenTimeMoving", 		9999);
end

-- =====================================================================
-- Перехватчик мгновенного урона
-- =====================================================================
function CXP_SuitLogic:OnHit(player, hit)
	if (hit.damage and hit.damage > 1.0) then
		-- Задаем спайк (резкий скачок) глитча системы на 100%
		player.glitchSpike = 1.0; 
	end
end

-- =====================================================================
-- 1. ЛОГИКА ЗДОРОВЬЯ, ЭНЕРГИИ И FOV 
-- =====================================================================
function CXP_SuitLogic:UpdateRegen(player, frameTime)
	local cfg = 			self.Config;
	local nanoMode = 		player.actor:GetNanoSuitMode();
	local currentHealth = 	player.actor:GetHealth();
	local maxHealth = 		player.actor:GetMaxHealth();
	local currentEnergy = 	player.actor:GetNanoSuitEnergy();

	-- ПЕРЕХВАТ ЭНЕРГИИ
	if (currentEnergy <= 20.0 and nanoMode ~= cfg.Modes.POWER) then
		player.actor:SetNanoSuitMode(cfg.Modes.POWER);
		nanoMode = cfg.Modes.POWER; 
	end

	-- КОНТРОЛЬ МАССЫ И РАСХОДА
	if (not player.baseFOV) then player.baseFOV = System.GetCVar("cl_fov") or cfg.Visuals.DEFAULT_FOV; player.currentFOV = player.baseFOV; end
	if (not player.baseBrightness) then player.baseBrightness = System.GetCVar("r_Brightness") or cfg.Visuals.DEFAULT_BRIGHTNESS; player.currentBrightness = player.baseBrightness; end
	if (not player.baseContrast) then player.baseContrast = System.GetCVar("r_Contrast") or cfg.Visuals.DEFAULT_CONTRAST; player.currentContrast = player.baseContrast; end

	local targetFOV = player.baseFOV; 
	local targetBrightness = player.baseBrightness; 
	local targetContrast = player.baseContrast; 

	if (nanoMode == cfg.Modes.ARMOR) then
		targetFOV = player.baseFOV - 10; 
		if (currentEnergy > 0) then
			player.energyDrainBuffer = (player.energyDrainBuffer or 0) + (cfg.Rates.ARMOR_DRAIN * frameTime);
			if (player.energyDrainBuffer >= 1.0) then
				local drainAmount = math.floor(player.energyDrainBuffer);
				player.energyDrainBuffer = player.energyDrainBuffer - drainAmount; 
				currentEnergy = math.max(0, currentEnergy - drainAmount);
				player.actor:SetNanoSuitEnergy(currentEnergy);
			end
		end
	elseif (nanoMode == cfg.Modes.SPEED) then
		targetFOV = player.baseFOV + 10; 
		targetBrightness = player.baseBrightness + 0.05; 
		targetContrast = player.baseContrast - 0.02; 

		local velocity = player:GetVelocity();
		local currentSpeed = math.sqrt(velocity.x^2 + velocity.y^2);

		if (currentSpeed > 0.5) then
			player.energyDrainBuffer = (player.energyDrainBuffer or 0) + (cfg.Rates.SPEED_WALK_DRAIN * frameTime);
			if (player.energyDrainBuffer >= 1.0) then
				local drainAmount = math.floor(player.energyDrainBuffer);
				player.energyDrainBuffer = player.energyDrainBuffer - drainAmount; 
				currentEnergy = math.max(0, currentEnergy - drainAmount);
				player.actor:SetNanoSuitEnergy(currentEnergy);
			end
		else
			player.energyDrainBuffer = 0; 
		end
	else
		player.energyDrainBuffer = 0; 
	end

	-- ИНТЕРПОЛЯЦИИ CVAR'ов
	if (player.currentFOV ~= targetFOV) then
		local fovSpeed = 40.0; 
		player.currentFOV = (player.currentFOV < targetFOV) and math.min(targetFOV, player.currentFOV + (fovSpeed * frameTime)) or math.max(targetFOV, player.currentFOV - (fovSpeed * frameTime));
		System.SetCVar("cl_fov", player.currentFOV);
	end

	if (player.currentBrightness ~= targetBrightness) then
		local brightSpeed = 0.5; 
		player.currentBrightness = (player.currentBrightness < targetBrightness) and math.min(targetBrightness, player.currentBrightness + (brightSpeed * frameTime)) or math.max(targetBrightness, player.currentBrightness - (brightSpeed * frameTime));
		System.SetCVar("r_Brightness", player.currentBrightness);
	end

	if (player.currentContrast ~= targetContrast) then
		local contrastSpeed = 0.5; 
		player.currentContrast = (player.currentContrast < targetContrast) and math.min(targetContrast, player.currentContrast + (contrastSpeed * frameTime)) or math.max(targetContrast, player.currentContrast - (contrastSpeed * frameTime));
		System.SetCVar("r_Contrast", player.currentContrast);
	end

	

	------------------------------------------------------
	-- ################# Лечение #######################--
	------------------------------------------------------

	if 		(currentEnergy >= cfg.Rates.MAX_ENERGY * cfg.Rates.REGEN_START_ENERGY) 		then 	player.CanRepairHealth = true; 	
	elseif 	(currentEnergy <= cfg.Rates.MAX_ENERGY * cfg.Rates.REGEN_STOP_ENERGY)  		then 	player.CanRepairHealth = false; end
	if 		(nanoMode 	   ~= cfg.Modes.POWER) 											then 	player.CanRepairHealth = false; end
	if 		(currentHealth >= maxHealth or currentHealth <= 0) 							then 	player.CanRepairHealth = false;	end

	-- Настройки плавности эффекта
	local REGEN_FX_TARGET   = 0.6;
	local REGEN_FX_SPEED    = REGEN_FX_TARGET / 0.4;	-- 0.4 сек. на полный разгон/затухание

	if (player.CanRepairHealth) then

		-- Визуальный эффект - плавный разгон к целевому значению
		player.regenFxAmount = math.min(REGEN_FX_TARGET, (player.regenFxAmount or 0) + REGEN_FX_SPEED * frameTime);
		System.SetPostProcessFxParam("VolumetricScattering_Amount", player.regenFxAmount);
		System.SetPostProcessFxParam("VolumetricScattering_Tilling", 1.0);
		System.SetPostProcessFxParam("VolumetricScattering_Speed", 1.0);
		System.SetPostProcessFxParam("VolumetricScattering_Type", 0);

		-- Проигрывание звука восстановления здоровья
		if (not player.soundRepairHealth) then
			player.soundRepairHealth = player:PlaySoundEvent(	"sounds/interface:suit:suit_medical_repair", 
																g_Vectors.v000, 
																g_Vectors.v010, 
																SOUND_2D, 
																SOUND_SEMANTIC_PLAYER_FOLEY	);
		end

		-- Прибавление здоровья																	
        player.regenBuffer = (player.regenBuffer or 0) + (cfg.Rates.REGEN_HEALT * frameTime);

        if (player.regenBuffer >= 1.0) then
            local healAmount 	= math.floor(player.regenBuffer);
            player.regenBuffer 	= player.regenBuffer - healAmount; 
            player.actor:SetHealth(math.min(maxHealth, currentHealth + healAmount));
        end

        -- Списание энергии 
        player.regenSuitBuffer = (player.regenSuitBuffer or 0) + (cfg.Rates.REGEN_SUIT * frameTime);

        if (player.regenSuitBuffer >= 1.0) then
            local energyDrain 		= math.floor(player.regenSuitBuffer); 
            player.regenSuitBuffer 	= player.regenSuitBuffer - energyDrain; 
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
			player.regenFxAmount = math.max(0, player.regenFxAmount - REGEN_FX_SPEED * frameTime);
			System.SetPostProcessFxParam("VolumetricScattering_Amount", player.regenFxAmount);
		end
    end
	------------------------------------------------------
	-- #################################################--
	------------------------------------------------------

end


-- =====================================================================
-- ПОДСИСТЕМА 1: ФАЗОВОЕ СЕРДЦЕБИЕНИЕ (АБЕРРАЦИЯ, РАСФОКУС И ЗВУК)
-- =====================================================================
function CXP_SuitLogic:UpdateHeartbeatAberration(player, currentHealth, glitchSpike, frameTime)
	local vCfg = self.Config.Visuals.Health;

	if (currentHealth > 0 and currentHealth <= vCfg.THRESHOLD) then
		local damageIntensity 	= (vCfg.THRESHOLD 	- currentHealth) 	/ vCfg.THRESHOLD;
		local currentCycleTime 	= vCfg.MaxCycleTime - (damageIntensity 	* (vCfg.MaxCycleTime - vCfg.MinCycleTime));
		player.heartTimer 		= (player.heartTimer or 0.0) + frameTime;

		if (player.heartTimer >= currentCycleTime) then
			player.heartTimer 		= player.heartTimer - currentCycleTime;
			player.firstBeatPlayed 	= false;
			player.secondBeatPlayed = false;
		end

		local t = player.heartTimer;
		local beatValue = 0.0;

		-- ПЕРВЫЙ УДАР
		if (t < vCfg.BeatDuration) then
			if (not player.firstBeatPlayed) then

				if (player.heartbeatSoundHandle) then 
					player:StopSound(player.heartbeatSoundHandle); 
				end

				player.heartbeatSoundHandle = player:PlaySoundEvent("sounds/custom:body:heartbeat", 
																	g_Vectors.v000, 
																	g_Vectors.v010, 
																	SOUND_2D, 
																	SOUND_SEMANTIC_PLAYER_FOLEY);
				player.firstBeatPlayed = true;
			end

			local progress 	= t / vCfg.BeatDuration;
			beatValue 		= math.sin(progress * math.pi);
		end

		-- ВТОРОЙ УДАР
		if (t > vCfg.BeatDelay and t < (vCfg.BeatDelay + vCfg.BeatDuration)) then
			if (not player.secondBeatPlayed) then

				if (player.heartbeatSoundHandle) then 
					player:StopSound(player.heartbeatSoundHandle); 
				end

				player.heartbeatSoundHandle = player:PlaySoundEvent("sounds/custom:body:heartbeat", 
																	g_Vectors.v000, 
																	g_Vectors.v010, 
																	SOUND_2D, 
																	SOUND_SEMANTIC_PLAYER_FOLEY);
				player.secondBeatPlayed = true;
			end

			local progress 	= (t - vCfg.BeatDelay) / vCfg.BeatDuration;
			beatValue 		= math.sin(progress * math.pi) * 0.8;
		end

		-- ПРИМЕНЕНИЕ ВИЗУАЛА
		local targetChroma 	= beatValue * vCfg.PulseAberration * (0.2 + damageIntensity * 0.8);
		local totalChroma 	= targetChroma + (glitchSpike * 0.5);
		local blurAmount 	= math.min(totalChroma, 1.0);

		System.SetPostProcessFxParam("FilterChromaShift_Amount", blurAmount);
		System.SetPostProcessFxParam("Dof_Active", 1);
		System.SetPostProcessFxParam("Dof_BlurAmount", blurAmount);
		System.SetPostProcessFxParam("Dof_FocusDistance", 0.0);
		System.SetPostProcessFxParam("Dof_FocusRange", 2.5);
	else
		player.heartTimer 		= 0.0;
		player.firstBeatPlayed  = false;
		player.secondBeatPlayed = false;

		if (glitchSpike > 0) then
			local blurAmount = math.min(glitchSpike * 0.5, 1.0);
			System.SetPostProcessFxParam("FilterChromaShift_Amount", blurAmount);
			System.SetPostProcessFxParam("Dof_Active", 1);
			System.SetPostProcessFxParam("Dof_BlurAmount", blurAmount);
			System.SetPostProcessFxParam("Dof_FocusDistance", 0.0);
			System.SetPostProcessFxParam("Dof_FocusRange", 2.5);
		else
			System.SetPostProcessFxParam("FilterChromaShift_Amount", 0.0);
			System.SetPostProcessFxParam("Dof_Active", 0);
			System.SetPostProcessFxParam("Dof_BlurAmount", 0.0);
		end
	end
end

-- =====================================================================
-- 2. ЛОГИКА ЭКРАННЫХ ЭФФЕКТОВ 
-- =====================================================================
function CXP_SuitLogic:UpdateScreenEffects(player, frameTime)
	local cfg = self.Config;
	local currentHealth = player.actor:GetHealth() or 0;
	local nanoMode = player.actor:GetNanoSuitMode();

    -- ЗАМЕДЛЕНИЕ ГЛИТЧА от попадания
	-- Глитч от попадания пули плавно затухает каждый кадр
	local glitchSpike = player.glitchSpike or 0.0;
	if (glitchSpike > 0) then
		-- Снижаем на 1.5 в секунду. Значит глитч спадает почти мгновенно, за 0.6 сек.
		player.glitchSpike = math.max(0, glitchSpike - (frameTime * 1.5));
	end

	-- ВЫЗОВ ПОДСИСТЕМЫ ПУЛЬСИРУЮЩЕЙ АБЕРРАЦИИ
    self:UpdateHeartbeatAberration(player, currentHealth, glitchSpike, frameTime);
	self:TestPostEffectsCycle(player, frameTime);

	-- =====================================================================
	-- СИСТЕМА В АХУЕ (Математическая интерполяция без скачков)
	-- =====================================================================
	local currentEnergy = player.actor:GetNanoSuitEnergy() or 0;
	local energyRatio = currentEnergy / cfg.Rates.MAX_ENERGY; -- получаем значение от 0.0 до 1.0
	local targetInterference = 0.0;

	if (energyRatio <= 0.35) then
		-- Вычисляем, насколько глубоко энергия упала внутрь опасной зоны (от 0.0 при 25% до 1.0 при 0%)
		local factor = 1.0 - (energyRatio / 0.35);
		-- Плавно поднимаем помехи от 0.0 до максимальных 0.8
		targetInterference = factor * 1.0;
	end

	-- Плавное изменение текущего значения, чтобы не было резких скачков при смене режима
	player.currentInterference = player.currentInterference or 0.0;
	local diff = targetInterference - player.currentInterference;
	
	if (math.abs(diff) > 0.005) then
		local transitionSpeed = 1.5 * frameTime; -- Скорость нарастания/затухания эффекта при смене режима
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


	-- =====================================================================
	-- КРИТИЧЕСКИЙ ЗАРЯД КОСТЮМА (АУДИО) <= 20%
	-- =====================================================================
	local currentEnergy = player.actor:GetNanoSuitEnergy() or 0;
	local energyThreshold = cfg.Rates.MAX_ENERGY * 0.2; -- 20% от 200 = 40
	
	if (currentEnergy <= energyThreshold) then
		-- Включаем звук искрения, если он еще не играет
		if (not player.lowEnergySound) then
			player.lowEnergySound = player:PlaySoundEvent("sounds/physics:player_foley:alien_feedback", g_Vectors.v000, g_Vectors.v010, SOUND_2D, SOUND_SEMANTIC_PLAYER_FOLEY);
			player.lowEnergyVolume = 1.0; 
		end
		-- Удерживаем громкость на максимуме, пока энергия низкая
		if (player.lowEnergySound) then
			player.lowEnergyVolume = 1.0;
			Sound.SetSoundVolume(player.lowEnergySound, 1.0);
		end
	else
		-- Энергия восполнилась: плавно снижаем громкость (затухание ~0.6 сек)
		if (player.lowEnergySound) then
			player.lowEnergyVolume = math.max(0, player.lowEnergyVolume - (frameTime * 1.5));
			Sound.SetSoundVolume(player.lowEnergySound, player.lowEnergyVolume);
			
			-- Как только громкость упала до нуля - убиваем аудио-событие
			if (player.lowEnergyVolume <= 0) then
				player:StopSound(player.lowEnergySound);
				player.lowEnergySound = nil;
			end
		end
	end

end



