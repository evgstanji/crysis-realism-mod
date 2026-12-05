// -------------------------------------------------------------------------
// Crytek Source File.
// Copyright (C) Crytek GmbH, 2001-2008.
// -------------------------------------------------------------------------
#ifndef __GAMECVARS_H__
#define __GAMECVARS_H__

struct SCVars
{	
	static const float v_altitudeLimitDefault()
	{
		return 600.0f;
	}

	float cl_fov;
	float cl_bob;
	float cl_headBob;
	float cl_headBobLimit;
	float cl_tpvDist;
	float cl_tpvYaw;
	float cl_nearPlane;
	float cl_sprintShake;
	float cl_sensitivityZeroG;
	float cl_sensitivity;
	float cl_controllersensitivity;
	float cl_strengthscale;
	int		cl_invertMouse;
	int		cl_invertController;
	int		cl_crouchToggle;
	int		cl_fpBody;
	int   cl_hud;
	int		cl_debugSwimming;
	int   cl_g15lcdEnable;
	int   cl_g15lcdTick;

	ICVar* 	ca_GameControlledStrafingPtr;
	float pl_curvingSlowdownSpeedScale;
	float ac_enableProceduralLeaning;

	float cl_shallowWaterSpeedMulPlayer;
	float cl_shallowWaterSpeedMulAI;
	float cl_shallowWaterDepthLo;
	float cl_shallowWaterDepthHi;

	int		cl_debugFreezeShake;
	float cl_frozenSteps;
	float cl_frozenSensMin;
	float cl_frozenSensMax;
	float cl_frozenAngleMin;
	float cl_frozenAngleMax;
	float cl_frozenMouseMult;
	float cl_frozenKeyMult;
	float cl_frozenSoundDelta;
	int		goc_enable;
	int		goc_tpcrosshair;
	float goc_targetx;
	float goc_targety;
	float goc_targetz;

	// bullet time CVars
	int		bt_ironsight;
	int		bt_speed;
	int		bt_end_reload;
	int		bt_end_select;
	int		bt_end_melee;
	float bt_time_scale;
	float bt_pitch;
	float bt_energy_max;
	float bt_energy_decay;
	float bt_energy_regen;

	int		dt_enable;
	float dt_time;
	float dt_meleeTime;

