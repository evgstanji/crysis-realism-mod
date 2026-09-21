# Changes

What the mod changes compared with Crysis 1.2, grouped by gameplay.

- Every changed number, file by file: [Docs/parameter-changes.md](Docs/parameter-changes.md)
- Every change inside the game's own Lua scripts: [Docs/script-changes.md](Docs/script-changes.md)
- Engine code (C++): the commit history of `Code/Mod`

## Nanosuit

- Power mode is the default mode instead of Armor. When energy drops below 20, the suit switches to Power by itself.
- Only Power mode heals. Healing starts when energy is above 90% and stops when it falls to 20%. The original automatic health regeneration is switched off.
- Armor really absorbs damage, but it drains energy all the time it is on (like in Crysis 2 and 3) and slows you down.
- Speed mode drains energy all the time you move, not only when you sprint.
- Armor narrows the field of view, Speed widens it and makes the picture a bit brighter, as if the character is on stimulants.
- Two jumps in Power mode: a tap is a normal jump, holding the key for 0.25 s is a strength jump that costs 70 energy (C++).
- Player health is 200.

## Health and screen effects

- A heartbeat when you are wounded: a double beat that gets faster as health drops, with chromatic aberration and blur on every beat. The sound is my own FMOD bank with a sample from a free sound library.
- Every hit gives a short distortion flash.
- Healing is shown with a glow effect and the suit's repair sound.
- Low energy gives interference on screen and a sparking sound.
- In Armor mode the hit direction markers are hidden.

## Loadout weight

- Every weapon, grenade and charge has a weight in kg: SOCOM 1.2, FY71 4.3, SCAR 4.9, DSG-1 6.5, LAW 9.5, Hurricane minigun 10.
- The first 5 kg are free. Every extra kg costs 2.5% of speed, down to 45%. Power mode carries 12 kg for you.
- Weight lowers the jump (1.5% per kg, not lower than half) and makes Speed mode drain faster (5% per kg).
- Moving makes noise that enemies hear. The radius grows with speed and weight, up to 55 m. Crouching is quieter.
- The heavier the weapon in your hands, the more it lags behind the camera (C++, `g_weaponInertiaMultiplayer`).
- You carry 2–3 times less: SCAR ammo 280 → 140, grenades 10 → 3, C4 4 → 1. Walking speed 1.75 → 1.55.

## Weapons and ballistics

- Every weapon is retuned: damage, fire rate, magazine, reload time, recoil pattern, spread, damage drop over distance. Example, FY71: damage 80 → 130, reload 2.75 → 3.75 s.
- All bullets and projectiles fall with real gravity (−10 instead of 0…−1), so there is bullet drop at long range.
- Every round is a tracer, and tracers fly at the bullet's speed.
- LAW: one heavy rocket per load instead of three, damage 300 → 1500, rocket speed 75 → 300.
- Alien weapons fire very fast projectiles (100 → 900).
- C4 has a bigger blast (radius 12 → 25 m). Grenades and flashbangs are retuned.
- No laser sights anywhere: removed from weapons and disabled in the engine code (C++).
- FY71 has no sniper scope, only the assault scope.
- Iron sights and red dots do not zoom (C++, `g_ironSightFovScale`). Only real scopes zoom.
- Aiming down the sights settles slower (C++, `g_ironSightInertiaMultiplayer`).
- Gunshots carry farther, so enemies hear you from farther away.

## Enemies

- Enemies deal the same damage as the player (originally several times less).
- Longer bursts and shorter pauses. Example, FY71: burst 1–10 → 4–31 rounds.
- The hardest difficulty (Delta, `diff_bauer.cfg`) is rewritten: instant detection, no evasion bonuses for the player, enemies keep shooting at your cover 10 times longer and fight from 5 times farther, up to 50 enemies can shoot at once (was 20). Reaction time went the other way, 0.01 → 0.25 s, so you get a split second to shoot first.
- No "mercy": when your health is low, enemies do not start missing on purpose.
- Enemy nanosuit soldiers were too tough. Their suit no longer absorbs damage and they take double damage.
- No lasers on enemy weapons.

## Vehicles

- Bullets no longer blow up vehicles. Shooting a car knocks out its engine and it stops. Vehicles still explode from explosives and fire.
- Gauss rifle does more damage to engines and rotors.
- The Korean tank is heavy: mass 30 → 45 t, more grip, the turret and the gun turn slowly, real inertia.
- Mounted and vehicle guns are retuned (damage, tracers).

## Bodies

- Bodies are 3 times heavier and fall harder, and the death impulse is weaker, so enemies no longer fly away like cotton after a shot (C++ + Lua, `g_ragdollMassScale`, `g_ragdollGravity`, `g_deathImpulseScale`).

## HUD

- Some HUD elements are removed: corner frames, hex icons, stealth compass.
- Laser dot effects are turned off.

## Engine code (C++)

New console variables and their defaults:

| Variable | Default | What it does |
|---|---|---|
| `g_strengthJumpHoldTime` | 0.25 | Hold time for the strength jump in Power mode |
| `g_strengthJumpCost` | 70 | Energy cost of the strength jump |
| `g_weaponInertiaMultiplayer` | −2.5 | How much the weapon lags behind the camera (set from weapon weight by Lua) |
| `g_ironSightInertiaMultiplayer` | 1.4 | How fast the sight settles when aiming (1.0 = original) |
| `g_ironSightFovScale` | 1.0 | Zoom of iron sights and red dots (1.0 = no zoom) |
| `g_ragdollMassScale` | 3.0 | Body mass multiplier |
| `g_ragdollGravity` | 20 | Body gravity (original 15) |
| `g_deathImpulseScale` | 0.35 | How far a body is thrown by the killing shot (1.0 = original) |

Changed defaults: the original suit health regeneration is off (the mod heals in Lua), energy starts recharging 2 s after use, intro videos are skipped.

Fix: the vehicle HUD read an uninitialized value for boats and tanks, which crashed the Debug build.

## Tried and dropped

- Bullet penetration by material. The engine puts many different materials into one surface type, so either almost everything is shot through or almost nothing.
- Reworking enemy tactics in the AI scripts. The game has groundwork for it from the developers. A first branch (group attack through a leader) and debug logging are still in `AI_Utils.lua`, but I stopped there.

## Not in this repository

- Files of the game itself (textures, sounds, interface). The Crytek license does not allow sharing them, so the repository only has files the mod adds or changes.
- `CXP_Vars.lua`: fully commented out, its settings went back to `diff_bauer.cfg`.
- Game files where I only changed formatting (7 scripts and 1 XML).
