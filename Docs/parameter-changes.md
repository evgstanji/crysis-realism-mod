# Parameter changes

Every value this mod changes in the game's XML data, compared with the original
Crysis 1.2 files. Generated from a parameter-by-parameter diff, so formatting
changes are not listed. A human-readable summary is in [README.md](../README.md#all-changes).

`—` means the parameter does not exist on that side.

- [Weapons](#weapons)
- [Alien weapons](#alien-weapons)
- [Vehicle weapons](#vehicle-weapons)
- [Hand grenades (offhand)](#hand-grenades-offhand)
- [Ammo and projectiles](#ammo-and-projectiles)
- [Weapon accessories](#weapon-accessories)
- [Vehicles](#vehicles)
- [Starting equipment](#starting-equipment)
- [Effects](#effects)
- [Difficulty profile (Bauer)](#difficulty-profile-bauer)

## Weapons

### Alien mounted weapon (MOAR mount)

`Scripts/Entities/Items/XML/Weapons/AlienMount.xml`

| Parameter | Original | Mod |
|---|---|---|
| firemode[MOAC] / fire / rate | `800` | `2000` |
| firemode[MOAC] / spread / min | `1.75` | `0.1` |
| firemode[MOAC] / spread / max | `3.30` | `0.9` |
| firemode[MOAC] / spread / attack | `0.75` | `0.05` |
| firemode[MOAC] / recoil / max_recoil | `5` | `10` |
| accessory[LAMRifle] / attach@helper | `attachment_side` | — |
| accessory[LAMRifle] / attach@layer | `lam` | — |
| accessory[LAMRifle] / params / firemode[default] / spread / min | `0.02` | — |
| accessory[LAMRifle] / params / firemode[default] / spread / max | `2.30` | — |
| accessory[LAMRifle] / params / firemode[default] / spread / speed_m | `0.1` | — |
| accessory[LAMRifle] / params / firemode[default] / spread / rotation_m | `0.2` | — |

### Binoculars

`Scripts/Entities/Items/XML/Weapons/Binoculars.xml`

| Parameter | Original | Mod |
|---|---|---|
| zoom[Scope] / zoom / scope_mode | — | `1` |

### C4

`Scripts/Entities/Items/XML/Weapons/C4.xml`

| Parameter | Original | Mod |
|---|---|---|
| firemode[Plant] / plant / damage | `1000` | `3500` |
| params / mass | — | `50` |

### Claymore

`Scripts/Entities/Items/XML/Weapons/Claymore.xml`

| Parameter | Original | Mod |
|---|---|---|
| @category | `explosive` | `medium` |

### DSG-1 sniper rifle

`Scripts/Entities/Items/XML/Weapons/DSG1.xml`

| Parameter | Original | Mod |
|---|---|---|
| params / mass | `35` | `45` |
| ai_descriptor@burstBulletCountMax | `3` | `1` |
| ai_descriptor@burstPauseTimeMin | `0.25` | `2` |
| ai_descriptor@burstPauseTimeMax | `0.5` | `5` |
| ai_descriptor@singleFireTriggerTime | `1.25` | `-1` |
| ammos / ammo[sniperbullet]@amount | `10` | `5` |
| ammos / ammo[sniperbullet]@minAmmo | `5` | `1` |
| actions / action[fire] / sound[sounds / weapons:sniperrifle:fire%env%_fp]@radius | `400` | `700` |
| actions / action[fire] / sound[sounds / weapons:sniperrifle:fire%env%]@radius | `400` | `700` |
| actions / action[hit] / sound[sounds / physics:bullet_impact:melee_impact_mw]#1@radius | `5` | `70` |
| actions / action[hit] / sound[sounds / physics:bullet_impact:melee_impact_mw]#2@radius | `5` | `70` |
| firemode[Single] / fire / rate | `44` | `32` |
| firemode[Single] / fire / clip_size | `10` | `5` |
| firemode[Single] / fire / damage | `250` | `350` |
| firemode[Single] / fire / reload_time | `3.5` | `5.5` |
| firemode[Single] / fire / ai_vs_player_damage | `80` | `450` |
| firemode[Single] / recoil / attack | `5.0` | `8.0` |
| firemode[Single] / recoil / hints / hint@x | `1.0` | `1.5` |
| firemode[Single] / recoil / hints / hint@y | `1.0` | `1.1` |
| firemode[Single] / muzzleflash / firstperson@effect | `muzzleflash.SniperRifle.DSG` | `muzzleflash.Rocketlauncher.LAW` |
| firemode[Single] / muzzleflash / firstperson@time | `1` | `0.500` |
| firemode[Single] / muzzleflash / firstperson@light_color | `1,1,0.8` | `1,0.8,0.8` |
| firemode[Single] / muzzleflash / thirdperson@effect | `muzzleflash.SniperRifle.DSG_tp` | `muzzleflash.Rocketlauncher.LAW_tp` |
| firemode[Single] / muzzleflash / thirdperson@time | `1` | `0.500` |
| firemode[Single] / muzzleflash / thirdperson@light_color | `1,1,0.8` | `1,0.8,0.8` |
| firemode[Single] / tracer / geometryFP | `objects/effects/tracer_standard_new.cgf` | *(empty)* |
| firemode[Single] / tracer / geometry | `objects/effects/tracer_standard_new.cgf` | *(empty)* |
| firemode[Single] / tracer / effectFP | `weapon_fx.tracer.sniperfp` | *(empty)* |
| firemode[Single] / tracer / effect | `weapon_fx.tracer.sniper` | *(empty)* |
| firemode[Single] / tracer / speed | `800` | `500` |
| firemode[Single] / tracer / speedFP | `1200` | `500` |
| zoom[ironsight] / recoilMod / angular_impulse_mod | `1.0` | `2.0` |
| zoom[ironsight] / recoilMod / back_impulse_mod | `1.0` | `2.0` |
| zoom[reflexsight] / recoilMod / angular_impulse_mod | `1.0` | `2.0` |
| zoom[reflexsight] / recoilMod / back_impulse_mod | `1.0` | `2.0` |
| zoom[reflexsight] / recoilMod / recoil_crouch_m_mod | `0.75` | `0.5` |
| zoom[assaultscope] / recoilMod / maxx_mod | `0.5` | `0.75` |
| zoom[assaultscope] / recoilMod / maxy_mod | `0.5` | `0.75` |
| zoom[assaultscope] / recoilMod / angular_impulse_mod | `1.0` | `2.0` |
| zoom[assaultscope] / recoilMod / back_impulse_mod | `1.0` | `2.0` |
| zoom[sniper] / recoilMod / maxx_mod | `0.5` | `0.75` |
| zoom[sniper] / recoilMod / maxy_mod | `0.5` | `0.75` |
| zoom[sniper] / recoilMod / angular_impulse_mod | `1.0` | `2.0` |
| zoom[sniper] / recoilMod / back_impulse_mod | `1.0` | `2.0` |
| accessory[SniperScope] / params / firemode[default] / fire / unzoomed_cock | `1` | `0` |
| accessory[AssaultScope] / params / firemode[default] / fire / unzoomed_cock | `1` | `0` |
| ai_descriptor@speed | — | `700` |
| actions / action[fire_cock] / animation[fire_bullets_%hand%_%suffix%01]@speed | — | `0.7` |
| actions / action[fire_cock] / animation[shoot]@speed | — | `0.7` |
| actions / action[fire_cock] / sound[sounds / weapons:sniperrifle:fire%env%_fp]@speed | — | `0.5` |
| actions / action[fire_cock] / sound[sounds / weapons:sniperrifle:fire%env%]@speed | — | `0.5` |
| actions / action[cock] / animation[cock_%hand%_01]@speed | — | `0.7` |
| actions / action[cock_sound] / sound[Sounds / weapons:sniperrifle:sniper_reload_cock_full]@speed | — | `0.5` |
| actions / action[reload_chamber_empty] / animation[reload_cock_01]@speed | — | `0.8` |
| actions / action[reload_chamber_empty] / animation[reload_chamber_empty]@speed | — | `0.8` |
| actions / action[reload_chamber_full] / animation[reload_01]@speed | — | `0.8` |
| actions / action[reload_chamber_full] / animation[reload_chamber_full]@speed | — | `0.8` |
| firemode[Single] / fire / unzoomed_cock | — | `0` |
| zoom[ironsight] / zoom / scope_nearFov | `20` | — |
| zoom[reflexsight] / zoom / scope_nearFov | `20` | — |

### FY71 assault rifle (AK)

`Scripts/Entities/Items/XML/Weapons/FY71.xml`

| Parameter | Original | Mod |
|---|---|---|
| ai_descriptor@burstBulletCountMin | `1` | `4` |
| ai_descriptor@burstBulletCountMax | `10` | `31` |
| ai_descriptor@draw_time | `1.0` | `0.5` |
| ai_descriptor@sweep_width | `1.5` | `0.5` |
| ai_descriptor@sweep_frequency | `2.5` | `1.0` |
| ai_descriptor@burstPauseTimeMin | `0.8` | `0.1` |
| ai_descriptor@burstPauseTimeMax | `3.5` | `0.25` |
| actions / action[fire] / sound[sounds / weapons:fy71:fire_fp_single%env%]@radius | `250` | `300` |
| actions / action[fire] / sound[sounds / weapons:fy71:fire_3rd_single%env%]@radius | `250` | `300` |
| actions / action[rapid_fire] / sound[Sounds / weapons:fy71:fire_fp_loop]@radius | `275` | `555` |
| actions / action[rapid_fire] / sound[Sounds / weapons:fy71:fire_3rd_loop]@radius | `275` | `555` |
| firemode[default] / fire / rate | `620` | `600` |
| firemode[default] / fire / damage | `80` | `130` |
| firemode[default] / fire / reload_time | `2.75` | `3.75` |
| firemode[default] / fire / damage_drop_per_meter | `0.2` | `0.5` |
| firemode[default] / fire / damage_drop_min_distance | `50` | `20` |
| firemode[default] / fire / ai_vs_player_damage | `40` | `130` |
| firemode[default] / recoil / max_recoil | `4` | `7` |
| firemode[default] / recoil / attack | `0.4` | `1.0` |
| firemode[default] / recoil / decay | `1.25` | `1.0` |
| firemode[default] / recoil / maxx | `30` | `20` |
| firemode[default] / recoil / maxy | `0` | `10` |
| firemode[default] / recoil / randomness | `0.0` | `0.3` |
| firemode[default] / recoil / hints / hint#1@x | `0.02` | `0.01` |
| firemode[default] / recoil / hints / hint#1@y | `0.00` | `0.01` |
| firemode[default] / recoil / hints / hint#2@x | `0.02` | `0.01` |
| firemode[default] / recoil / hints / hint#2@y | `0.00` | `0.02` |
| firemode[default] / recoil / hints / hint#3@x | `0.10` | `0.02` |
| firemode[default] / recoil / hints / hint#3@y | `0.00` | `0.03` |
| firemode[default] / recoil / hints / hint#4@x | `0.28` | `0.05` |
| firemode[default] / recoil / hints / hint#4@y | `0.00` | `0.4` |
| firemode[default] / recoil / hints / hint#5@x | `0.35` | `3.15` |
| firemode[default] / recoil / hints / hint#5@y | `0.00` | `0.24` |
| firemode[default] / recoil / hints / hint#6@x | `0.43` | `4.12` |
| firemode[default] / recoil / hints / hint#6@y | `0.00` | `0.37` |
| firemode[default] / recoil / hints / hint#7@x | `0.50` | `5.18` |
| firemode[default] / recoil / hints / hint#7@y | `0.00` | `0.40` |
| firemode[default] / recoil / hints / hint#8@x | `0.50` | `6.24` |
| firemode[default] / recoil / hints / hint#8@y | `0.00` | `1.65` |
| firemode[default] / recoil / hints / hint#9@x | `0.50` | `7.01` |
| firemode[default] / recoil / hints / hint#9@y | `0.00` | `2.15` |
| firemode[default] / recoil / hints / hint#10@x | `0.50` | `8.01` |
| firemode[default] / recoil / hints / hint#10@y | `0.00` | `2.73` |
| firemode[default] / spread / min | `1.75` | `0.2` |
| firemode[default] / spread / max | `3.0` | `0.5` |
| firemode[default] / spread / attack | `0.8` | `0.1` |
| firemode[default] / spread / decay | `0.5` | `0.2` |
| firemode[default] / spread / speed_m | `1.5` | `0.8` |
| firemode[Rapid] / tracer / effectFP | `weapon_fx.tracer.standardfp` | *(empty)* |
| firemode[Rapid] / tracer / effect | `weapon_fx.tracer.standard` | *(empty)* |
| firemode[Rapid] / tracer / speed | `300` | `600` |
| firemode[Rapid] / tracer / speedFP | `710` | `600` |
| firemode[Rapid] / tracer / frequency | `2` | `1` |
| firemode[Rapid] / outofammotracer / geometryFP | `objects/effects/tracer_standard_red_new.cgf` | *(empty)* |
| firemode[Rapid] / outofammotracer / geometry | `objects/effects/tracer_standard_red_new.cgf` | *(empty)* |
| firemode[Rapid] / outofammotracer / effectFP | `weapon_fx.tracer.standardfp` | *(empty)* |
| firemode[Rapid] / outofammotracer / effect | `weapon_fx.tracer.standard` | *(empty)* |
| firemode[Rapid] / outofammotracer / paran[speed]@value | `300` | `600` |
| firemode[Rapid] / outofammotracer / speedFP | `710` | `600` |
| firemode[Rapid] / outofammotracer / frequency | `2` | `1` |
| firemode[Single] / outofammotracer / geometryFP | `objects/effects/tracer_standard_red_new.cgf` | *(empty)* |
| firemode[Single] / outofammotracer / geometry | `objects/effects/tracer_standard_red_new.cgf` | *(empty)* |
| firemode[Single] / outofammotracer / effectFP | `weapon_fx.tracer.standardfp` | *(empty)* |
| firemode[Single] / outofammotracer / effect | `weapon_fx.tracer.standard` | *(empty)* |
| firemode[Single] / outofammotracer / paran[speed]@value | `300` | `600` |
| firemode[Single] / outofammotracer / speedFP | `710` | `600` |
| firemode[Single] / outofammotracer / frequency | `2` | `1` |
| firemode[Single] / tracer / effectFP | `weapon_fx.tracer.standardfp` | *(empty)* |
| firemode[Single] / tracer / effect | `weapon_fx.tracer.standard` | *(empty)* |
| firemode[Single] / tracer / speed | `300` | `600` |
| firemode[Single] / tracer / speedFP | `710` | `600` |
| firemode[Single] / tracer / frequency | `2` | `1` |
| zoom[reflexsight] / zoom / stages / stage@value | `1.4` | `1.2` |
| zoom[assaultscope] / zoom / scope_nearFov | `9` | `18` |
| zoom[assaultscope] / zoom / stages / stage@value | `3.5` | `3.0` |
| accessory[FY71IncendiaryAmmo] / params / firemode[default] / fire / damage | `150` | `160` |
| accessory[Silencer] / params / firemode[default] / fire / damage_drop_per_meter | `1.5` | `1.2` |
| ai_descriptor@speed | — | `400` |
| firemode[Single] / fire / helper_tp | — | `weapon_term` |
| firemode[Single] / fire / helper_fp | — | `weapon_term` |
| zoom[reflexsight] / zoom / scope_nearFov | `35` | — |
| accessory[SniperScope]@zoommode | `sniper` | — |
| accessory[SniperScope] / attach@helper | `attachment_top` | — |
| accessory[SniperScope] / attach@layer | `scope` | — |
| accessory[LAMRifle] / attach@helper | `attachment_side` | — |
| accessory[LAMRifle] / attach@layer | `flashlight` | — |
| accessory[LAMRifle] / params / firemode[default] / spread / min | `0.5` | — |
| accessory[LAMRifle] / params / firemode[default] / spread / max | `3.0` | — |
| accessory[LAMRifle] / params / firemode[default] / spread / speed_m | `0.05` | — |
| accessory[LAMRifle] / params / firemode[default] / spread / rotation_m | `0.05` | — |

### Gauss rifle

`Scripts/Entities/Items/XML/Weapons/GaussRifle.xml`

| Parameter | Original | Mod |
|---|---|---|
| params / mass | `35` | `55` |
| ammos / ammo[gaussbullet]@extra | `0` | `19` |
| ammos / ammo[gaussbullet]@amount | `5` | `1` |
| ammos / ammo[gaussbullet]@minAmmo | `3` | `1` |
| firemode[Single] / fire / clip_size | `5` | `1` |
| firemode[Single] / fire / bullet_chamber | `1` | `0` |
| firemode[Single] / fire / damage | `500` | `600` |
| firemode[Single] / tracer / speed | `500` | `4000` |
| firemode[Single] / tracer / speedFP | `400` | `4000` |
| firemode[Single] / recoil#1 / max_recoil | `12.0` | `4.0` |
| firemode[Single] / recoil#1 / attack | `5.0` | `4.0` |
| firemode[Single] / recoil#1 / angular_impulse | — | `20.95` |
| firemode[Single] / recoil#1 / back_impulse | — | `20.9` |
| firemode[Single] / recoil#1 / recoil_crouch_m | — | `0.8` |
| firemode[Single] / recoil#1 / recoil_prone_m | — | `0.5` |
| firemode[Single] / recoil#1 / recoil_jump_m | — | `2.0` |
| accessory[LAMRifle] / attach@helper | `attachment_side` | — |
| accessory[LAMRifle] / attach@layer | `flashlight` | — |
| accessory[LAMRifle] / params / firemode[default] / spread / min | `1.0` | — |
| accessory[LAMRifle] / params / firemode[default] / spread / max | `2.5` | — |
| accessory[LAMRifle] / params / firemode[default] / spread / speed_m | `0.1` | — |
| accessory[LAMRifle] / params / firemode[default] / spread / rotation_m | `0.2` | — |

### Hurricane minigun

`Scripts/Entities/Items/XML/Weapons/Hurricane.xml`

| Parameter | Original | Mod |
|---|---|---|
| params / mass | `50` | `80` |
| ai_descriptor@speed | `400` | `600` |
| ai_descriptor@charge_time | `3` | `2` |
| ai_descriptor@spreadRadius | `0.5` | `1.5` |
| ai_descriptor@burstBulletCountMin | `5` | `10` |
| ai_descriptor@burstBulletCountMax | `20` | `100` |
| ai_descriptor@burstPauseTimeMin | `0.0` | `0.1` |
| ai_descriptor@burstPauseTimeMax | `0.0` | `0.5` |
| ammos / ammo[hurricanebullet]@amount | `500` | `200` |
| ammos / ammo[hurricanebullet]@minAmmo | `300` | `100` |
| firemode[Rapid] / fire / damage | `90` | `110` |
| firemode[Rapid] / fire / clip_size | `500` | `200` |
| firemode[Rapid] / fire / fake_fire_rate | `5` | `1` |
| firemode[Rapid] / fire / damage_drop_per_meter | `0.2` | `0.1` |
| firemode[Rapid] / fire / ai_vs_player_damage | `40` | `110` |
| firemode[Rapid] / tracer / geometryFP | `objects/effects/tracer_standard_new.cgf` | `objects/effects/tracer_standard_red_new.cgf` |
| firemode[Rapid] / tracer / paran[speed]@value | `300` | `600` |
| firemode[Rapid] / tracer / speedFP | `1000` | `600` |
| firemode[Rapid] / tracer / frequency | `2` | `1` |
| firemode[Rapid] / outofammotracer / geometryFP | `objects/effects/tracer_standard_red_new.cgf` | `objects/effects/tracer_standard_red_.cgf` |
| firemode[Rapid] / outofammotracer / geometry | `objects/effects/tracer_standard_red_new.cgf` | `objects/effects/tracer_standard_red_.cgf` |
| firemode[Rapid] / outofammotracer / effectFP | `weapon_fx.tracer.standardfp` | *(empty)* |
| firemode[Rapid] / outofammotracer / effect | `weapon_fx.tracer.standard` | *(empty)* |
| firemode[Rapid] / outofammotracer / paran[speed]@value | `300` | `600` |
| firemode[Rapid] / outofammotracer / speedFP | `1000` | `600` |
| firemode[Rapid] / spread / min | `1.75` | `1.0` |
| firemode[Rapid] / spread / max | `5.0` | `4.0` |
| firemode[Rapid] / spread / attack | `0.4` | `0.2` |
| firemode[Rapid] / recoil / angular_impulse | `0.75` | `1.95` |
| firemode[Rapid] / recoil / back_impulse | `0.2` | `1.9` |
| firemode[Rapid] / recoil / attack | `2.0` | `0.7` |
| firemode[Rapid] / recoil / randomness | `0.5` | `0.1` |
| params / sprint_penalty | — | `0.5` |
| actions / action[rapid_fire] / sound[sounds / weapons:hurricane:fire_fp]@speed | — | `3` |
| actions / action[rapid_fire] / sound[sounds / weapons:hurricane:fire_3rd]@speed | — | `3` |
| accessory[LAMRifle] / attach@helper | `attachment_side` | — |
| accessory[LAMRifle] / attach@layer | `lam` | — |
| accessory[LAMRifle] / params / firemode[default] / spread / min | `0.5` | — |
| accessory[LAMRifle] / params / firemode[default] / spread / max | `3.0` | — |
| accessory[LAMRifle] / params / firemode[default] / spread / speed_m | `0.05` | — |
| accessory[LAMRifle] / params / firemode[default] / spread / rotation_m | `0.05` | — |

### LAW rocket launcher

`Scripts/Entities/Items/XML/Weapons/LAW.xml`

| Parameter | Original | Mod |
|---|---|---|
| @category | `explosive` | `medium` |
| params / mass | `45` | `65` |
| ammos / ammo[rocket]@amount | `3` | `1` |
| ammos / ammo[rocket]@minAmmo | `3` | `1` |
| firemode[default] / fire / rate | `60` | `50` |
| firemode[default] / fire / clip_size | `3` | `1` |
| firemode[default] / fire / max_clips | `0` | `3` |
| firemode[default] / fire / damage | `300` | `1500` |
| firemode[default] / fire / ai_vs_player_damage | `200` | `1500` |
| zoom[Scope] / zoom / stages / stage@value | `3.5` | `3.0` |
| actions / action[fire] / sound[sounds / weapons:vehicle_us_tank:fire]#1@target | — | `firstperson` |
| actions / action[fire] / sound[sounds / weapons:vehicle_us_tank:fire]#1@radius | — | `450` |
| actions / action[fire] / sound[sounds / weapons:vehicle_us_tank:fire]#1@static | — | `1` |
| actions / action[fire] / sound[sounds / weapons:vehicle_us_tank:fire]#2@target | — | `thirdperson` |
| actions / action[fire] / sound[sounds / weapons:vehicle_us_tank:fire]#2@radius | — | `450` |
| actions / action[fire] / sound[sounds / weapons:vehicle_us_tank:fire]#2@static | — | `1` |
| actions / action[fire] / sound[sounds / weapons:law:fire_fp]@target | `firstperson` | — |
| actions / action[fire] / sound[sounds / weapons:law:fire_fp]@radius | `150` | — |
| actions / action[fire] / sound[sounds / weapons:law:fire_fp]@static | `1` | — |
| actions / action[fire] / sound[sounds / weapons:law:fire]@target | `thirdperson` | — |
| actions / action[fire] / sound[sounds / weapons:law:fire]@radius | `150` | — |
| actions / action[fire] / sound[sounds / weapons:law:fire]@static | `1` | — |

### SCAR assault rifle

`Scripts/Entities/Items/XML/Weapons/SCAR.xml`

| Parameter | Original | Mod |
|---|---|---|
| params / mass | `20` | `25` |
| ammos / ammo[bullet]@amount | `40` | `20` |
| ammos / ammo[bullet]@minAmmo | `20` | `7` |
| actions / action[fire] / sound[sounds / weapons:scar:fire_fp_single%env%]@radius | `200` | `400` |
| actions / action[fire] / sound[sounds / weapons:scar:fire_3rd_single%env%]@radius | `200` | `400` |
| actions / action[rapid_fire] / sound[Sounds / weapons:scar:fire_fp_loop]@radius | `250` | `650` |
| actions / action[rapid_fire] / sound[Sounds / weapons:scar:fire_3rd_loop]@radius | `250` | `650` |
| firemode[default] / fire / rate | `700` | `500` |
| firemode[default] / fire / reload_time | `2.75` | `4.55` |
| firemode[default] / fire / clip_size | `40` | `20` |
| firemode[default] / recoil / max_recoil | `4` | `3` |
| firemode[default] / recoil / decay | `1.25` | `1.0` |
| firemode[default] / recoil / maxx | `30` | `30.0` |
| firemode[default] / recoil / maxy | `0` | `5.0` |
| firemode[default] / recoil / randomness | `0.0` | `0.5` |
| firemode[default] / recoil / hints / hint#1@x | `0.02` | `0.001` |
| firemode[default] / recoil / hints / hint#1@y | `0.00` | `0.0` |
| firemode[default] / recoil / hints / hint#2@x | `0.02` | `0.01` |
| firemode[default] / recoil / hints / hint#2@y | `0.00` | `0.0` |
| firemode[default] / recoil / hints / hint#3@x | `0.10` | `0.01` |
| firemode[default] / recoil / hints / hint#3@y | `0.00` | `0.0` |
| firemode[default] / recoil / hints / hint#4@x | `0.28` | `0.02` |
| firemode[default] / recoil / hints / hint#4@y | `0.00` | `0.1` |
| firemode[default] / recoil / hints / hint#5@x | `0.35` | `0.03` |
| firemode[default] / recoil / hints / hint#5@y | `0.00` | `0.1` |
| firemode[default] / spread / min | `1.5` | `0.5` |
| firemode[default] / spread / max | `3.0` | `0.9` |
| firemode[Rapid] / tracer / effectFP | `weapon_fx.tracer.standardfp` | *(empty)* |
| firemode[Rapid] / tracer / effect | `weapon_fx.tracer.standard` | *(empty)* |
| firemode[Rapid] / tracer / speed | `300` | `800` |
| firemode[Rapid] / tracer / speedFP | `1100` | `800` |
| firemode[Rapid] / tracer / frequency | `2` | `1` |
| firemode[Rapid] / outofammotracer / geometryFP | `objects/effects/tracer_standard_red_new.cgf` | *(empty)* |
| firemode[Rapid] / outofammotracer / geometry | `objects/effects/tracer_standard_red_new.cgf` | *(empty)* |
| firemode[Rapid] / outofammotracer / effectFP | `weapon_fx.tracer.standardfp` | *(empty)* |
| firemode[Rapid] / outofammotracer / effect | `weapon_fx.tracer.standard` | *(empty)* |
| firemode[Rapid] / recoil / angular_impulse | `0.3` | `0.5` |
| firemode[Rapid] / recoil / back_impulse | `0.3` | `0.5` |
| firemode[Single] / tracer / effectFP | `weapon_fx.tracer.standardfp` | *(empty)* |
| firemode[Single] / tracer / effect | `weapon_fx.tracer.standard` | *(empty)* |
| firemode[Single] / tracer / speed | `375` | `800` |
| firemode[Single] / tracer / speedFP | `1100` | `800` |
| firemode[Single] / outofammotracer / geometryFP | `objects/effects/tracer_standard_red_new.cgf` | *(empty)* |
| firemode[Single] / outofammotracer / geometry | `objects/effects/tracer_standard_red_new.cgf` | *(empty)* |
| firemode[Single] / outofammotracer / effectFP | `weapon_fx.tracer.standardfp` | *(empty)* |
| firemode[Single] / outofammotracer / effect | `weapon_fx.tracer.standard` | *(empty)* |
| firemode[Single] / recoil / angular_impulse | `0.3` | `0.5` |
| firemode[Single] / recoil / back_impulse | `0.3` | `0.5` |
| zoom[ironsight] / recoilMod / max_recoil_mod | `0.5` | `0.4` |
| zoom[reflexsight] / spreadMod / speed_m_mod | `0.25` | `1.0` |
| zoom[reflexsight] / spreadMod / rotation_m_mod | `1.0` | `1.5` |
| zoom[reflexsight] / recoilMod / max_recoil_mod | `0.5` | `0.4` |
| zoom[assaultscope] / zoom / scope_nearFov | `8` | `18` |
| zoom[assaultscope] / zoom / stages / stage@value | `3.5` | `3.0` |
| zoom[assaultscope] / spreadMod / max_mod | `0.1` | `0.7` |
| accessory[Silencer] / params / firemode[default] / fire / damage_drop_per_meter | `2.0` | `0.6` |
| accessory[Silencer] / params / firemode[default] / fire / damage_drop_min_distance | `10` | `20` |
| ai_descriptor@speed | — | `800` |
| firemode[default] / recoil / hints / hint#6@x | `0.43` | — |
| firemode[default] / recoil / hints / hint#6@y | `0.00` | — |
| firemode[default] / recoil / hints / hint#7@x | `0.50` | — |
| firemode[default] / recoil / hints / hint#7@y | `0.00` | — |
| firemode[default] / recoil / hints / hint#8@x | `0.50` | — |
| firemode[default] / recoil / hints / hint#8@y | `0.00` | — |
| firemode[default] / recoil / hints / hint#9@x | `0.50` | — |
| firemode[default] / recoil / hints / hint#9@y | `0.00` | — |
| firemode[default] / recoil / hints / hint#10@x | `0.50` | — |
| firemode[default] / recoil / hints / hint#10@y | `0.00` | — |
| zoom[reflexsight] / zoom / scope_nearFov | `28` | — |
| accessory[LAMRifle] / attach@helper | `attachment_side` | — |
| accessory[LAMRifle] / attach@layer | `flashlight` | — |
| accessory[LAMRifle] / params / firemode[default] / spread / min | `0.5` | — |
| accessory[LAMRifle] / params / firemode[default] / spread / max | `3.0` | — |
| accessory[LAMRifle] / params / firemode[default] / spread / speed_m | `0.05` | — |
| accessory[LAMRifle] / params / firemode[default] / spread / rotation_m | `0.05` | — |

### SCAR (tutorial variant)

`Scripts/Entities/Items/XML/Weapons/SCARTutorial.xml`

| Parameter | Original | Mod |
|---|---|---|
| accessory[LAMRifle] / attach@helper | `attachment_side` | — |
| accessory[LAMRifle] / attach@layer | `flashlight` | — |
| accessory[LAMRifle] / params / firemode[default] / spread / min | `1.75` | — |
| accessory[LAMRifle] / params / firemode[default] / spread / max | `5.0` | — |
| accessory[LAMRifle] / params / firemode[default] / spread / speed_m | `0.1` | — |
| accessory[LAMRifle] / params / firemode[default] / spread / rotation_m | `0.2` | — |

### SMG

`Scripts/Entities/Items/XML/Weapons/SMG.xml`

| Parameter | Original | Mod |
|---|---|---|
| ai_descriptor@burstBulletCountMin | `1` | `5` |
| ai_descriptor@burstBulletCountMax | `15` | `50` |
| ai_descriptor@burstPauseTimeMin | `0.8` | `0.1` |
| ai_descriptor@burstPauseTimeMax | `3.5` | `1.5` |
| actions / action[fire] / sound[sounds / weapons:smg:fire_fp_single%env%]@radius | `150` | `250` |
| actions / action[fire] / sound[sounds / weapons:smg:fire_3rd_single%env%]@radius | `150` | `250` |
| actions / action[rapid_fire] / sound[Sounds / weapons:smg:fire_fp_loop]@radius | `175` | `375` |
| actions / action[rapid_fire] / sound[Sounds / weapons:smg:fire_3rd_loop]@radius | `175` | `375` |
| firemode[default] / fire / rate | `950` | `900` |
| firemode[default] / fire / damage | `45` | `80` |
| firemode[default] / fire / clip_size | `50` | `30` |
| firemode[default] / fire / damage_drop_per_meter | `0.5` | `1.0` |
| firemode[default] / fire / ai_vs_player_damage | `20` | `80` |
| firemode[default] / recoil / max_recoil | `2` | `3` |
| firemode[default] / recoil / attack | `0.4` | `0.3` |
| firemode[default] / recoil / decay | `0.5` | `1.0` |
| firemode[default] / recoil / maxx | `10` | `5` |
| firemode[default] / recoil / maxy | `0` | `5` |
| firemode[default] / recoil / randomness | `0.5` | `0.1` |
| firemode[default] / recoil / hints / hint#1@x | `0.02` | `0.01` |
| firemode[default] / recoil / hints / hint#2@x | `0.02` | `0.01` |
| firemode[default] / recoil / hints / hint#2@y | `0.00` | `0.01` |
| firemode[default] / recoil / hints / hint#3@x | `0.05` | `0.01` |
| firemode[default] / recoil / hints / hint#3@y | `0.00` | `0.01` |
| firemode[default] / recoil / hints / hint#4@x | `0.11` | `0.02` |
| firemode[default] / recoil / hints / hint#4@y | `0.00` | `0.01` |
| firemode[default] / recoil / hints / hint#5@x | `0.19` | `0.02` |
| firemode[default] / recoil / hints / hint#5@y | `0.00` | `0.01` |
| firemode[default] / recoil / hints / hint#6@x | `0.25` | `0.03` |
| firemode[default] / recoil / hints / hint#6@y | `0.00` | `0.01` |
| firemode[default] / recoil / hints / hint#7@x | `0.30` | `0.04` |
| firemode[default] / recoil / hints / hint#7@y | `0.00` | `-0.02` |
| firemode[default] / recoil / hints / hint#8@x | `0.30` | `0.06` |
| firemode[default] / recoil / hints / hint#8@y | `0.00` | `0.02` |
| firemode[default] / recoil / hints / hint#9@x | `0.30` | `0.08` |
| firemode[default] / recoil / hints / hint#9@y | `0.00` | `-0.03` |
| firemode[default] / recoil / hints / hint#10@x | `0.30` | `0.09` |
| firemode[default] / recoil / hints / hint#10@y | `0.00` | `0.03` |
| firemode[default] / spread / min | `2.5` | `0.5` |
| firemode[default] / spread / max | `4.0` | `0.7` |
| firemode[default] / spread / attack | `0.8` | `0.3` |
| firemode[default] / spread / decay | `0.5` | `1.5` |
| firemode[default] / spread / speed_m | `1.5` | `0.5` |
| firemode[Rapid] / tracer / effectFP | `weapon_fx.tracer.standardfp` | *(empty)* |
| firemode[Rapid] / tracer / effect | `weapon_fx.tracer.standard` | *(empty)* |
| firemode[Rapid] / tracer / speed | `300` | `600` |
| firemode[Rapid] / tracer / speedFP | `725` | `600` |
| firemode[Rapid] / tracer / frequency | `2` | `1` |
| firemode[Rapid] / outofammotracer / geometryFP | `objects/effects/tracer_standard_red_new.cgf` | *(empty)* |
| firemode[Rapid] / outofammotracer / geometry | `objects/effects/tracer_standard_red_new.cgf` | *(empty)* |
| firemode[Rapid] / outofammotracer / effectFP | `weapon_fx.tracer.standardfp` | *(empty)* |
| firemode[Rapid] / outofammotracer / effect | `weapon_fx.tracer.standard` | *(empty)* |
| firemode[Rapid] / outofammotracer / paran[speed]@value | `300` | `325` |
| firemode[Rapid] / outofammotracer / speedFP | `725` | `325` |
| firemode[Rapid] / outofammotracer / frequency | `2` | `1` |
| firemode[Single] / tracer / effectFP | `weapon_fx.tracer.standardfp` | *(empty)* |
| firemode[Single] / tracer / effect | `weapon_fx.tracer.standard` | *(empty)* |
| firemode[Single] / tracer / speed | `300` | `600` |
| firemode[Single] / tracer / speedFP | `725` | `600` |
| firemode[Single] / tracer / frequency | `2` | `1` |
| firemode[Single] / outofammotracer / geometryFP | `objects/effects/tracer_standard_red_new.cgf` | *(empty)* |
| firemode[Single] / outofammotracer / geometry | `objects/effects/tracer_standard_red_new.cgf` | *(empty)* |
| firemode[Single] / outofammotracer / effectFP | `weapon_fx.tracer.standardfp` | *(empty)* |
| firemode[Single] / outofammotracer / effect | `weapon_fx.tracer.standard` | *(empty)* |
| firemode[Single] / outofammotracer / speedFP | `725` | `300` |
| firemode[Single] / outofammotracer / frequency | `2` | `3` |
| zoom[ironsight] / zoom / stages / stage@value | `1.4` | `1.1` |
| zoom[assaultscope] / zoom / scope_nearFov | `8` | `18` |
| zoom[assaultscope] / zoom / stages / stage@value | `3.5` | `3.0` |
| accessory[Silencer] / params / firemode[default] / fire / damage_drop_per_meter | `1.5` | `1.2` |
| accessory[Silencer] / params / firemode[default] / fire / damage_drop_min_distance | `10` | `15` |
| zoom[reflexsight] / zoom / scope_nearFov | `24` | — |
| accessory[LAMRifle] / attach@helper | `attachment_side` | — |
| accessory[LAMRifle] / attach@layer | `flashlight` | — |
| accessory[LAMRifle] / params / firemode[default] / spread / min | `0.5` | — |
| accessory[LAMRifle] / params / firemode[default] / spread / max | `3.0` | — |
| accessory[LAMRifle] / params / firemode[default] / spread / speed_m | `0.05` | — |
| accessory[LAMRifle] / params / firemode[default] / spread / rotation_m | `0.05` | — |
| accessory[AssaultScope]@zoommode | `assaultscope` | — |
| accessory[AssaultScope] / attach@helper | `attachment_top` | — |
| accessory[AssaultScope] / attach@layer | `scope` | — |
| accessory[SniperScope]@zoommode | `sniper` | — |
| accessory[SniperScope] / attach@helper | `attachment_top` | — |
| accessory[SniperScope] / attach@layer | `scope` | — |

### SOCOM pistol

`Scripts/Entities/Items/XML/Weapons/SOCOM.xml`

| Parameter | Original | Mod |
|---|---|---|
| params / mass | `10` | `8` |
| ai_descriptor@burstBulletCountMin | `1` | `3` |
| ammos / ammo[lightbullet]@amount | `20` | `10` |
| firemode[default] / fire / damage | `60` | `90` |
| firemode[default] / fire / clip_size | `20` | `10` |
| firemode[default] / fire / reload_time | `1.5` | `2.5` |
| firemode[default] / fire / damage_drop_per_meter | `0.3` | `1.0` |
| firemode[default] / fire / damage_drop_min_distance | `25` | `5` |
| firemode[default] / fire / ai_vs_player_damage | `30` | `90` |
| firemode[default] / tracer / effectFP | `weapon_fx.tracer.standardfp` | *(empty)* |
| firemode[default] / tracer / effect | `weapon_fx.tracer.standard` | *(empty)* |
| firemode[default] / tracer / paran[speed]@value | `300` | `270` |
| firemode[default] / tracer / speedFP | `360` | `270` |
| firemode[default] / tracer / frequency | `2` | `1` |
| firemode[default] / outofammotracer / geometryFP | `objects/effects/tracer_standard_red_new.cgf` | *(empty)* |
| firemode[default] / outofammotracer / geometry | `objects/effects/tracer_standard_red_new.cgf` | *(empty)* |
| firemode[default] / outofammotracer / effectFP | `weapon_fx.tracer.standardfp` | *(empty)* |
| firemode[default] / outofammotracer / effect | `weapon_fx.tracer.standard` | *(empty)* |
| firemode[default] / outofammotracer / paran[speed]@value | `300` | `270` |
| firemode[default] / outofammotracer / speedFP | `360` | `270` |
| firemode[default] / recoil#1 / max_recoil | `4` | `2` |
| firemode[default] / recoil#1 / attack | `0.8` | `0.4` |
| firemode[default] / recoil#1 / maxx | `12.5` | `7.5` |
| firemode[default] / recoil#1 / maxy | `0` | `2` |
| firemode[default] / recoil#1 / randomness | `0.3` | `0.5` |
| firemode[default] / recoil#1 / hints / hint#2@y | `0.00` | `0.01` |
| firemode[default] / recoil#1 / hints / hint#3@x | `0.35` | `0.05` |
| firemode[default] / recoil#1 / hints / hint#3@y | `-0.25` | `0.02` |
| firemode[default] / recoil#1 / hints / hint#4@x | `0.50` | `0.07` |
| firemode[default] / recoil#1 / hints / hint#4@y | `0.25` | `0.05` |
| firemode[default] / recoil#1 / hints / hint#5@x | `0.85` | `0.15` |
| firemode[default] / recoil#1 / hints / hint#5@y | `0.33` | `0.07` |
| firemode[default] / recoil#1 / hints / hint#6@x | `0.50` | `0.10` |
| firemode[default] / recoil#1 / hints / hint#6@y | `0.15` | `0.10` |
| firemode[default] / recoil#1 / hints / hint#7@x | `1.50` | `0.03` |
| firemode[default] / recoil#1 / hints / hint#7@y | `0.05` | `0.15` |
| firemode[default] / recoil#1 / hints / hint#8@x | `1.00` | `-0.02` |
| firemode[default] / recoil#1 / hints / hint#8@y | `-0.15` | `0.20` |
| firemode[default] / spread / min | `2.5` | `1.0` |
| firemode[default] / spread / max | `4.0` | `1.5` |
| firemode[default] / spread / attack | `0.75` | `0.45` |
| firemode[default] / spread / decay | `0.7` | `1.4` |
| zoom[default] / zoom / stages / stage@value | `1.4` | `1.1` |
| accessory[SOCOMSilencer] / params / firemode[default] / fire / damage_drop_per_meter | `1.5` | `2.0` |
| params / two_hand | — | `1` |
| firemode[default] / recoil#1 / hints / hint#9@x | `0.75` | — |
| firemode[default] / recoil#1 / hints / hint#9@y | `-0.10` | — |
| firemode[default] / recoil#1 / hints / hint#10@x | `1.00` | — |
| firemode[default] / recoil#1 / hints / hint#10@y | `-0.25` | — |
| firemode[default] / recoil#1 / hints / hint#11@x | `1.00` | — |
| firemode[default] / recoil#1 / hints / hint#11@y | `-0.15` | — |
| firemode[default] / recoil#1 / hints / hint#12@x | `1.25` | — |
| firemode[default] / recoil#1 / hints / hint#12@y | `0.0` | — |
| firemode[default] / recoil#1 / hints / hint#13@x | `1.00` | — |
| firemode[default] / recoil#1 / hints / hint#13@y | `0.15` | — |
| firemode[default] / recoil#1 / hints / hint#14@x | `0.75` | — |
| firemode[default] / recoil#1 / hints / hint#14@y | `0.0` | — |
| accessory[LAM] / attach@helper | `attachment_bottom_LAM` | — |
| accessory[LAM] / attach@layer | `LAM_layer` | — |
| accessory[LAM] / params / firemode[default] / spread / min | `0.5` | — |
| accessory[LAM] / params / firemode[default] / spread / max | `3.0` | — |
| accessory[LAM] / params / firemode[default] / spread / speed_m | `0.05` | — |
| accessory[LAM] / params / firemode[default] / spread / rotation_m | `0.05` | — |

### Shi Ten machine gun

`Scripts/Entities/Items/XML/Weapons/ShiTen.xml`

| Parameter | Original | Mod |
|---|---|---|
| ai_descriptor@speed | `400` | `500` |
| ai_descriptor@burstBulletCountMin | `10` | `30` |
| ai_descriptor@burstBulletCountMax | `20` | `100` |
| ammos / ammo[MGbullet]@amount | `0` | `150` |
| firemode[default] / fire / damage | `60` | `150` |
| firemode[default] / spread / max | `5.0` | `0.03` |
| firemode[Rapid] / tracer / geometryFP | `objects/effects/tracer_standard_new.cgf` | `objects/effects/tracer_standard_red_new.cgf` |
| firemode[Rapid] / tracer / geometry | `objects/effects/tracer_standard_new.cgf` | `objects/effects/tracer_standard_red_new.cgf` |
| firemode[Rapid] / tracer / effectFP | `weapon_fx.tracer.standardfp` | *(empty)* |
| firemode[Rapid] / tracer / effect | `weapon_fx.tracer.standard` | *(empty)* |
| firemode[Rapid] / tracer / speed | `375` | `600` |
| firemode[Rapid] / tracer / speedFP | `900` | `600` |
| firemode[Rapid] / tracer / frequency | `2` | `1` |
| zoom[ironsight] / zoom / stages / stage@value | `1.4` | `1.2` |

### Shotgun

`Scripts/Entities/Items/XML/Weapons/Shotgun.xml`

| Parameter | Original | Mod |
|---|---|---|
| params / mass | `25` | `35` |
| ai_descriptor@burstBulletCountMin | `1` | `3` |
| actions / action[fire] / sound[sounds / weapons:shotgun:fire%env%_fp]@radius | `200` | `300` |
| actions / action[fire] / sound[sounds / weapons:shotgun:fire%env%]@radius | `200` | `300` |
| actions / action[fire_cock] / sound[sounds / weapons:shotgun:fire%env%_fp]@radius | `200` | `300` |
| actions / action[fire_cock] / sound[sounds / weapons:shotgun:fire%env%]@radius | `200` | `300` |
| firemode[default] / fire / clip_size | `8` | `6` |
| firemode[default] / fire / rate | `60` | `120` |
| firemode[default] / fire / reload_time | `3.2` | `6.2` |
| firemode[default] / fire / damage_drop_per_meter | `2.0` | `1.0` |
| firemode[default] / fire / damage_drop_min_distance | `15` | `35` |
| firemode[Shotgun] / shotgun / pellets | `10` | `30` |
| firemode[Shotgun] / shotgun / pelletdamage | `50` | `15` |
| firemode[Shotgun] / shotgun / spread | `5` | `7` |
| firemode[Narrow] / shotgun / pellets | `10` | `3` |
| firemode[Narrow] / shotgun / pelletdamage | `35` | `80` |
| firemode[Narrow] / shotgun / spread | `1.75` | `0.05` |
| zoom[ironsight] / zoom / stages / stage@value | `1.4` | `1.1` |
| zoom[assaultscope] / zoom / scope_nearFov | `6` | `18` |
| zoom[assaultscope] / zoom / stages / stage@value | `3.5` | `3.0` |
| ai_descriptor@speed | — | `300` |
| actions / action[fire_cock] / animation[fire_bullets_%hand%_%suffix%01]@speed | — | `1.5` |
| actions / action[fire_cock] / sound[sounds / weapons:shotgun:fire%env%_fp]@speed | — | `1.5` |
| actions / action[fire_cock] / sound[sounds / weapons:shotgun:fire%env%]@speed | — | `1.5` |
| actions / action[reload_shell] / animation[reload_loop_01]@speed | — | `0.6` |
| actions / action[exit_reload_pump] / animation[post_reload_02]@speed | — | `1.5` |
| firemode[default] / tracer / geometryFP | — | *(empty)* |
| firemode[default] / tracer / geometry | — | *(empty)* |
| firemode[default] / tracer / effectFP | — | *(empty)* |
| firemode[default] / tracer / effect | — | *(empty)* |
| firemode[default] / tracer / speed | — | `300` |
| firemode[default] / tracer / speedFP | — | `300` |
| firemode[default] / tracer / frequency | — | `1` |
| firemode[default] / tracer / helper_tp | — | `weapon_term` |
| firemode[default] / tracer / helper_fp | — | `weapon_term` |
| firemode[Narrow] / shotgun / damage_drop_per_meter | — | `1.0` |
| firemode[Narrow] / shotgun / damage_drop_min_distance | — | `45` |
| zoom[reflexsight] / zoom / scope_nearFov | `30` | — |
| accessory[LAMRifle] / attach@helper | `attachment_bottom_02` | — |
| accessory[LAMRifle] / attach@layer | `flashlight` | — |
| accessory[LAMRifle] / params / firemode[default] / spread / min | `0.5` | — |
| accessory[LAMRifle] / params / firemode[default] / spread / max | `3.0` | — |
| accessory[LAMRifle] / params / firemode[default] / spread / speed_m | `0.05` | — |
| accessory[LAMRifle] / params / firemode[default] / spread / rotation_m | `0.05` | — |

## Alien weapons

### MOAC (alien)

`Scripts/Entities/Items/XML/Weapons/Aliens/MOAC.xml`

| Parameter | Original | Mod |
|---|---|---|
| firemode[Charge] / fire / damage | `200` | `100` |

### Scout MOAC (alien)

`Scripts/Entities/Items/XML/Weapons/Aliens/ScoutMOAC.xml`

| Parameter | Original | Mod |
|---|---|---|
| firemode[Rapid] / fire / rate | `700` | `1000` |
| firemode[Rapid] / fire / damage | `20` | `100` |
| firemode[Rapid] / spread / max | `0.5` | `0.2` |

## Vehicle weapons

### AACannon

`Scripts/Entities/Items/XML/Weapons/Vehicles/AACannon.xml`

| Parameter | Original | Mod |
|---|---|---|
| firemode[Rapid] / fire / damage | `125` | `325` |

### USCoaxialGun_VTOL

`Scripts/Entities/Items/XML/Weapons/Vehicles/USCoaxialGun_VTOL.xml`

| Parameter | Original | Mod |
|---|---|---|
| firemode[Rapid] / fire / damage | `60` | `260` |
| firemode[Rapid] / tracer / speed | `350` | `600` |
| firemode[Rapid] / tracer / speedFP | `350` | `600` |
| firemode[Rapid] / outofammotracer / geometryFP | `objects/effects/tracer_standard_red_new.cgf` | *(empty)* |
| firemode[Rapid] / outofammotracer / geometry | `objects/effects/tracer_standard_red_new.cgf` | *(empty)* |
| firemode[Rapid] / outofammotracer / effectFP | `weapon_fx.tracer.standardfp` | *(empty)* |
| firemode[Rapid] / outofammotracer / effect | `weapon_fx.tracer.standard` | *(empty)* |
| firemode[Rapid] / outofammotracer / speed | `350` | `600` |
| firemode[Rapid] / outofammotracer / speedFP | `350` | `600` |

### VehicleShiTenV2

`Scripts/Entities/Items/XML/Weapons/Vehicles/VehicleShiTenV2.xml`

| Parameter | Original | Mod |
|---|---|---|
| firemode[Rapid] / tracer / geometryFP | `Objects\effects\tracer_standard_new.cgf` | `objects/effects/tracer_standard_red_new.cgf` |
| firemode[Rapid] / tracer / geometry | `Objects\effects\tracer_standard_new.cgf` | `objects/effects/tracer_standard_red_new.cgf` |
| firemode[Rapid] / tracer / effectFP | `weapon_fx.tracer.standardfp` | *(empty)* |
| firemode[Rapid] / tracer / effect | `weapon_fx.tracer.standard` | *(empty)* |
| firemode[Rapid] / tracer / speed | `350` | `600` |
| firemode[Rapid] / tracer / speedFP | `350` | `600` |
| firemode[Rapid] / tracer / helper_fp | `dummy` | `weapon_term` |
| firemode[Rapid] / tracer / helper_tp | `dummy` | `weapon_term` |
| firemode[Rapid] / rapid / acceleration | `3.0` | `2.35` |
| firemode[default] / fire / ammo_type | — | `MGbullet` |
| firemode[default] / fire / rate | — | `800` |
| firemode[default] / fire / damage | — | `150` |
| firemode[default] / fire / clip_size | — | `-1` |
| firemode[default] / fire / reload_time | — | `3.2` |
| firemode[default] / fire / bullet_chamber | — | `1` |
| firemode[default] / fire / helper_tp | — | `weapon_term` |
| firemode[default] / fire / nearmiss_signal | — | `OnNearMiss` |
| firemode[default] / fire / distance | — | `700` |
| firemode[default] / heating / overheat_time | — | `4.0` |
| firemode[default] / heating / duration | — | `2.0` |
| firemode[default] / heating / cooldown_time | — | `2.0` |
| firemode[default] / heating / helper_fp | — | `overheat_effect` |
| firemode[default] / heating / effect_fp | — | `weapon_fx.gun.overheat_haze` |
| firemode[default] / heating / helper_tp | — | `overheat_effect` |
| firemode[default] / heating / effect_tp | — | `weapon_fx.gun.overheat_haze` |
| firemode[default] / recoil / max_recoil | — | `8` |
| firemode[default] / recoil / attack | — | `1.95` |
| firemode[default] / recoil / decay | — | `0.55` |
| firemode[default] / recoil / maxx | — | `4.25` |
| firemode[default] / recoil / maxy | — | `2.5` |
| firemode[default] / recoil / randomness | — | `1` |
| firemode[default] / recoil / hints / hint#1@x | — | `0.01` |
| firemode[default] / recoil / hints / hint#1@y | — | `0.00` |
| firemode[default] / recoil / hints / hint#2@x | — | `0.02` |
| firemode[default] / recoil / hints / hint#2@y | — | `0.00` |
| firemode[default] / recoil / hints / hint#3@x | — | `0.15` |
| firemode[default] / recoil / hints / hint#3@y | — | `0.15` |
| firemode[default] / recoil / hints / hint#4@x | — | `0.35` |
| firemode[default] / recoil / hints / hint#4@y | — | `0.25` |
| firemode[default] / recoil / hints / hint#5@x | — | `0.50` |
| firemode[default] / recoil / hints / hint#5@y | — | `0.50` |
| firemode[default] / recoil / hints / hint#6@x | — | `0.85` |
| firemode[default] / recoil / hints / hint#6@y | — | `0.30` |
| firemode[default] / recoil / hints / hint#7@x | — | `0.50` |
| firemode[default] / recoil / hints / hint#7@y | — | `0.45` |
| firemode[default] / recoil / hints / hint#8@x | — | `1.50` |
| firemode[default] / recoil / hints / hint#8@y | — | `0.55` |
| firemode[default] / recoil / hints / hint#9@x | — | `1.00` |
| firemode[default] / recoil / hints / hint#9@y | — | `0.25` |
| firemode[default] / recoil / hints / hint#10@x | — | `0.75` |
| firemode[default] / recoil / hints / hint#10@y | — | `0.20` |
| firemode[default] / recoil / hints / hint#11@x | — | `1.00` |
| firemode[default] / recoil / hints / hint#11@y | — | `0.20` |
| firemode[default] / recoil / hints / hint#12@x | — | `1.00` |
| firemode[default] / recoil / hints / hint#12@y | — | `0.45` |
| firemode[default] / recoil / hints / hint#13@x | — | `1.25` |
| firemode[default] / recoil / hints / hint#13@y | — | `1.0` |
| firemode[default] / recoil / hints / hint#14@x | — | `1.00` |
| firemode[default] / recoil / hints / hint#14@y | — | `1.25` |
| firemode[default] / recoil / hints / hint#15@x | — | `0.75` |
| firemode[default] / recoil / hints / hint#15@y | — | `1.0` |
| firemode[default] / spread / min | — | `0.015` |
| firemode[default] / spread / max | — | `0.03` |
| firemode[default] / spread / attack | — | `1.25` |
| firemode[default] / spread / decay | — | `0.55` |
| firemode[default] / muzzleflash / firstperson@effect | — | `muzzleflash.Machinegun.ShiTen` |
| firemode[default] / muzzleflash / firstperson@helper | — | `muzzle_flash_effect` |
| firemode[default] / muzzleflash / firstperson@light_helper | — | `muzzle_flash_light` |
| firemode[default] / muzzleflash / firstperson@light_radius | — | `2` |
| firemode[default] / muzzleflash / firstperson@light_time | — | `0.010` |
| firemode[default] / muzzleflash / firstperson@light_color | — | `1,1,0.8` |
| firemode[default] / muzzleflash / firstperson@light_diffuse_mult | — | `8` |
| firemode[default] / muzzleflash / thirdperson@effect | — | `muzzleflash.Machinegun.ShiTen_tp` |
| firemode[default] / muzzleflash / thirdperson@helper | — | `muzzle_flash_effect_tp` |
| firemode[default] / muzzleflash / thirdperson@light_helper | — | `muzzle_flash_light` |
| firemode[default] / muzzleflash / thirdperson@light_radius | — | `2.3` |
| firemode[default] / muzzleflash / thirdperson@light_time | — | `0.010` |
| firemode[default] / muzzleflash / thirdperson@light_color | — | `1,1,0.8` |
| firemode[default] / muzzleflash / thirdperson@light_diffuse_mult | — | `8` |
| firemode[default] / muzzlesmoke / firstperson@effect | — | `muzzleflash.AssaultRifle.shiten_smoke` |
| firemode[default] / muzzlesmoke / firstperson@helper | — | `muzzle_flash_smoke` |
| firemode[default] / muzzlesmoke / firstperson@time | — | `0` |
| firemode[default] / muzzlesmoke / thirdperson@effect | — | `muzzleflash.AssaultRifle.shiten_smoke_tp` |
| firemode[default] / muzzlesmoke / thirdperson@helper | — | `muzzle_flash_smoke` |
| firemode[default] / muzzlesmoke / thirdperson@time | — | `0` |
| firemode[default] / muzzlesmoke_ice / firstperson@effect | — | `weapon_fx.gun.cold_steam_on_barrel` |
| firemode[default] / muzzlesmoke_ice / firstperson@helper | — | `muzzle_flash_smoke` |
| firemode[default] / muzzlesmoke_ice / thirdperson@effect | — | `weapon_fx.gun.cold_steam_on_barrel` |
| firemode[default] / muzzlesmoke_ice / thirdperson@helper | — | `weapon_term` |
| firemode[default] / reject / firstperson@effect | — | `weapon_fx.shells.shiten` |
| firemode[default] / reject / firstperson@helper | — | `shells` |
| firemode[default] / reject / thirdperson@effect | — | `weapon_fx.shells.shiten` |
| firemode[default] / reject / thirdperson@helper | — | `shells` |
| firemode[Rapid] / fire / ammo_type | `MGbullet` | — |
| firemode[Rapid] / fire / rate | `800` | — |
| firemode[Rapid] / fire / damage | `60` | — |
| firemode[Rapid] / fire / clip_size | `-1` | — |
| firemode[Rapid] / fire / autozoom | `true` | — |
| firemode[Rapid] / fire / helper_fp | `weapon_term` | — |
| firemode[Rapid] / fire / helper_tp | `weapon_term` | — |
| firemode[Rapid] / fire / crosshair_assist_range | `100` | — |
| firemode[Rapid] / heating / overheat_time | `4.0` | — |
| firemode[Rapid] / heating / duration | `2.0` | — |
| firemode[Rapid] / heating / cooldown_time | `2.0` | — |
| firemode[Rapid] / heating / helper_fp | `overheat_effect` | — |
| firemode[Rapid] / heating / effect_fp | `weapon_fx.gun.overheat_haze` | — |
| firemode[Rapid] / heating / helper_tp | `overheat_effect` | — |
| firemode[Rapid] / heating / effect_tp | `weapon_fx.gun.overheat_haze` | — |
| firemode[Rapid] / rapid / camshake_rotate | `0,0.005,0` | — |
| firemode[Rapid] / rapid / camshake_shift | `0,0.005,0` | — |
| firemode[Rapid] / rapid / camshake_perShot | `2.0` | — |
| firemode[Rapid] / recoil / max_recoil | `2` | — |
| firemode[Rapid] / recoil / attack | `1.4` | — |
| firemode[Rapid] / recoil / decay | `0.5` | — |
| firemode[Rapid] / recoil / maxx | `1.0` | — |
| firemode[Rapid] / recoil / maxy | `0.0` | — |
| firemode[Rapid] / recoil / randomness | `0.75` | — |
| firemode[Rapid] / recoil / hints / hint#1@x | `0.01` | — |
| firemode[Rapid] / recoil / hints / hint#1@y | `0.00` | — |
| firemode[Rapid] / recoil / hints / hint#2@x | `0.02` | — |
| firemode[Rapid] / recoil / hints / hint#2@y | `0.00` | — |
| firemode[Rapid] / recoil / hints / hint#3@x | `0.15` | — |
| firemode[Rapid] / recoil / hints / hint#3@y | `0.15` | — |
| firemode[Rapid] / recoil / hints / hint#4@x | `0.35` | — |
| firemode[Rapid] / recoil / hints / hint#4@y | `0.25` | — |
| firemode[Rapid] / recoil / hints / hint#5@x | `0.50` | — |
| firemode[Rapid] / recoil / hints / hint#5@y | `0.50` | — |
| firemode[Rapid] / recoil / hints / hint#6@x | `0.85` | — |
| firemode[Rapid] / recoil / hints / hint#6@y | `0.30` | — |
| firemode[Rapid] / recoil / hints / hint#7@x | `0.50` | — |
| firemode[Rapid] / recoil / hints / hint#7@y | `0.45` | — |
| firemode[Rapid] / recoil / hints / hint#8@x | `0.75` | — |
| firemode[Rapid] / recoil / hints / hint#8@y | `0.55` | — |
| firemode[Rapid] / recoil / hints / hint#9@x | `1.00` | — |
| firemode[Rapid] / recoil / hints / hint#9@y | `0.25` | — |
| firemode[Rapid] / recoil / hints / hint#10@x | `0.75` | — |
| firemode[Rapid] / recoil / hints / hint#10@y | `0.20` | — |
| firemode[Rapid] / recoil / hints / hint#11@x | `1.00` | — |
| firemode[Rapid] / recoil / hints / hint#11@y | `0.20` | — |
| firemode[Rapid] / recoil / hints / hint#12@x | `1.00` | — |
| firemode[Rapid] / recoil / hints / hint#12@y | `0.45` | — |
| firemode[Rapid] / recoil / hints / hint#13@x | `1.00` | — |
| firemode[Rapid] / recoil / hints / hint#13@y | `1.0` | — |
| firemode[Rapid] / recoil / hints / hint#14@x | `1.00` | — |
| firemode[Rapid] / recoil / hints / hint#14@y | `1.0` | — |
| firemode[Rapid] / recoil / hints / hint#15@x | `0.75` | — |
| firemode[Rapid] / recoil / hints / hint#15@y | `1.0` | — |
| firemode[Rapid] / spread / min | `2.5` | — |
| firemode[Rapid] / spread / max | `4.0` | — |
| firemode[Rapid] / spread / attack | `0.4` | — |
| firemode[Rapid] / spread / decay | `0.7` | — |
| firemode[Rapid] / muzzleflash / firstperson@effect | `muzzleflash.Machinegun.ShiTen` | — |
| firemode[Rapid] / muzzleflash / firstperson@helper | `muzzle_flash_effect` | — |
| firemode[Rapid] / muzzleflash / firstperson@light_radius | `2` | — |
| firemode[Rapid] / muzzleflash / firstperson@light_helper | `muzzle_flash_light` | — |
| firemode[Rapid] / muzzleflash / firstperson@light_time | `0.01` | — |
| firemode[Rapid] / muzzleflash / firstperson@light_diffuse_mult | `8` | — |
| firemode[Rapid] / muzzleflash / thirdperson@effect | `muzzleflash.Machinegun.ShiTen_tp` | — |
| firemode[Rapid] / muzzleflash / thirdperson@helper | `muzzle_flash_effect_tp` | — |
| firemode[Rapid] / muzzleflash / thirdperson@light_radius | `2.3` | — |
| firemode[Rapid] / muzzleflash / thirdperson@light_helper | `muzzle_flash_light` | — |
| firemode[Rapid] / muzzleflash / thirdperson@light_time | `0.01` | — |
| firemode[Rapid] / muzzleflash / thirdperson@light_diffuse_mult | `8` | — |
| firemode[Rapid] / reject / firstperson@effect | `weapon_fx.shells.vehicleshiten` | — |
| firemode[Rapid] / reject / firstperson@helper | `shells` | — |
| firemode[Rapid] / reject / thirdperson@effect | `weapon_fx.shells.vehicleshiten` | — |
| firemode[Rapid] / reject / thirdperson@helper | `shells` | — |

### VehicleUSMachinegun

`Scripts/Entities/Items/XML/Weapons/Vehicles/VehicleUSMachinegun.xml`

| Parameter | Original | Mod |
|---|---|---|
| firemode[Rapid] / rapid / acceleration | `3.0` | `2.35` |
| firemode[default] / fire / ammo_type | — | `MGbullet` |
| firemode[default] / fire / rate | — | `800` |
| firemode[default] / fire / damage | — | `150` |
| firemode[default] / fire / clip_size | — | `-1` |
| firemode[default] / fire / reload_time | — | `3.2` |
| firemode[default] / fire / bullet_chamber | — | `1` |
| firemode[default] / fire / helper_tp | — | `weapon_term` |
| firemode[default] / fire / nearmiss_signal | — | `OnNearMiss` |
| firemode[default] / fire / distance | — | `700` |
| firemode[default] / heating / overheat_time | — | `4.0` |
| firemode[default] / heating / duration | — | `2.0` |
| firemode[default] / heating / cooldown_time | — | `2.0` |
| firemode[default] / heating / helper_fp | — | `overheat_effect` |
| firemode[default] / heating / effect_fp | — | `weapon_fx.gun.overheat_haze` |
| firemode[default] / heating / helper_tp | — | `overheat_effect` |
| firemode[default] / heating / effect_tp | — | `weapon_fx.gun.overheat_haze` |
| firemode[default] / recoil / max_recoil | — | `8` |
| firemode[default] / recoil / attack | — | `1.95` |
| firemode[default] / recoil / decay | — | `0.55` |
| firemode[default] / recoil / maxx | — | `4.25` |
| firemode[default] / recoil / maxy | — | `2.5` |
| firemode[default] / recoil / randomness | — | `1` |
| firemode[default] / recoil / hints / hint#1@x | — | `0.01` |
| firemode[default] / recoil / hints / hint#1@y | — | `0.00` |
| firemode[default] / recoil / hints / hint#2@x | — | `0.02` |
| firemode[default] / recoil / hints / hint#2@y | — | `0.00` |
| firemode[default] / recoil / hints / hint#3@x | — | `0.15` |
| firemode[default] / recoil / hints / hint#3@y | — | `0.15` |
| firemode[default] / recoil / hints / hint#4@x | — | `0.35` |
| firemode[default] / recoil / hints / hint#4@y | — | `0.25` |
| firemode[default] / recoil / hints / hint#5@x | — | `0.50` |
| firemode[default] / recoil / hints / hint#5@y | — | `0.50` |
| firemode[default] / recoil / hints / hint#6@x | — | `0.85` |
| firemode[default] / recoil / hints / hint#6@y | — | `0.30` |
| firemode[default] / recoil / hints / hint#7@x | — | `0.50` |
| firemode[default] / recoil / hints / hint#7@y | — | `0.45` |
| firemode[default] / recoil / hints / hint#8@x | — | `1.50` |
| firemode[default] / recoil / hints / hint#8@y | — | `0.55` |
| firemode[default] / recoil / hints / hint#9@x | — | `1.00` |
| firemode[default] / recoil / hints / hint#9@y | — | `0.25` |
| firemode[default] / recoil / hints / hint#10@x | — | `0.75` |
| firemode[default] / recoil / hints / hint#10@y | — | `0.20` |
| firemode[default] / recoil / hints / hint#11@x | — | `1.00` |
| firemode[default] / recoil / hints / hint#11@y | — | `0.20` |
| firemode[default] / recoil / hints / hint#12@x | — | `1.00` |
| firemode[default] / recoil / hints / hint#12@y | — | `0.45` |
| firemode[default] / recoil / hints / hint#13@x | — | `1.25` |
| firemode[default] / recoil / hints / hint#13@y | — | `1.0` |
| firemode[default] / recoil / hints / hint#14@x | — | `1.00` |
| firemode[default] / recoil / hints / hint#14@y | — | `1.25` |
| firemode[default] / recoil / hints / hint#15@x | — | `0.75` |
| firemode[default] / recoil / hints / hint#15@y | — | `1.0` |
| firemode[default] / spread / min | — | `0.015` |
| firemode[default] / spread / max | — | `0.03` |
| firemode[default] / spread / attack | — | `1.25` |
| firemode[default] / spread / decay | — | `0.55` |
| firemode[default] / muzzleflash / firstperson@effect | — | `muzzleflash.Machinegun.ShiTen` |
| firemode[default] / muzzleflash / firstperson@helper | — | `muzzle_flash_effect` |
| firemode[default] / muzzleflash / firstperson@light_helper | — | `muzzle_flash_light` |
| firemode[default] / muzzleflash / firstperson@light_radius | — | `2` |
| firemode[default] / muzzleflash / firstperson@light_time | — | `0.010` |
| firemode[default] / muzzleflash / firstperson@light_color | — | `1,1,0.8` |
| firemode[default] / muzzleflash / firstperson@light_diffuse_mult | — | `8` |
| firemode[default] / muzzleflash / thirdperson@effect | — | `muzzleflash.Machinegun.ShiTen_tp` |
| firemode[default] / muzzleflash / thirdperson@helper | — | `muzzle_flash_effect_tp` |
| firemode[default] / muzzleflash / thirdperson@light_helper | — | `muzzle_flash_light` |
| firemode[default] / muzzleflash / thirdperson@light_radius | — | `2.3` |
| firemode[default] / muzzleflash / thirdperson@light_time | — | `0.010` |
| firemode[default] / muzzleflash / thirdperson@light_color | — | `1,1,0.8` |
| firemode[default] / muzzleflash / thirdperson@light_diffuse_mult | — | `8` |
| firemode[default] / muzzlesmoke / firstperson@effect | — | `muzzleflash.AssaultRifle.shiten_smoke` |
| firemode[default] / muzzlesmoke / firstperson@helper | — | `muzzle_flash_smoke` |
| firemode[default] / muzzlesmoke / firstperson@time | — | `0` |
| firemode[default] / muzzlesmoke / thirdperson@effect | — | `muzzleflash.AssaultRifle.shiten_smoke_tp` |
| firemode[default] / muzzlesmoke / thirdperson@helper | — | `muzzle_flash_smoke` |
| firemode[default] / muzzlesmoke / thirdperson@time | — | `0` |
| firemode[default] / muzzlesmoke_ice / firstperson@effect | — | `weapon_fx.gun.cold_steam_on_barrel` |
| firemode[default] / muzzlesmoke_ice / firstperson@helper | — | `muzzle_flash_smoke` |
| firemode[default] / muzzlesmoke_ice / thirdperson@effect | — | `weapon_fx.gun.cold_steam_on_barrel` |
| firemode[default] / muzzlesmoke_ice / thirdperson@helper | — | `weapon_term` |
| firemode[default] / reject / firstperson@effect | — | `weapon_fx.shells.shiten` |
| firemode[default] / reject / firstperson@helper | — | `shells` |
| firemode[default] / reject / thirdperson@effect | — | `weapon_fx.shells.shiten` |
| firemode[default] / reject / thirdperson@helper | — | `shells` |
| firemode[Rapid] / tracer / geometryFP | — | `objects/effects/tracer_standard_red_new.cgf` |
| firemode[Rapid] / tracer / geometry | — | `objects/effects/tracer_standard_red_new.cgf` |
| firemode[Rapid] / tracer / effectFP | — | *(empty)* |
| firemode[Rapid] / tracer / effect | — | *(empty)* |
| firemode[Rapid] / tracer / speed | — | `600` |
| firemode[Rapid] / tracer / speedFP | — | `600` |
| firemode[Rapid] / tracer / frequency | — | `1` |
| firemode[Rapid] / tracer / helper_fp | — | `weapon_term` |
| firemode[Rapid] / tracer / helper_tp | — | `weapon_term` |
| firemode[Rapid] / fire / ammo_type | `MGbullet` | — |
| firemode[Rapid] / fire / rate | `800` | — |
| firemode[Rapid] / fire / damage | `60` | — |
| firemode[Rapid] / fire / clip_size | `-1` | — |
| firemode[Rapid] / fire / autozoom | `true` | — |
| firemode[Rapid] / fire / helper_fp | `weapon_term` | — |
| firemode[Rapid] / fire / helper_tp | `weapon_term` | — |
| firemode[Rapid] / fire / distance | `700` | — |
| firemode[Rapid] / fire / crosshair_assist_range | `100` | — |
| firemode[Rapid] / heating / overheat_time | `4.0` | — |
| firemode[Rapid] / heating / duration | `2.0` | — |
| firemode[Rapid] / heating / cooldown_time | `2.0` | — |
| firemode[Rapid] / heating / helper_fp | `overheat_effect` | — |
| firemode[Rapid] / heating / effect_fp | `weapon_fx.gun.overheat_haze` | — |
| firemode[Rapid] / heating / helper_tp | `overheat_effect` | — |
| firemode[Rapid] / heating / effect_tp | `weapon_fx.gun.overheat_haze` | — |
| firemode[Rapid] / rapid / camshake_rotate | `0,0.005,0` | — |
| firemode[Rapid] / rapid / camshake_shift | `0,0.005,0` | — |
| firemode[Rapid] / rapid / camshake_perShot | `2` | — |
| firemode[Rapid] / recoil / max_recoil | `2` | — |
| firemode[Rapid] / recoil / attack | `1.4` | — |
| firemode[Rapid] / recoil / decay | `0.5` | — |
| firemode[Rapid] / recoil / maxx | `1.0` | — |
| firemode[Rapid] / recoil / maxy | `0.0` | — |
| firemode[Rapid] / recoil / randomness | `0.75` | — |
| firemode[Rapid] / recoil / hints / hint#1@x | `0.01` | — |
| firemode[Rapid] / recoil / hints / hint#1@y | `0.00` | — |
| firemode[Rapid] / recoil / hints / hint#2@x | `0.02` | — |
| firemode[Rapid] / recoil / hints / hint#2@y | `0.00` | — |
| firemode[Rapid] / recoil / hints / hint#3@x | `0.15` | — |
| firemode[Rapid] / recoil / hints / hint#3@y | `0.15` | — |
| firemode[Rapid] / recoil / hints / hint#4@x | `0.35` | — |
| firemode[Rapid] / recoil / hints / hint#4@y | `0.25` | — |
| firemode[Rapid] / recoil / hints / hint#5@x | `0.50` | — |
| firemode[Rapid] / recoil / hints / hint#5@y | `0.50` | — |
| firemode[Rapid] / recoil / hints / hint#6@x | `0.85` | — |
| firemode[Rapid] / recoil / hints / hint#6@y | `0.30` | — |
| firemode[Rapid] / recoil / hints / hint#7@x | `0.50` | — |
| firemode[Rapid] / recoil / hints / hint#7@y | `0.45` | — |
| firemode[Rapid] / recoil / hints / hint#8@x | `0.75` | — |
| firemode[Rapid] / recoil / hints / hint#8@y | `0.55` | — |
| firemode[Rapid] / recoil / hints / hint#9@x | `1.00` | — |
| firemode[Rapid] / recoil / hints / hint#9@y | `0.25` | — |
| firemode[Rapid] / recoil / hints / hint#10@x | `0.75` | — |
| firemode[Rapid] / recoil / hints / hint#10@y | `0.20` | — |
| firemode[Rapid] / recoil / hints / hint#11@x | `1.00` | — |
| firemode[Rapid] / recoil / hints / hint#11@y | `0.20` | — |
| firemode[Rapid] / recoil / hints / hint#12@x | `1.00` | — |
| firemode[Rapid] / recoil / hints / hint#12@y | `0.45` | — |
| firemode[Rapid] / recoil / hints / hint#13@x | `1.00` | — |
| firemode[Rapid] / recoil / hints / hint#13@y | `1.0` | — |
| firemode[Rapid] / recoil / hints / hint#14@x | `1.00` | — |
| firemode[Rapid] / recoil / hints / hint#14@y | `1.0` | — |
| firemode[Rapid] / recoil / hints / hint#15@x | `0.75` | — |
| firemode[Rapid] / recoil / hints / hint#15@y | `1.0` | — |
| firemode[Rapid] / spread / min | `2.5` | — |
| firemode[Rapid] / spread / max | `4.0` | — |
| firemode[Rapid] / spread / attack | `0.4` | — |
| firemode[Rapid] / spread / decay | `0.7` | — |
| firemode[Rapid] / muzzleflash / firstperson@effect | `muzzleflash.Machinegun.US50cal` | — |
| firemode[Rapid] / muzzleflash / firstperson@helper | `muzzle_flash_effect` | — |
| firemode[Rapid] / muzzleflash / firstperson@light_helper | `muzzle_flash_light` | — |
| firemode[Rapid] / muzzleflash / firstperson@light_time | `0.01` | — |
| firemode[Rapid] / muzzleflash / firstperson@light_diffuse_mult | `8` | — |
| firemode[Rapid] / muzzleflash / firstperson@light_radius | `2` | — |
| firemode[Rapid] / muzzleflash / firstperson@light_color | `1,1,0.8` | — |
| firemode[Rapid] / muzzleflash / thirdperson@effect | `muzzleflash.Machinegun.US50cal_tp` | — |
| firemode[Rapid] / muzzleflash / thirdperson@helper | `muzzle_flash_effect_tp` | — |
| firemode[Rapid] / muzzleflash / thirdperson@light_helper | `muzzle_flash_light` | — |
| firemode[Rapid] / muzzleflash / thirdperson@light_time | `0.01` | — |
| firemode[Rapid] / muzzleflash / thirdperson@light_diffuse_mult | `8` | — |
| firemode[Rapid] / muzzleflash / thirdperson@light_radius | `2.3` | — |
| firemode[Rapid] / muzzleflash / thirdperson@light_color | `1,1,0.8` | — |
| firemode[Rapid] / reject / firstperson@effect | `weapon_fx.shells.vehicleshiten` | — |
| firemode[Rapid] / reject / firstperson@helper | `shells` | — |
| firemode[Rapid] / reject / thirdperson@effect | `weapon_fx.shells.vehicleshiten` | — |
| firemode[Rapid] / reject / thirdperson@helper | `shells` | — |

## Hand grenades (offhand)

### OffHand

`Scripts/Entities/Items/XML/OffHand.xml`

| Parameter | Original | Mod |
|---|---|---|
| firemode[Grenade_Explosive] / fire / damage | `250` | `450` |

## Ammo and projectiles

### 50bullet

`Scripts/Entities/Items/XML/Ammo/50bullet.xml`

| Parameter | Original | Mod |
|---|---|---|
| physics[particle] / gravity | `0, 0, -1` | `0, 0, -10` |

### A2AHomingMissile

`Scripts/Entities/Items/XML/Ammo/A2AHomingMissile.xml`

| Parameter | Original | Mod |
|---|---|---|
| physics[particle] / gravity | `0, 0, 0` | `0, 0, -10` |

### A2AHomingMissile_AscMod

`Scripts/Entities/Items/XML/Ammo/A2AHomingMissile_AscMod.xml`

| Parameter | Original | Mod |
|---|---|---|
| physics[particle] / gravity | `0, 0, 0` | `0, 0, -10` |

### A2GHomingMissile

`Scripts/Entities/Items/XML/Ammo/A2GHomingMissile.xml`

| Parameter | Original | Mod |
|---|---|---|
| physics[particle] / gravity | `0, 0, 0` | `0, 0, -10` |

### ACMO

`Scripts/Entities/Items/XML/Ammo/ACMO.xml`

| Parameter | Original | Mod |
|---|---|---|
| physics[particle] / mass | `0.225` | `0.1` |
| physics[particle] / speed | `100` | `900` |
| physics[particle] / gravity | `0, 0, 0` | `0, 0, -10` |
| trail / scale | `3.0` | `1` |

### Bullet

`Scripts/Entities/Items/XML/Ammo/Bullet.xml`

| Parameter | Original | Mod |
|---|---|---|
| physics[particle] / speed | `1100` | `800` |
| physics[particle] / gravity | `0, 0, -1` | `0, 0, -10` |

### BunkerBuster

`Scripts/Entities/Items/XML/Ammo/BunkerBuster.xml`

| Parameter | Original | Mod |
|---|---|---|
| physics[particle] / gravity | `0, 0, -1` | `0, 0, -10` |

### C4Explosive

`Scripts/Entities/Items/XML/Ammo/C4Explosive.xml`

| Parameter | Original | Mod |
|---|---|---|
| physics[rigid] / mass | `30` | `20` |
| explosion / min_radius | `3` | `5.0` |
| explosion / max_radius | `12` | `25.0` |
| explosion / pressure | `2000` | `8000` |
| explosion / hole_size | `2` | `6.0` |
| explosion / radialblurdist | `65` | `40` |
| explosion / min_phys_radius | `2.2` | `5` |
| explosion / max_phys_radius | `3` | `10` |
| explosion / effect_scale | `2` | `2.0` |
| explosion / impulse | — | `5000` |
| explosion / effect | — | `explosions.grenade_explosion` |

### ExplosiveGrenade

`Scripts/Entities/Items/XML/Ammo/ExplosiveGrenade.xml`

| Parameter | Original | Mod |
|---|---|---|
| explosion / pressure | `1500` | `700` |
| explosion / min_radius | `5` | `3` |
| explosion / max_radius | `15` | `20` |
| explosion / min_phys_radius | `2.2` | `1` |
| explosion / max_phys_radius | `3` | `5` |

### ExplosiveGrenadeAI

`Scripts/Entities/Items/XML/Ammo/ExplosiveGrenadeAI.xml`

| Parameter | Original | Mod |
|---|---|---|
| explosion / pressure | `1500` | `700` |
| explosion / min_radius | `1` | `3` |
| explosion / max_radius | `10` | `20` |
| explosion / min_phys_radius | `1.5` | `1` |
| explosion / max_phys_radius | `2.2` | `5` |

### FYBullet

`Scripts/Entities/Items/XML/Ammo/FYBullet.xml`

| Parameter | Original | Mod |
|---|---|---|
| whiz / speed | `22` | `220` |
| physics[particle] / speed | `710` | `600` |
| physics[particle] / gravity | `0, 0, -1` | `0, 0, -10` |

### Flashbang

`Scripts/Entities/Items/XML/Ammo/Flashbang.xml`

| Parameter | Original | Mod |
|---|---|---|
| flashbang / max_radius | `25.0` | `15.0` |
| flashbang / blindAmount | `0.7` | `1.0` |
| flashbang / flashbangBaseTime | `2.5` | `5.5` |

### FlashbangAI

`Scripts/Entities/Items/XML/Ammo/FlashbangAI.xml`

| Parameter | Original | Mod |
|---|---|---|
| flashbang / flashbangBaseTime | `2.5` | `5.5` |

### GaussBullet

`Scripts/Entities/Items/XML/Ammo/GaussBullet.xml`

| Parameter | Original | Mod |
|---|---|---|
| @class | `Bullet` | `HomingMissile` |
| flags / clientonly | `1` | `0` |
| physics[particle] / mass | `0.075` | `0.575` |
| physics[particle] / speed | `10000` | `4000` |
| physics[particle] / gravity | `0, 0, -1` | `0, 0, -10` |
| physics[particle] / pierceability | `7` | `2` |
| params / showtime | `0.15` | `0.1` |
| flags / predict_spawn | — | `1` |
| explosion / pressure | — | `350` |
| explosion / min_radius | — | `1.5` |
| explosion / max_radius | — | `10` |
| explosion / min_phys_radius | — | `0.5` |
| explosion / max_phys_radius | — | `2.5` |
| explosion / hole_size | — | `1` |
| explosion / terrain_hole_size | — | `1.5` |
| explosion / effect | — | `explosions.Grenade_SCAR.explosion` |
| explosion / effect_scale | — | `0.5` |
| explosion / radialblurdist | — | `30` |
| explosion / type | — | `frag` |
| collision / scale | — | `1.0` |
| trail / effect | — | `smoke_and_fire.Tank_round.gauss` |
| trail / scale | — | `1.0` |

### HeavyACMO

`Scripts/Entities/Items/XML/Ammo/HeavyACMO.xml`

| Parameter | Original | Mod |
|---|---|---|
| physics[particle] / gravity | `0, 0, -1` | `0, 0, -10` |

### HurricaneBullet

`Scripts/Entities/Items/XML/Ammo/HurricaneBullet.xml`

| Parameter | Original | Mod |
|---|---|---|
| physics[particle] / mass | `0.025` | `0.045` |
| physics[particle] / speed | `1000` | `700` |
| physics[particle] / gravity | `0, 0, -1` | `0, 0, -10` |
| physics[particle] / pierceability | `7` | `3` |
| explosion / pressure | — | `100` |
| explosion / min_radius | — | `0.1` |
| explosion / max_radius | — | `0.3` |
| explosion / min_phys_radius | — | `0.1` |
| explosion / max_phys_radius | — | `0.3` |
| explosion / hole_size | — | `0.2` |
| explosion / terrain_hole_size | — | `0.1` |
| explosion / radialblurdist | — | `3` |
| collision / effect | — | `bullet.hit_incendiary.Hurricane` |
| collision / scale | — | `1.0` |

### IncendiaryBullet

`Scripts/Entities/Items/XML/Ammo/IncendiaryBullet.xml`

| Parameter | Original | Mod |
|---|---|---|
| physics[particle] / gravity | `0, 0, -1` | `0, 0, -10` |

### LightACMO

`Scripts/Entities/Items/XML/Ammo/LightACMO.xml`

| Parameter | Original | Mod |
|---|---|---|
| physics[particle] / gravity | `0, 0, 0` | `0, 0, -10` |

### LightBullet

`Scripts/Entities/Items/XML/Ammo/LightBullet.xml`

| Parameter | Original | Mod |
|---|---|---|
| physics[particle] / speed | `360` | `270` |
| physics[particle] / gravity | `0, 0, -1` | `0, 0, -10` |
| physics[particle] / pierceability | `7` | `3` |

### MGbullet

`Scripts/Entities/Items/XML/Ammo/MGbullet.xml`

| Parameter | Original | Mod |
|---|---|---|
| physics[particle] / mass | `0.04` | `0.07` |
| physics[particle] / speed | `900` | `600` |
| physics[particle] / gravity | `0, 0, -1` | `0, 0, -10` |
| physics[particle] / pierceability | `7` | `5` |

### Rocket

`Scripts/Entities/Items/XML/Ammo/Rocket.xml`

| Parameter | Original | Mod |
|---|---|---|
| physics[particle] / mass | `3.5` | `15` |
| physics[particle] / speed | `75` | `300` |
| physics[particle] / gravity | `0, 0, 0` | `0, 0, -10` |
| explosion / pressure | `1700` | `2000` |
| trail / sound | `sounds/physics:bullet_whiz:missile_whiz_loop` | *(empty)* |

### RubberBullet

`Scripts/Entities/Items/XML/Ammo/RubberBullet.xml`

| Parameter | Original | Mod |
|---|---|---|
| physics[particle] / gravity | `0, 0, -1` | `0, 0, -10` |

### SCARGrenade

`Scripts/Entities/Items/XML/Ammo/SCARGrenade.xml`

| Parameter | Original | Mod |
|---|---|---|
| explosion / max_radius | `10` | `15` |

### SMGBullet

`Scripts/Entities/Items/XML/Ammo/SMGBullet.xml`

| Parameter | Original | Mod |
|---|---|---|
| physics[particle] / mass | `0.025` | `0.065` |
| physics[particle] / speed | `725` | `600` |
| physics[particle] / gravity | `0, 0, -1` | `0, 0, -10` |

### ScoutSingularityProjectile

`Scripts/Entities/Items/XML/Ammo/ScoutSingularityProjectile.xml`

| Parameter | Original | Mod |
|---|---|---|
| physics[particle] / gravity | `0, 0, 0` | `0, 0, -10` |

### ShotgunShell

`Scripts/Entities/Items/XML/Ammo/ShotgunShell.xml`

| Parameter | Original | Mod |
|---|---|---|
| physics[particle] / mass | `0.06` | `0.01` |
| physics[particle] / speed | `460` | `300` |
| physics[particle] / gravity | `0, 0, -1` | `0, 0, -10` |
| trail / effect | — | `smoke_and_fire.Tank_round.trail` |
| trail / scale | — | `0.01` |

### SniperBullet

`Scripts/Entities/Items/XML/Ammo/SniperBullet.xml`

| Parameter | Original | Mod |
|---|---|---|
| physics[particle] / mass | `0.025` | `0.375` |
| physics[particle] / speed | `1200` | `700` |
| physics[particle] / gravity | `0, 0, -1` | `0, 0, -10` |
| physics[particle] / pierceability | `7` | `3` |
| flags / serverspawn | — | `1` |
| flags / predictspawn | — | `1` |
| explosion / damage | — | `100` |
| explosion / min_radius | — | `1` |
| explosion / max_radius | — | `4` |
| explosion / impulse | — | `500` |
| explosion / pressure | — | `1500` |
| explosion / hole_size | — | `0.5` |
| explosion / effect | — | `explosions.AA_flak.explosion` |
| explosion / effect_scale | — | `0.5` |
| explosion / min_phys_radius | — | `0.2` |
| explosion / max_phys_radius | — | `0.5` |
| explosion / radialblurdist | — | `5` |
| trail / effect | — | `smoke_and_fire.Tank_round.trail` |
| trail / scale | — | `0.1` |
| flags / clientonly | `1` | — |

### TacBullet

`Scripts/Entities/Items/XML/Ammo/TacBullet.xml`

| Parameter | Original | Mod |
|---|---|---|
| physics[particle] / gravity | `0, 0, -1` | `0, 0, -10` |

### TagBullet

`Scripts/Entities/Items/XML/Ammo/TagBullet.xml`

| Parameter | Original | Mod |
|---|---|---|
| physics[particle] / gravity | `0, 0, -1` | `0, 0, -10` |

### TurretACMO

`Scripts/Entities/Items/XML/Ammo/TurretACMO.xml`

| Parameter | Original | Mod |
|---|---|---|
| physics[particle] / gravity | `0, 0, 0` | `0, 0, -10` |

### Turret_Rocket

`Scripts/Entities/Items/XML/Ammo/Turret_Rocket.xml`

| Parameter | Original | Mod |
|---|---|---|
| physics[particle] / gravity | `0, 0, -0.3` | `0, 0, -10` |

### DumbAAMissile

`Scripts/Entities/Items/XML/Ammo/Vehicles/DumbAAMissile.xml`

| Parameter | Original | Mod |
|---|---|---|
| physics[particle] / gravity | `0, 0, -1` | `0, 0, -10` |

### ExocetMissile

`Scripts/Entities/Items/XML/Ammo/Vehicles/ExocetMissile.xml`

| Parameter | Original | Mod |
|---|---|---|
| physics[particle] / gravity | `0, 0, 0` | `0, 0, -10` |

### HelicopterMissile

`Scripts/Entities/Items/XML/Ammo/Vehicles/HelicopterMissile.xml`

| Parameter | Original | Mod |
|---|---|---|
| physics[particle] / gravity | `0, 0, -2` | `0, 0, -10` |

### TACProjectile

`Scripts/Entities/Items/XML/Ammo/Vehicles/TACProjectile.xml`

| Parameter | Original | Mod |
|---|---|---|
| physics[particle] / gravity | `0, 0, -0.75` | `0, 0, -10` |

### TOWMissile

`Scripts/Entities/Items/XML/Ammo/Vehicles/TOWMissile.xml`

| Parameter | Original | Mod |
|---|---|---|
| physics[particle] / gravity | `0, 0, 0` | `0, 0, -10` |

### Tank125

`Scripts/Entities/Items/XML/Ammo/Vehicles/Tank125.xml`

| Parameter | Original | Mod |
|---|---|---|
| physics[particle] / gravity | `0, 0, -9.81` | `0, 0, -10` |

### Tank30

`Scripts/Entities/Items/XML/Ammo/Vehicles/Tank30.xml`

| Parameter | Original | Mod |
|---|---|---|
| physics[particle] / gravity | `0, 0, -0.5` | `0, 0, -10` |

### TankAA

`Scripts/Entities/Items/XML/Ammo/Vehicles/TankAA.xml`

| Parameter | Original | Mod |
|---|---|---|
| physics[particle] / gravity | `0, 0, -1` | `0, 0, -10` |

### Tank_SingularityProjectile

`Scripts/Entities/Items/XML/Ammo/Vehicles/Tank_SingularityProjectile.xml`

| Parameter | Original | Mod |
|---|---|---|
| physics[particle] / gravity | `0, 0, 0` | `0, 0, -10` |

### VTOL20

`Scripts/Entities/Items/XML/Ammo/Vehicles/VTOL20.xml`

| Parameter | Original | Mod |
|---|---|---|
| physics[particle] / gravity | `0, 0, -1` | `0, 0, -10` |

### VTOLBullet

`Scripts/Entities/Items/XML/Ammo/Vehicles/VTOLBullet.xml`

| Parameter | Original | Mod |
|---|---|---|
| physics[particle] / gravity | `0, 0, -1` | `0, 0, -10` |

### WarriorSingularityProjectile

`Scripts/Entities/Items/XML/Ammo/WarriorSingularityProjectile.xml`

| Parameter | Original | Mod |
|---|---|---|
| physics[particle] / gravity | `0, 0, 0` | `0, 0, -10` |

### alienmount_ACMO

`Scripts/Entities/Items/XML/Ammo/alienmount_ACMO.xml`

| Parameter | Original | Mod |
|---|---|---|
| physics[particle] / mass | `1.0` | `0.1` |
| physics[particle] / speed | `180` | `900` |
| physics[particle] / gravity | `0, 0, 0` | `0, 0, -10` |
| physics[particle] / pierceability | `7` | `6` |
| trail / scale | `1.0` | `1` |

## Weapon accessories

### LAM

`Scripts/Entities/Items/XML/Accessories/LAM.xml`

| Parameter | Original | Mod |
|---|---|---|
| lam / firstperson@laser_dot | `muzzleflash.LAM.aimdot_FP` | *(empty)* |
| lam / thirdperson@laser_geometry_tp | `objects/effects/beam_laser_02.cgf` | *(empty)* |
| lam / thirdperson@fake_laser_geometry_tp | `objects/effects/targetbox_10m.cgf` | *(empty)* |
| lam / thirdperson@laser_dot | `muzzleflash.LAM.aimdot` | *(empty)* |
| lam / special@isLaser | `1` | `0` |

### LAMRifle

`Scripts/Entities/Items/XML/Accessories/LAMRifle.xml`

| Parameter | Original | Mod |
|---|---|---|
| lam / firstperson@laser_dot | `muzzleflash.LAM.aimdot_FP` | *(empty)* |
| lam / thirdperson@laser_geometry_tp | `objects/effects/beam_laser_02.cgf` | *(empty)* |
| lam / thirdperson@fake_laser_geometry_tp | `objects/effects/targetbox_10m.cgf` | *(empty)* |
| lam / thirdperson@laser_dot | `muzzleflash.LAM.aimdot` | *(empty)* |
| lam / special@isLaser | `1` | `0` |

### LAMRifleFlashLight

`Scripts/Entities/Items/XML/Accessories/LAMRifleFlashLight.xml`

| Parameter | Original | Mod |
|---|---|---|
| lam / firstperson@laser_dot | `muzzleflash.LAM.aimdot` | *(empty)* |
| lam / thirdperson@laser_geometry_tp | `objects/effects/beam_laser_02.cgf` | *(empty)* |
| lam / thirdperson@laser_dot | `muzzleflash.LAM.aimdot` | *(empty)* |

## Vehicles

### Asian_aaa

`Scripts/Entities/Vehicles/Implementations/Xml/Asian_aaa.xml`

| Parameter | Original | Mod |
|---|---|---|
| Damages / DamageMultipliers / DamageMultiplier[scout_moac]@multiplier | `0.3` | `0.02` |
| Components / Component[hull]@damageMax | `500` | `1200` |

### Asian_apc

`Scripts/Entities/Vehicles/Implementations/Xml/Asian_apc.xml`

| Parameter | Original | Mod |
|---|---|---|
| Components / Component[engine] / DamageMultipliers / DamageMultiplier[gaussbullet]@multiplier | `0.1` | `1.1` |

### Asian_helicopter

`Scripts/Entities/Vehicles/Implementations/Xml/Asian_helicopter.xml`

| Parameter | Original | Mod |
|---|---|---|
| Damages / DamageMultipliers / DamageMultiplier[bullet]@multiplier | `0.02` | `0.01` |
| Components / Component[Rotor] / DamageMultipliers / DamageMultiplier[gaussbullet]@multiplier | `0.05` | `2.05` |

### Asian_ltv

`Scripts/Entities/Vehicles/Implementations/Xml/Asian_ltv.xml`

| Parameter | Original | Mod |
|---|---|---|
| Damages / DamageMultipliers / DamageMultiplier[bullet]@multiplier | `0.02` | `0.01` |
| Damages / DamageMultipliers / DamageMultiplier[explosion]@multiplier | `1` | `0.2` |
| Damages / DamageMultipliers / DamageMultiplier[law_rocket]@multiplier | `2` | `1` |
| Damages / DamageMultipliers / DamageMultiplier[c4]@multiplier | `1` | `2` |
| Damages / DamageMultipliers / DamageMultiplier[tac]@multiplier | `2` | `1` |
| Components / Component[Hull]@damageMax | `180` | `700` |
| Components / Component[Hull] / DamageMultipliers / DamageMultiplier[explosion]@multiplier | `1` | `0.5` |
| Components / Component[Hull] / DamageMultipliers / DamageMultiplier[law_rocket]@multiplier | `2` | `1` |
| Components / Component[Engine]@damageMax | `160` | `300` |
| Components / Component[Engine]@hullAffection | `1` | `0` |
| Components / Component[Engine] / DamageMultipliers / DamageMultiplier[explosion]@multiplier | `1` | `2` |
| Components / Component[Engine] / DamageMultipliers / DamageMultiplier[gaussbullet]@multiplier | `1` | `2` |
| Components / Component[Engine] / DamageBehaviors / DamageBehavior[MovementNotification] / MovementNotification@isFatal | `0` | `1` |
| Components / Component[FuelCan]@major | `1` | `0` |
| Components / Component[FuelCan]@isOnlyDamageableByPlayer | `1` | `0` |
| Components / Component[FuelCan] / DamageMultipliers / DamageMultiplier[bullet]@multiplier | `1.5` | `0.0` |
| Parts / Part[body] / Parts / Part[shitenTurret] / Parts / Part[shiten] / AnimatedJoint / Rotation@pitchSpeed | `70` | `10` |
| Parts / Part[body] / Parts / Part[shitenTurret] / AnimatedJoint / Rotation@yawSpeed | `75` | `20` |
| Components / Component[Hull] / DamageMultipliers / DamageMultiplier[bullet]@multiplier | — | `0.01` |
| Components / Component[Engine] / DamageMultipliers / DamageMultiplier[bullet]@multiplier | — | `0.1` |
| Components / Component[FuelCan] / DamageMultipliers / DamageMultiplier[explosion]@multiplier | — | `1.0` |
| Components / Component[FuelCan] / DamageMultipliers / DamageMultiplier[rocket_law]@multiplier | — | `1.0` |

### Asian_patrolboat

`Scripts/Entities/Vehicles/Implementations/Xml/Asian_patrolboat.xml`

| Parameter | Original | Mod |
|---|---|---|
| Damages / DamageMultipliers / DamageMultiplier[gaussbullet]@multiplier | `0.5` | `1.5` |

### Asian_tank

`Scripts/Entities/Vehicles/Implementations/Xml/Asian_tank.xml`

| Parameter | Original | Mod |
|---|---|---|
| Components / Component[engine]@hullAffection | `1` | `0` |
| Components / Component[engine] / DamageBehaviors / DamageBehavior[MovementNotification] / MovementNotification@isFatal | `0` | `1` |
| Parts / Part[tank] / Parts / Part[turret] / Parts / Part[cannon_base] / AnimatedJoint / Rotation@pitchSpeed | `31` | `1` |
| Parts / Part[tank] / Parts / Part[turret] / Parts / Part[cannon_base] / AnimatedJoint / Rotation@pitchAccel | `85` | `5` |
| Parts / Part[tank] / Parts / Part[turret] / Parts / Part[shitenTurret] / AnimatedJoint / Rotation@yawSpeed | `135` | `8` |
| Parts / Part[tank] / Parts / Part[turret] / AnimatedJoint / Rotation@yawSpeed | `37` | `2` |
| Parts / Part[tank] / Parts / Part[turret] / AnimatedJoint / Rotation@yawAccel | `115` | `10` |
| Parts / Part[massBox]@mass | `30000` | `45000` |
| MovementParams / Tank@steeringImpulseMin | `1` | `0.1` |
| MovementParams / Tank@steeringImpulseMax | `1.8` | `0.1` |
| MovementParams / Tank@steeringImpulseRelaxMin | `4` | `1` |
| MovementParams / Tank@steeringImpulseRelaxMax | `6` | `3` |
| MovementParams / Tank / Wheeled[idWheeledProps]@axleFriction | `500` | `1500` |
| Components / Component[engine] / DamageMultipliers / DamageMultiplier[gaussbullet]@multiplier | — | `2` |

### Asian_truck

`Scripts/Entities/Vehicles/Implementations/Xml/Asian_truck.xml`

| Parameter | Original | Mod |
|---|---|---|
| Damages / DamageMultipliers / DamageMultiplier[bullet]@multiplier | `0.02` | `0.01` |
| Damages / DamageMultipliers / DamageMultiplier[gaussbullet]@multiplier | `0.15000001` | `1.15000001` |
| Components / Component[Hull]@damageMax | `600` | `700` |
| Components / Component[Hull] / DamageMultipliers / DamageMultiplier[explosion]@multiplier | `2` | `0.5` |
| Components / Component[Hull] / DamageMultipliers / DamageMultiplier[law_rocket]@multiplier | `4` | `1` |
| Components / Component[Engine]@damageMax | `400` | `500` |
| Components / Component[Engine]@major | `1` | `0` |
| Components / Component[Engine]@hullAffection | `1` | `0` |
| Components / Component[Engine] / DamageMultipliers / DamageMultiplier[explosion]@multiplier | `1` | `2` |
| Components / Component[Engine] / DamageMultipliers / DamageMultiplier[gaussbullet]@multiplier | `1` | `2` |
| Components / Component[Engine] / DamageBehaviors / DamageBehavior[MovementNotification] / MovementNotification@isFatal | `0` | `1` |
| Components / Component[LeftFuelTank]@isOnlyDamageableByPlayer | `1` | `0` |
| Components / Component[LeftFuelTank] / DamageMultipliers / DamageMultiplier[bullet]@multiplier | `0.5` | `0.0` |
| Components / Component[RightFuelTank]@isOnlyDamageableByPlayer | `1` | `0` |
| Components / Component[RightFuelTank] / DamageMultipliers / DamageMultiplier[bullet]@multiplier | `0.5` | `0.0` |
| Components / Component[Hull] / DamageMultipliers / DamageMultiplier[bullet]@multiplier | — | `0.01` |
| Components / Component[Engine] / DamageMultipliers / DamageMultiplier[bullet]@multiplier | — | `0.1` |

### Civ_car1

`Scripts/Entities/Vehicles/Implementations/Xml/Civ_car1.xml`

| Parameter | Original | Mod |
|---|---|---|
| Components / Component[Engine]@hullAffection | `0.5` | `0.0` |
| Components / Component[Engine] / DamageMultipliers / DamageMultiplier[gaussbullet]@multiplier | `1` | `2` |

### US_apc

`Scripts/Entities/Vehicles/Implementations/Xml/US_apc.xml`

| Parameter | Original | Mod |
|---|---|---|
| Components / Component[engine]@hullAffection | `1` | `0` |
| Components / Component[engine] / DamageMultipliers / DamageMultiplier[gaussbullet]@multiplier | `0.1` | `2.1` |
| Components / Component[engine] / DamageBehaviors / DamageBehavior[MovementNotification] / MovementNotification@isFatal | `0` | `1` |

### US_ltv

`Scripts/Entities/Vehicles/Implementations/Xml/US_ltv.xml`

| Parameter | Original | Mod |
|---|---|---|
| Damages / DamageMultipliers / DamageMultiplier[bullet]@multiplier | `0.02` | `0.01` |
| Damages / DamageMultipliers / DamageMultiplier[moacbullet]@multiplier | `0.02` | `0.001` |
| Components / Component[Hull]@damageMax | `250` | `700` |
| Components / Component[Engine]@damageMax | `160` | `300` |
| Components / Component[Engine]@hullAffection | `1` | `0` |
| Components / Component[Engine] / DamageMultipliers / DamageMultiplier[gaussbullet]@multiplier | `1` | `2` |
| Components / Component[Engine] / DamageBehaviors / DamageBehavior[MovementNotification] / MovementNotification@isFatal | `0` | `1` |
| Parts / Part[body] / Parts / Part[shitenTurret] / Parts / Part[shiten] / AnimatedJoint / Rotation@pitchSpeed | `70` | `10` |
| Parts / Part[body] / Parts / Part[shitenTurret] / AnimatedJoint / Rotation@yawSpeed | `75` | `20` |

### US_tank

`Scripts/Entities/Vehicles/Implementations/Xml/US_tank.xml`

| Parameter | Original | Mod |
|---|---|---|
| Components / Component[engine]@hullAffection | `1` | `0` |
| Components / Component[engine] / DamageBehaviors / DamageBehavior[MovementNotification] / MovementNotification@isFatal | `0` | `1` |
| Components / Component[engine] / DamageMultipliers / DamageMultiplier[gaussbullet]@multiplier | — | `2` |
| Components / Component[engine] / DamageMultipliers / DamageMultiplier[gaussbullet]@splash | — | `0.5` |

### US_vtol

`Scripts/Entities/Vehicles/Implementations/Xml/US_vtol.xml`

| Parameter | Original | Mod |
|---|---|---|
| Damages / DamageMultipliers / DamageMultiplier[moacbullet]@multiplier | `0.025` | `0.5` |
| Components / Component[Hull] / DamageMultipliers / DamageMultiplier[bullet]@multiplier | `0.033` | `0.01` |
| Components / Component[Hull] / DamageMultipliers / DamageMultiplier[moacbullet]@multiplier | `0.025` | `0.01` |
| Components / Component[Hull] / DamageMultipliers / DamageMultiplier[gaussbullet]@multiplier | `0.0099999998` | `0.1` |
| Components / Component[Hull] / DamageMultipliers / DamageMultiplier[scout_moac]@multiplier | `0.5` | `0.01` |

## Starting equipment

### Player_Island

`Libs/EquipmentPacks/Player_Island.xml`

| Parameter | Original | Mod |
|---|---|---|
| Ammos / Ammo[lightbullet]@amount | `0` | `20` |

### Player_Island_E3_Demo

`Libs/EquipmentPacks/Player_Island_E3_Demo.xml`

| Parameter | Original | Mod |
|---|---|---|
| Ammos / Ammo[bullet]@amount | `200` | `400` |
| Ammos / Ammo[lightbullet]@amount | `0` | `20` |

### Player_Island_Full

`Libs/EquipmentPacks/Player_Island_Full.xml`

| Parameter | Original | Mod |
|---|---|---|
| Ammos / Ammo[lightbullet]@amount | `40` | `20` |

## Effects

### bulletimpacts

`Libs/MaterialEffects/FXLibs/bulletimpacts.xml`

| Parameter | Original | Mod |
|---|---|---|
| Effect[hit_mat_kevlar] / FlowGraph[blood_bullet_hit]@maxdist | `2` | `12` |
| Effect[hit_mat_kevlar_shotgun] / RandEffect#1 / Particle#1 / Name@maxscale | `0.8` | `3.8` |

### muzzleflash

`Libs/Particles/muzzleflash.xml`

| Parameter | Original | Mod |
|---|---|---|
| Particles#62@Name | `LAM.aimdot` | `LAM.aimdot_off` |
| Particles#62 / Params@Count | `10` | `0` |
| Particles#77@Name | `LAM.aimdot_fp` | `LAM.aimdot_fp_off` |
| Particles#77 / Params@Count | `35` | `0` |

## Difficulty profile (Bauer)

`Config/diff_bauer.cfg` — console variables for the hardest difficulty.
The mod's copy explains every value in comments (in Russian).

| Variable | Original | Mod |
|---|---|---|
| ai_SOMSpeedRelaxed | `0.05` | `0.0` |
| ai_SOMSpeedCombat | `0.01` | `0.0` |
| ai_RODAliveTime | `0.20` | `0.0` |
| ai_RODMoveInc | `0.25` | `0.0` |
| ai_RODStanceInc | `0.25` | `0.0` |
| ai_RODDirInc | `0.25` | `0.0` |
| ai_RODAmbientFireInc | `0.25` | `0.0` |
| ai_RODKillZoneInc | `-0.5` | `-1.0` |
| ai_RODReactionTime | `0.01` | `0.25` |
| ai_RODReactionDistInc | `0.0` | `0.015` |
| ai_RODReactionLeanInc | `0.01` | `0.25` |
| ai_RODReactionDirInc | `0.1` | `0.2` |
| ai_AmbientRoamDelay | — | `0.0` |
| ai_AllowAccuracyIncrease | — | `1` |
| ai_RODCoverFireTimeMod | `4.0` | `40.0` |
| ai_RODKillRangeMod | `0.4` | `2.0` |
| ai_RODCombatRangeMod | `1.0` | `2.0` |
| ai_AmbientFireUpdateInterval | `0.5` | `0.1` |
| ai_AmbientFireQuota | `20` | `50` |
| ai_RODLowHealthMercyTime | `1.5` | `0.0` |
| g_playerLowHealthThreshold | `40` | `150` |
| g_suitCloakEnergyDrainAdjuster | `1` | `2` |
| g_suitRecoilEnergyCost | `7` | `0.5` |
| g_suitSpeedEnergyConsumption | `110` | `100` |
| g_suitArmorHealthValue | `100.0` | `3500.0` |
| g_playerSuitArmorModeHealthRegenTime | `25` | `99999` |
| g_playerSuitArmorModeHealthRegenTimeMoving | `40` | `99999` |
| g_playerSuitHealthRegenTime | `45` | `99999` |
| g_playerSuitHealthRegenTimeMoving | `50` | `9999` |
| g_playerSuitHealthRegenDelay | `2.5` | `15` |
| g_playerSuitEnergyRechargeTimeArmor | `6` | `10` |
| g_playerSuitEnergyRechargeTimeArmorMoving | `7` | `10` |
| g_playerSuitEnergyRechargeTime | `8` | `10` |
| g_playerSuitEnergyRechargeDelay | `1.0` | `2.0` |
| g_playerHealthValue | `200.0` | `500.0` |
| hud_nightVisionConsumption | — | `0.5` |
| e_view_dist_ratio_vegetation | — | `100` |
| e_view_dist_ratio_detail | — | `100` |
| e_view_dist_ratio | — | `100` |
| e_vegetation_sprites_distance_ratio | — | `1.0` |
| e_vegetation_min_size | — | `0.0` |
| e_ShadowsCastViewDistRatio | — | `100` |
| r_Gamma | — | `0.9` |
| r_Contrast | — | `0.55` |
| r_Brightness | — | `0.48` |
| r_HDRBrightLevel | — | `0.55` |
| r_HDRLevel | — | `0.5` |
| r_HDREyeAdaptationSpeed | — | `0.3` |
| cl_playerLightRadius | — | `0.0` |