	// CXP: порог удержания кнопки прыжка в режиме СИЛЫ (сек) для усиленного прыжка
	float g_strengthJumpHoldTime;
	// CXP: стоимость энергии за усиленный прыжок в режиме СИЛЫ
	float g_strengthJumpCost;
	// CXP: лаг оружия за камерой
	float g_weaponInertiaMultiplayer;
	// CXP: как быстро будет сводиться целик с мушкой
	float g_ironSightInertiaMultiplayer;
	// CXP: кратность приближения простого прицела (не оптики). 1.0 = без изменения FOV
	float g_ironSightFovScale;
	// CXP: множитель массы трупа-рэгдолла (тяжелее = меньше летает от пуль). 1.0 = ваниль
	float g_ragdollMassScale;
	// CXP: гравитация трупа-рэгдолла (сильнее прижимает к земле). Ваниль = 15.0
	float g_ragdollGravity;
	// CXP: множитель импульса смерти (насколько тело отлетает от смертельного попадания). 1.0 = ваниль
	float g_deathImpulseScale;
	// CXP: множитель скорости ходьбы в прицеле (мушка и оптика). 0.35 = ваниль
	float g_ironSightSpeedScale;
	// CXP: потолок числа осколков на один взрыв. 0 = без ограничения
	int   g_fragmentsMaxCount;
	// CXP_WPN_07: множитель силы разброса осколков (spread в XML): 0 - равномерно, 1 - как в XML
	float g_cxpFragSpread;
	// CXP_WPN_07: 1 = при каждом взрыве вывод в консоль: патрон, осколки, области и доля в каждой
	int   g_cxpFragLog;
	// CXP: 1 = журнал урона технике - на каждое попадание и взрыв какой узел машины сколько получил
	int   g_cxpVehicleDamageLog;
	int   g_cxpCombatDebug;
	// CXP coop: difficulty of a co-op campaign (1..4, 4 = Delta, Config/diff_bauer.cfg)
	// CXP coop: variables also used by the solo configuration.
	float cl_cxpWeaponMass;				// W03: the weapon lags behind the body when it starts and stops; 0 = off, 0.3 = normal
	float cl_cxpShotKick;				// W09: the weapon goes back into the shoulder on every shot; 0 = off, 1 = normal
	float cl_cxpHitHands;				// W13: a hit jolts the weapon and the camera does not roll; 0 = the old shake with roll, 1 = normal
	int   g_cxpTankAIHold;					// CXP_VEH 46: 1 = a bot's cannon fires only when its barrel is on the target
	float g_cxpTankAIHoldAngle;			// CXP_VEH 46: how close, degrees
	float hud_cxpRangefinder;			// CXP_IMM 14: how far the binocular rangefinder measures along the centre of the view, metres; 0 = as in vanilla (300 m, to the pivot of an entity)
	int   g_cxpCoopDifficulty;
	// CXP: звук пролёта пули - в каком радиусе от головы слышна сверхзвуковая пуля, м (ваниль 4.7),
	// и журнал пролётов
	float g_cxpWhizRadius;
	int   g_cxpWhizDebug;
	// CXP: свободный прицел (проба, одиночная игра) - мышь сначала двигает оружие внутри "мёртвой
	// зоны", камера поворачивается на излишек; пули летят туда, куда смотрит ствол
	int   cl_cxpFreeAim;
	float cl_cxpFreeAimYaw;						// зона влево/вправо, градусы
	float cl_cxpFreeAimPitch;					// зона вверх/вниз, градусы
	float cl_cxpFreeAimCenterSpeed;		// вход в прицел и выход, снайперский прицел и LAW: как быстро оружие встаёт к центру, 1/с
	float cl_cxpFreeAimZoneCamera;		// доля движения мыши, которую камера берёт в центре зоны (0..0.99); к краю растёт до всей
	float cl_cxpFreeAimWeaponInertia;	// вес рук и ствола без прицела: за сколько секунд оружие догоняет мышь (0 - сразу); CXP_Loadout.lua ставит по весу ствола
	float cl_cxpFreeAimSmooth;				// сглаживание рывков: мелкие рывки камеры оружие повторяет вместе с ней, секунды (0 - выкл.)
	float cl_cxpFreeAimZoomInertia;		// в прицеле: за сколько секунд мушка подтягивается под глаз (0 - всегда по центру); CXP_Loadout.lua ставит по весу ствола
	float cl_cxpFreeAimZoomLag;				// в прицеле: насколько мушка может отстать от центра взгляда, градусы без увеличения
	int   cl_cxpFreeAimDebug;				// 1 = журнал: смена режима с настройками и насколько оружие уходило за край на каждом повороте
	// CXP_IMM 03 (21.11.2026): weapon feel, _staging\immersion\03_weapon_feel
	int   cl_cxpRecoilHands;			// W08: 1 = the weapon takes the kick first, the camera the rest; 0 = all in the camera, as before
	float cl_cxpRecoilHandsShare;		// W08: share of a small kick the weapon takes without the sights, 0..1
	float cl_cxpRecoilHandsShareZoom;	// W08: the same in the iron sights and the reflex sight
	float cl_cxpRecoilHandsLimit;		// W08: how far the weapon may go from the centre of the view without the sights, degrees
	float cl_cxpRecoilHandsLimitZoom;	// W08: the same in the sights, degrees
	int   g_cxpAutoReload;				// W15: 0 = dry click, only R reloads; 1 = as in vanilla; 2 = dry click, the next trigger press or R reloads
	int   cl_cxpReadyPose;				// W01: 1 = low ready without the sights, 0 = as in vanilla
	float cl_cxpReadyRight;				// W01: rifle hold, shift along the camera in metres: to the right (minus = to the centre)
	float cl_cxpReadyUp;				// W01: up (minus = lower)
	float cl_cxpReadyFront;				// W01: forward (minus = closer to the body)
	float cl_cxpReadyPistolRight;		// W01: pistol hold (two hands on the centre line of the body): to the right
	float cl_cxpReadyPistolUp;			// W01: pistol: up
	float cl_cxpReadyPistolFront;		// W01: pistol: forward
	float cl_cxpReadyYaw;				// W01: turn of the muzzle in the ready pose, degrees, plus = to the right
	float cl_cxpReadyPitch;				// W01: turn of the muzzle in the ready pose, degrees, plus = up
	float cl_cxpReadyFire;				// W02: how much of the shift is left while firing: 0 = fully at the shoulder, 1 = stays low
	float cl_cxpReadyHold;				// W02: seconds after the last shot before the weapon goes back down
	int   cl_cxpCasingSound;			// W17: 0 = off, 1 = rifles, pistol, SMG, Hurricane, 2 = the shotgun too
	int   cl_cxpMuzzleSmoke;			// W26: 1 = a wisp of smoke from a hot barrel after a burst, 0 = as in vanilla
	int   cl_cxpMuzzleSmokeShots;		// W26: rounds in a row an automatic weapon must fire for it
	int   cl_cxpWeightTest;					// проверка A/B веса стволов (читает CXP_Loadout.lua): 1 - одно время рук и мушки, 2 - одна раскачка, 3 - всё, 0 - по весу
	// CXP: страх солдат ИИ (шаг 3 правок ИИ, CXPAIFear.cpp) - разброс от страха и огонь по площади
	int   g_cxpAIFear;						// 1 = страх солдат: пули рядом, ранения, гибель товарищей и взрывы расширяют разброс их выстрелов
	float g_cxpAIFearSpread;				// разброс при страхе 100, градусы (полная ширина); растёт со страхом от нуля
	float g_cxpAIFearHalfLife;			// за сколько секунд страх спадает вдвое
	float g_cxpAIAreaFire;					// огонь по площади: до какого радиуса растёт круг вокруг места, где солдат последний раз видел цель, м (0 = выкл.)
	float g_cxpAIAreaFireGrow;			// как быстро растёт этот круг после потери цели, м/с (начинается с 1 м)
	int   g_cxpAIFearDebug;				// 1 = над солдатами числа страха и разброса
	float g_cxpAIFearHide;					// укрытие от страха: при таком страхе солдат бежит в укрытие и ложится, назад в бой - ниже половины (0 = выкл.)
	float g_cxpAIFearUnseen;				// во сколько раз сильнее пугают пули и ранения от стрелка, которого солдат не видит
	int   g_cxpAIFearSupport;
	int   g_cxpAIDebugLog;
	int   g_cxpAIFlank;						// 1 = обход: 5 с бил по месту, где цели не видно, - перебежка левее или правее цели					// 1 = журнал поведения солдат ближе 80 м: цель, огонь, решения, бег, поза ([CXP_AI_T])				// 1 = свои рядом (солдаты, нанокостюмы, живая техника) смягчают косвенный страх
	float g_cxpAIAimError;					// CXP_AI_7: ошибка прицела ИИ в градусах (полная ширина); 0 = только промах Crytek в метрах
	float g_cxpAIFireRangeInfantry;
	float g_cxpAIFireRangeSniper;
	float g_cxpAIFireRangeGunner;
	float g_cxpAICloseAim;					// CXP_AI_7: ближе этого (м) ИИ целит прямо в корпус видимой цели; 0 = выключено
	int   g_cxpAISnapFire;					// CXP_AI_7: 1 = солдат, видящий врага ближе 25 м, сразу открывает огонь
	int   g_cxpAIHunt;						// CXP_AI_7: 1 = солдат, потерявший цель и стоящий на месте, идёт её искать
	float g_cxpAIFearPanic;					// CXP_AI_8: с такого страха паника: бежит в укрытие или падает и не высовывается; 0 = выключено
	int   g_cxpAIRadio;						// CXP_AI_8: 1 = кто видит цель дольше 1,5 с, передаёт её место ближайшим своим
	float g_cxpAIRadioDist;					// CXP_AI_8: радиус этой связи, м
	float g_cxpAICloseFire;					// CXP_AI_8: ближе этого (м) режим прямого огня Crytek; 0 = выключено
	int   g_cxpCorpseNoCollide;				// CXP_AI_8: 1 = лёгший труп не сталкивается с живыми
	float g_cxpAICoverFireMax;				// CXP_AI_9: столько секунд ИИ стреляет по месту, где цели не видит; 0 = без ограничения
	int   g_cxpAIGrenadeDodge;				// CXP_AI_9: 1 = солдат с гранатой игрока в 10 м на виду бросает всё и бежит

