# Script changes

What the mod changes inside the game's own Lua scripts, compared with the original
Crysis 1.2 files. Formatting-only differences are left out. The mod's own modules
(`CXP_SuitLogic.lua`, `CXP_Loadout.lua`) are new files and are not listed here — read them
directly in [Mod/Scripts](../Mod/Scripts).

## Scripts/AI/Behaviors/AIBehaviour.lua

```diff
@@ -538,4 +538,5 @@
 }
 
+System.LogAlways("LOADED AI BEHAVIOURS");
 AI.LogEvent("LOADED AI BEHAVIOURS");
 
```

## Scripts/AI/Behaviors/Personalities/Cover2/Cover2Attack.lua

```diff
@@ -10,4 +10,6 @@
 
 	Constructor = function (self, entity)
+
+		System.LogAlways("$4[CXP_TEST] Cover2Attack ALIVE: "..entity:GetName());
 
 		entity:MakeAlerted();
```

## Scripts/AI/Behaviors/Personalities/Cover2/Cover2Seek.lua

```diff
@@ -163,4 +163,7 @@
 	--------------------------------------------------
 	OnCoverCompromised = function(self, entity, sender, data)
+
+		System.LogAlways("$4[CXP_TEST] OnCoverCompromised fired: "..entity:GetName());
+
 --		local target = AI.GetTargetType(entity.id);
 --		if(target == AITARGET_NONE) then
```

## Scripts/AI/Logic/AI_Utils.lua

```diff
@@ -624,4 +624,8 @@
 
 ---------------------------------------------
+-- Измененная логика поведения. Задействована развилка:
+-- 	- Атака по одному если нет лидера группы
+-- 	- Атака группы, где лидер дает команды группе
+---------------------------------------------
 function AI_Utils:CommonEnemySeen(entity, data)
 	if (data.iValue == AITSR_SEE_STUNT_ACTION) then
@@ -645,5 +649,13 @@
 				AI.Signal(SIGNALFILTER_GROUPONLY_EXCEPT, 1, "ENEMYSEEN_DURING_COMBAT",entity.id);
 			end
+
+			local leaderCount = AI.GetGroupTacticState(entity.id, 0, GE_LEADER_COUNT);
+			if (leaderCount and leaderCount > 0) then
+				System.LogAlways("$4[CXP_TEST] CommonEnemySeen: "..entity:GetName().." -> TO_ATTACK_GROUP (leaderCount="..tostring(leaderCount)..")");
+				AI.Signal(SIGNALFILTER_SENDER, 1, "TO_ATTACK_GROUP",entity.id);
+			else
+				System.LogAlways("$4[CXP_TEST] CommonEnemySeen: "..entity:GetName().." -> TO_ATTACK (leaderCount=0)");
 			AI.Signal(SIGNALFILTER_SENDER, 1, "TO_ATTACK",entity.id);
+			end
 		end
 	end
```

## Scripts/Entities/actor/BasicActor.lua

```diff
@@ -1523,4 +1523,18 @@
 		self.actor:NanoSuitHit(hit.damage);
 	end
+
+	-- =========================================================
+	-- ХАРДКОР: ослабление ботов в нанокостюмах
+	-- =========================================================
+	-- Проверяем, что это бот и на нем надет рабочий нанокостюм
+	if (not isPlayer and self.actor.GetNanoSuitMode and self.actor:GetNanoSuitMode() > 0) then
+		if (hit.type == "explosion") then
+			hit.damage = hit.damage * 2.0;
+		else
+			-- Обычные пули из автомата наносят в 2 раза больше урона
+			hit.damage = hit.damage * 2.0;
+		end
+	end
+	-- =========================================================
 	
 --	if (self.actor:GetPhysicalizationProfile() == "sleep") then
@@ -1614,4 +1628,9 @@
 
 function BasicActor:ApplyDeathImpulse()
+
+	-- CXP: глобальный множитель силы отлёта тела от смертельного попадания.
+	-- Читается из cvar g_deathImpulseScale (C++ мод MyMod), дефолт 0.35 = тела
+	-- отлетают втрое слабее ванили. Крутить в консоли: g_deathImpulseScale 0.2 и т.д.
+	local cxpDeathMult = System.GetCVar("g_deathImpulseScale") or 1.0;
 	
 	local lastVelocity = self.lastHit.velocity;
@@ -1765,4 +1784,6 @@
 						myImpulse = 120;
 					end
+					-- CXP: приглушаем отлёт тела (см. cxpDeathMult вверху функции)
+					myImpulse = myImpulse * cxpDeathMult;
 					--Log(myPartId.." -> "..Vec2Str(myDirection).." ("..myImpulse..")");
 					self:AddImpulse( myPartId, hitpos, myDirection, myImpulse, 1 );
@@ -2553,4 +2574,9 @@
 	elseif (event == "jumped") then
 		local sound = self:PlaySoundEvent("sounds/physics:player_foley:jump_on", g_Vectors.v000, g_Vectors.v010, SOUND_DEFAULT_3D, SOUND_SEMANTIC_PLAYER_FOLEY);
+
+		-- Вес снаряжения: доп. расход энергии за прыжок в режиме СИЛЫ (только игрок)
+		if (CXP_Loadout and self == g_localActor) then
+			CXP_Loadout:OnJump(self);
+		end
 	end
 end
```