	// CXP_VEH (21.11.2026): vehicles - driving, tank aim, zoom, armour (_staging\vehicles\02_pack_02-19)
	int   g_cxpVehPlayerTweaks;			// 1 = the "player" tweak group of land vehicles applies (XML driving items 01, 03-07, 10, 11); 0 = vanilla handling, on the next entry
	int   g_cxpVehDriveLog;					// 1 = [CXP_VEH] drive line in Game.log when a player takes the wheel
	int   cl_cxpTankAim;						// 1 = the turret catches up with the look (US_tank, Asian_tank, driver seat)
	float cl_cxpTankAimYawSpeed;		// turret, deg/s
	float cl_cxpTankAimYawAccel;		// turret, deg/s^2
	float cl_cxpTankAimPitchSpeed;	// gun, deg/s
	float cl_cxpTankAimPitchAccel;	// gun, deg/s^2
	int   cl_cxpTankAimStab;				// 1 = the look holds its direction in the world (stabiliser), 0 = turns with the hull
	float cl_cxpTankAimEyeUp;				// 1st person camera above the turret centre, m (0 = vanilla gun sight place)
	float cl_cxpTankAim3pDist;			// 3rd person camera distance, m (mouse wheel changes it 5..20)
	int   cl_cxpTankAimMarker;			// 1 = "+" where the barrel points
	int   cl_cxpVehicleZoom;				// 1 = zoom in vehicles: weapon zoom of a seat, mouse wheel 1x/2.5x/5x with the tank aim (only narrows)
	int   g_cxpVehicleArmor;				// vehicle armour: 0 off, 1 log only, 2 apply (CXP_VehicleArmor.xml)
	// CXP_VEH 22-25 (21.11.2026, _staging\vehicles\03_heavy_tank)
	float g_cxpTankPivotRate;				// player turning a tank on the spot: top yaw rate, deg/s (0 = vanilla)
	float g_cxpTankPivotAccel;			// how fast that rate is reached, deg/s^2
	float g_cxpTankReverseSpeed;		// player in reverse: normal axle friction up to this speed, m/s (0 = vanilla)
	int   cl_cxpTankHideSight;			// 1 = with the tank aim the old big sight of the tank is not drawn
	// CXP_VEH 31-34 (21.11.2026, _staging\vehicles\04_armor_crew)
	int   g_cxpVehiclePlates;				// 1 = tank armour by real plates from the models, 0 = the old box
	int   g_cxpVehicleCrew;					// 0 off, 1 = a Gauss round that pierces kills the crew and leaves the vehicle whole, 2 = the tank shell too
	float g_cxpVehicleCrewThin;			// share of the fragments through the thin sheet of an unarmoured vehicle, when the line misses the engine (1 = all)
	float g_cxpVehicleCrewDrop;			// inside a vehicle a fragment loses damage this many times sooner: the engine block and the walls catch it (1 = open cone)
	int   g_cxpVehicleFire;					// CXP_VEH 36: 1 = fuel tanks burn, fire spreads, the ammo rack blows up; 0 = fuel tanks as in vanilla
	int   g_cxpVehicleOut;					// CXP_VEH 39: 1 = a vehicle whose crew is dead or gone, or whose engine burns, counts as destroyed for the missions
	int   g_cxpVehicleFireStages;		// CXP_VEH 40: 1 = the fire grows: outer tank, inner tanks, ammunition
	int   g_cxpVehicleCookoff;			// CXP_VEH 41: 1 = the ammunition burns or blows up; 0 = a hit on the rack blows it up at once
	int   g_cxpVehicleToss;					// CXP_VEH 43: 1 = the blast of the ammunition throws the turret up
	int   g_cxpVehiclePanels;				// CXP_VEH 44: 1 = US_tank: the rack goes out through the blow-out panels
	int   g_cxpTankAIAim;						// 1 = bots in vehicles aim the cannon at the hull of a vehicle
	float g_cxpTankAIError;					// their error, degrees of full width
	int   cl_cxpTankDeathCam;				// 1 = the driver died in the tank: the camera stays, the old sight stays hidden

	int   sv_votingTimeout;
  int   sv_votingCooldown;
  float sv_votingRatio;
  float sv_votingTeamRatio;

	int   sv_input_timeout;

	float hr_rotateFactor;
	float hr_rotateTime;
	float hr_dotAngle;
	float hr_fovAmt;
	float hr_fovTime;

	int		i_staticfiresounds;
	int		i_soundeffects;
	int		i_lighteffects;
	int		i_particleeffects;
	int		i_rejecteffects;
	float i_offset_front;
	float i_offset_up;
	float i_offset_right;
	int		i_unlimitedammo;
	int   i_iceeffects;
	int		i_lighteffectsShadows;
  
	float int_zoomAmount;
	float int_zoomInTime;
	float int_moveZoomTime;
	float int_zoomOutTime;

	float pl_inputAccel;

	float g_tentacle_joint_limit;
	int		g_godMode;
	int		g_detachCamera;
	int		g_enableSpeedLean;
	int   g_difficultyLevel;
	int		g_difficultyHintSystem;
	float g_difficultyRadius;
	int		g_difficultyRadiusThreshold;
	int		g_difficultySaveThreshold;
	int		g_playerHealthValue;
	float g_walkMultiplier;
	float g_suitRecoilEnergyCost;
	float g_suitSpeedMult;
	float g_suitSpeedMultMultiplayer;
	float g_suitArmorHealthValue;
	float g_suitSpeedEnergyConsumption;
	float g_suitSpeedEnergyConsumptionMultiplayer;
	float g_suitCloakEnergyDrainAdjuster;
	float g_AiSuitEnergyRechargeTime;
	float g_AiSuitHealthRegenTime;
	float g_AiSuitArmorModeHealthRegenTime;
	float g_playerSuitEnergyRechargeTime;
	float g_playerSuitEnergyRechargeTimeArmor;
	float g_playerSuitEnergyRechargeTimeArmorMoving;
	float g_playerSuitEnergyRechargeTimeMultiplayer;
	float g_playerSuitEnergyRechargeDelay;
	float g_playerSuitHealthRegenTime;
	float g_playerSuitHealthRegenTimeMoving;
	float g_playerSuitArmorModeHealthRegenTime;
	float g_playerSuitArmorModeHealthRegenTimeMoving;
	float g_playerSuitHealthRegenDelay;
	float g_frostDecay;
	float g_stanceTransitionSpeed;
	float g_stanceTransitionSpeedSecondary;
	int   g_debugaimlook;
	int		g_enableIdleCheck;
	int		g_playerRespawns;
	float g_playerLowHealthThreshold;
	float g_playerLowHealthThreshold2;
	float g_playerLowHealthThresholdMultiplayer;
	float g_playerLowHealthThreshold2Multiplayer;	
	int		g_punishFriendlyDeaths;
	int		g_enableMPStealthOMeter;
	int   g_meleeWhileSprinting;
	float g_AiSuitStrengthMeleeMult;
	float g_fallAndPlayThreshold;
	int		g_spRecordGameplay;
	float g_spGameplayRecorderUpdateRate;
	int		g_useHitSoundFeedback;