## Scripts/Entities/actor/player.lua

```diff
@@ -1,2 +1,8 @@
+-- Кастомный скрипт
+-- Script.ReloadScript("Scripts/CXP_Vars.lua");
+Script.ReloadScript("Scripts/CXP_SuitLogic.lua");
+Script.ReloadScript("Scripts/CXP_Loadout.lua");
+--------------------------------------------------
+
 Script.ReloadScript( "SCRIPTS/Entities/actor/BasicActor.lua");
 
@@ -18,5 +24,5 @@
 		groupid = 0,
 		species = 0,
-		commrange = 40; -- Luciano - added to use SIGNALFILTER_GROUPONLY
+		commrange = 40, -- Luciano - added to use SIGNALFILTER_GROUPONLY
 		-- AI-related properties over
 
@@ -49,23 +55,23 @@
 	ammoCapacity =
 	{
-		bullet=40*7,
-		fybullet=30*10,
-		lightbullet=20*10,
-		smgbullet=50*7,
-		explosivegrenade=10,
-		flashbang=10,
-		smokegrenade=10,
-		empgrenade=10,
-		scargrenade=10,
+		bullet = 20 * 7,
+		fybullet = 30 * 4,
+		lightbullet = 10 * 5,
+		smgbullet = 30 * 4,
+		explosivegrenade = 3,
+		flashbang = 3,
+		smokegrenade = 3,
+		empgrenade = 3,
+		scargrenade = 3,
 		rocket=3,
-		sniperbullet=10*3,
+		sniperbullet = 5 * 3,
 		tacbullet=4*5,
 		tagbullet=10,
-		gaussbullet=4*5,
-		hurricanebullet=500,
-		incendiarybullet=30*10,
-		shotgunshell=8*5,
+		gaussbullet = 2 * 4,
+		hurricanebullet = 200 * 2,
+		incendiarybullet = 30 * 4,
+		shotgunshell = 8 * 3,
 		avexplosive=3,
-		c4explosive=4,
+		c4explosive = 1,
 		claymoreexplosive=3,
 		rubberbullet=30*20,
@@ -79,5 +85,6 @@
 			{
 				stanceId = STANCE_STAND,
-				normalSpeed = 1.75,
+				-- 1.75
+				normalSpeed = 1.55,
 				maxSpeed = 4.5,
 				heightCollider = 1.2,
@@ -123,4 +130,5 @@
 			{
 				stanceId = STANCE_SWIM,
+				-- было 1.0
 				normalSpeed = 1.0,
 				maxSpeed = 2.5,
@@ -207,4 +215,13 @@
 
 	self:OnInit();
+	-- Игровые переменные (сложность/ИИ/костюм/графика) - ДО InitCVars,
+	-- чтобы CXP_SuitLogic имел последнее слово по регенерации
+	-- if (CXP_Vars) then
+	-- 	CXP_Vars:Apply();
+	-- end
+	if (CXP_SuitLogic) then
+		CXP_SuitLogic:InitCVars();
+		CXP_SuitLogic.SetHelthValue(self);
+	end
 end
 
@@ -319,6 +336,33 @@
 		self.stopEPATime = self.stopEPATime - frameTime;
 	end
-	
-end
+end
+	
+-- =====================================================================
+-- ВЫЗОВ КОНТРОЛЛЕРА РЕГЕНЕРАЦИИ
+-- =====================================================================
+function Player.Server:OnUpdate(frameTime)
+	-- Вызываем базовый апдейт родительского класса
+	if (BasicActor.Server.OnUpdate) then
+		BasicActor.Server.OnUpdate(self, frameTime);
+end
+
+	-- ВЫЗОВ
+	if (CXP_SuitLogic) then
+		CXP_SuitLogic:UpdateRegen(self, frameTime);
+	end
+
+	-- Вес снаряжения: замедление игрока и шум для ИИ
+	if (CXP_Loadout) then
+		CXP_Loadout:Update(self, frameTime);
+	end
+
+	-- Ре-полив игровых переменных: сейвы и cfg сложности перетирают их после нас
+	-- if (CXP_Vars) then
+	-- 	CXP_Vars:Update(self, frameTime);
+	-- end
+end
+
+-- =====================================================================
+-- =====================================================================
 
 
@@ -351,4 +395,8 @@
 	
 	BasicActor.Reset(self);
+
+
+	-- -- Наш сброс флага дефолтного режима
+	-- self.bSuitDefaultSet = false;
 	
 	self:SetTimer(0,500);
@@ -569,4 +617,13 @@
 function Player.Client:OnHit(hit, remote)
 	BasicActor.Client.OnHit(self,hit,remote);
+
+	-- =====================================================================
+	-- ВЫЗОВ ВЫНЕСЕННОГО КАСТОМНОГО МОДУЛЯ вызов кастомной функции попадания
+	-- =====================================================================
+	if (CXP_SuitLogic and self == g_localActor) then
+		CXP_SuitLogic:OnHit(self, hit);
+	end
+	-- =====================================================================
+	-- =====================================================================
 end
 
@@ -693,5 +750,5 @@
 --FIXME
 function Player:CanPickItem(item)
-	return self:CanChangeItem();
+	-- return self:CanChangeItem();
 end
 
@@ -867,4 +924,13 @@
 	end
 	--
+
+	-- =====================================================================
+	-- ВЫЗОВ ВЫНЕСЕННОГО МОДУЛЯ КАСТОМНЫХ ЭФФЕКТОВ
+	-- =====================================================================
+	if (CXP_SuitLogic) then
+		CXP_SuitLogic:UpdateScreenEffects(self, frameTime);
+	end
+	-- =====================================================================
+	-- =====================================================================
 
 	self.blurType = tonumber(System.GetCVar("cl_motionBlur")); 
```