	int sv_pacifist;

	int g_empStyle;
	float g_empNanosuitDowntime;

	float g_pp_scale_income;
	float g_pp_scale_price;
	float g_energy_scale_income;
	float g_energy_scale_price;

	float g_dofset_minScale;
	float g_dofset_maxScale;
	float g_dofset_limitScale;

	float g_dof_minHitScale;
	float g_dof_maxHitScale;
	float g_dof_sampleAngle;
	float g_dof_minAdjustSpeed;
	float g_dof_maxAdjustSpeed;
	float g_dof_averageAdjustSpeed;
	float g_dof_distAppart;
	int		g_dof_ironsight;

	// explosion culling
	int		g_ec_enable;
	float g_ec_radiusScale;
	float g_ec_volume;
	float g_ec_extent;
	int		g_ec_removeThreshold;

	float g_radialBlur;
	int		g_playerFallAndPlay;

	float g_timelimit;
	int		g_teamlock;
	float g_roundtime;
	int		g_preroundtime;
	int		g_suddendeathtime;
	int		g_roundlimit;
	int		g_fraglimit;
  int		g_fraglead;
  float g_friendlyfireratio;
  int   g_revivetime; 
  int   g_autoteambalance;
	int		g_autoteambalance_threshold;
	int   g_minplayerlimit;
	int   g_minteamlimit;
	int		g_mpSpeedRechargeDelay;