## Scripts/GameRules/SinglePlayer.lua

```diff
@@ -1023,4 +1023,8 @@
 	local nanoSuitMode = actor.actor:GetNanoSuitMode();
 	if(nanoSuitMode == 3) then -- armor mode
+		-- CXP: нанокостюм БОТОВ не поглощает урон вообще (у игрока всё по-старому)
+		if (not actor.actor:IsPlayer()) then
+			return 0;
+		end
 		local suitMaxEnergy = 200.0; --keep in mind to change this if the suit max energy is altered
 		local armorHealthVal = tonumber(System.GetCVar("g_suitArmorHealthValue"));
@@ -1503,4 +1507,15 @@
 	self.lastSaveDeathCount = 0;
 	CryAction.SendGameplayEvent(NULL_ENTITY, eGE_GameStarted);
+
+	-- =====================================================================
+	-- ВЫЗОВ ФУКНЦИИ ЗАДАЮЩЕЙ ЗНАЧЕНИЯ ПЕРЕМЕННЫМ ИЗ ВЫНЕСЕНОГО МОДУЛЯ
+	-- =====================================================================
+	Script.ReloadScript("Scripts/CXP_SuitLogic.lua");
+	if (CXP_SuitLogic) then
+		CXP_SuitLogic:InitCVars();
+	end
+	-- =====================================================================
+	-- ====================================================================
+
 end
 
```

## Scripts/UI/HUD/Screens/default.lua

```diff
@@ -218,4 +218,10 @@
 ----------------------------------------------------------------------------------------------------
 function default:UpdateHitAlerts(hit, headdir, hitdir)	
+
+	-- ПЕРЕХВАТ ДЛЯ БРОНИ: Абсолютный контроль отрисовки
+	-- Если игрок существует и включена Броня (ID 3), жестко обнуляем флаг попадания
+	if (g_localActor and g_localActor.actor:GetNanoSuitMode() == 3) then
+		hit = nil;
+	end
 
 	local alpha = 0.65;
```

## Scripts/UI/HUD/Widgets/Radar.lua

```diff
@@ -564,5 +564,5 @@
 ----------------------------------------------------------------------------------------------------
 function HUDRadar:Draw(frameTime, frameId, pass)
-	do return end;
+
 	if (pass ~= 1) then
 		return;
```