	int   g_tk_punish;
	int		g_tk_punish_limit;

	int   g_debugNetPlayerInput;
	int   g_debugCollisionDamage;
	int   g_debugHits;

	float g_trooperProneMinDistance;
	/*	float g_trooperMaxPhysicAnimBlend;
	float g_trooperPhysicAnimBlendSpeed;
	float g_trooperPhysicsDampingAnim;
	*/
	float g_trooperTentacleAnimBlend;
	float g_trooperBankingMultiplier;
	float g_alienPhysicsAnimRatio;  

	int		g_debug_fscommand;
	int		g_debugDirectMPMenu;
	int		g_skipIntro;
	int		g_resetActionmapOnStart;
	int		g_useProfile;
	int		g_startFirstTime;
	float g_cutsceneSkipDelay;
	int		g_enableAutoSave;

	int   g_enableTracers;
	int		g_enableAlternateIronSight;

	float	g_ragdollMinTime;
	float	g_ragdollUnseenTime;
	float	g_ragdollPollTime;
	float	g_ragdollDistance;

	int		pl_debug_ladders;
	int		pl_debug_movement;
	int		pl_debug_jumping;
	ICVar*pl_debug_filter;

	int		aln_debug_movement;
	ICVar*aln_debug_filter;

	int   v_profileMovement;  
	int   v_draw_suspension;
	int   v_draw_slip;
	int   v_pa_surface;    
	int   v_invertPitchControl;  
	float v_wind_minspeed; 
	float v_sprintSpeed;
	int   v_dumpFriction;
	int   v_rockBoats;
  int   v_debugSounds;
	float v_altitudeLimit;
	ICVar* pAltitudeLimitCVar;
	float v_altitudeLimitLowerOffset;
	ICVar* pAltitudeLimitLowerOffsetCVar;
	float v_airControlSensivity;
	float v_stabilizeVTOL;
	int   v_help_tank_steering;
  int   v_debugMountedWeapon;
	ICVar* pVehicleQuality;
	int		v_newBrakingFriction;
	int		v_newBoost;

	float pl_swimBaseSpeed;
	float pl_swimBackSpeedMul;
	float pl_swimSideSpeedMul;
	float pl_swimVertSpeedMul;
	float pl_swimNormalSprintSpeedMul;
	float pl_swimSpeedSprintSpeedMul;
	float pl_swimUpSprintSpeedMul;
	float pl_swimJumpStrengthCost;
	float pl_swimJumpStrengthSprintMul;
	float pl_swimJumpStrengthBaseMul;
	float pl_swimJumpSpeedCost;
	float pl_swimJumpSpeedSprintMul;
	float pl_swimJumpSpeedBaseMul;

	float pl_fallDamage_Normal_SpeedSafe;
	float pl_fallDamage_Normal_SpeedFatal;
	float pl_fallDamage_Strength_SpeedSafe;
	float pl_fallDamage_Strength_SpeedFatal;
	float pl_fallDamage_SpeedBias;
	int pl_debugFallDamage;
	
  float pl_zeroGSpeedMultSpeed;
	float pl_zeroGSpeedMultSpeedSprint;
	float pl_zeroGSpeedMultNormal;
	float pl_zeroGSpeedMultNormalSprint;
	float pl_zeroGUpDown;
	float pl_zeroGBaseSpeed;
	float pl_zeroGSpeedMaxSpeed;
	float pl_zeroGSpeedModeEnergyConsumption;
	float	pl_zeroGDashEnergyConsumption;
	int		pl_zeroGSwitchableGyro;
	int		pl_zeroGEnableGBoots;
	float pl_zeroGThrusterResponsiveness;
	float pl_zeroGFloatDuration;
	int		pl_zeroGParticleTrail;
	int		pl_zeroGEnableGyroFade;
	float pl_zeroGGyroFadeAngleInner;
	float pl_zeroGGyroFadeAngleOuter;
	float pl_zeroGGyroFadeExp;
	float pl_zeroGGyroStrength;
	float pl_zeroGAimResponsiveness;

	int		hud_mpNamesDuration;
	int		hud_mpNamesNearDistance;
	int		hud_mpNamesFarDistance;
	int		hud_onScreenNearDistance;
	int		hud_onScreenFarDistance;
	float	hud_onScreenNearSize;
	float	hud_onScreenFarSize;
	int		hud_colorLine;
	int		hud_colorOver;
	int		hud_colorText;
	int		hud_voicemode;
	int		hud_enableAlienInterference;
	float	hud_alienInterferenceStrength;
	int		hud_godFadeTime;
	int		hud_crosshair_enable;
	int		hud_crosshair;
	int		hud_chDamageIndicator;
	int		hud_panoramicHeight;
	int		hud_showAllObjectives;
	int		hud_subtitles;
	int		hud_subtitlesDebug;
	int   hud_subtitlesRenderMode;
	int   hud_subtitlesHeight;
	int   hud_subtitlesFontSize;
	int   hud_subtitlesShowCharName;
	int   hud_subtitlesQueueCount;
	int   hud_subtitlesVisibleCount;
	int		hud_radarBackground;
	float	hud_radarJammingThreshold;
	float	hud_radarJammingEffectScale;
	int		hud_aspectCorrection;
	float hud_ctrl_Curve_X;
	float hud_ctrl_Curve_Z;
	float hud_ctrl_Coeff_X;
	float hud_ctrl_Coeff_Z;
	int		hud_ctrlZoomMode;
	int   hud_faderDebug;
	int		hud_attachBoughtEquipment;
	int		hud_startPaused;
	float hud_nightVisionRecharge;
	float hud_nightVisionConsumption;
	int		hud_showBigVehicleReload;
	float hud_binocsScanningDelay;
	float hud_binocsScanningWidth;
	// CXP_IMM (21.11.2026), _staging\immersion\02_hud_pack
	int   hud_cxpMapFix;				// CXP_IMM 14: 1 = the M map and the binocular rangefinder work without the emptied radar Flash
	int   hud_cxpMapEnemies;			// CXP_IMM 06: 0 = no enemy positions on the M map, 1 = as in vanilla
	int   hud_cxpBinocularScan;			// CXP_IMM 05: 0 = zoom and rangefinder only, 1 = one-colour outline of what is in clear view, 2 = as in vanilla
	int   hud_cxpTutorialHints;			// CXP_IMM 03: 0 = no tutorial hints and no "lower the difficulty" hint, 1 = as in vanilla
	int   hud_cxpAmmoPickupInfo;		// CXP_IMM 04: 0 = no "+30 rounds" popup, 1 = as in vanilla
	int   hud_cxpVehicleMarks;			// CXP_IMM 08: 0 = no target beep and outline, hit mark or damage arcs in vehicles, 1 = as in vanilla
	//new crosshair spread code (Julien)
	float hud_fAlternateCrosshairSpreadCrouch;
	float hud_fAlternateCrosshairSpreadNeutral;
	int hud_iAlternateCrosshairSpread;

	float aim_assistSearchBox;
	float aim_assistMaxDistance;
	float aim_assistSnapDistance;
	float aim_assistVerticalScale;
	float aim_assistSingleCoeff;
	float aim_assistAutoCoeff;
	float aim_assistRestrictionTimeout;

	int aim_assistAimEnabled;
	int aim_assistTriggerEnabled;
	int hit_assistSingleplayerEnabled;
	int hit_assistMultiplayerEnabled;

  int aim_assistCrosshairSize;
  int aim_assistCrosshairDebug;
		
	float g_combatFadeTime;
	float g_combatFadeTimeDelay;
	float g_battleRange;

	ICVar*i_debuggun_1;
	ICVar*i_debuggun_2;

	float	tracer_min_distance;
	float	tracer_max_distance;
	float	tracer_min_scale;
	float	tracer_max_scale;
	int		tracer_max_count;
	float	tracer_player_radiusSqr;
	int		i_debug_projectiles;
	int		i_auto_turret_target;
	int		i_auto_turret_target_tacshells;
	int		i_debug_zoom_mods;
  int   i_debug_turrets;
  int   i_debug_sounds;
	int		i_debug_mp_flowgraph;
  
	float h_turnSpeed;
	int		h_useIK;
	int		h_drawSlippers;

  ICVar*  g_quickGame_map;
  ICVar*  g_quickGame_mode;
  int     g_quickGame_min_players;
  int     g_quickGame_prefer_lan;
  int     g_quickGame_prefer_favorites;
  int     g_quickGame_prefer_my_country;
  int     g_quickGame_ping1_level;
  int     g_quickGame_ping2_level;
  int     g_quickGame_debug;
	int			g_skip_tutorial;

  int     g_displayIgnoreList;
  int     g_buddyMessagesIngame;

  int			g_battleDust_enable;
	int			g_battleDust_debug;
	ICVar*  g_battleDust_effect;

	int			g_PSTutorial_Enabled;

	int			g_proneNotUsableWeapon_FixType;
	int			g_proneAimAngleRestrict_Enable;
	int			g_enableFriendlyFallAndPlay;

	int			g_spectate_TeamOnly;
	int			g_spectate_FixedOrientation;
	int			g_claymore_limit;
	int			g_avmine_limit;
	int			g_debugMines;
	int			g_deathCam;
	int			g_deathEffects;

	SCVars()
	{
		memset(this,0,sizeof(SCVars));
	}

	~SCVars() { ReleaseCVars(); }

	void InitCVars(IConsole *pConsole);
	void ReleaseCVars();
};

#endif //__GAMECVARS_H__
