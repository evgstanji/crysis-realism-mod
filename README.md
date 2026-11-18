# Crysis (2007) realism mod

I played the Crysis remaster, did not like what it did to the gameplay, and went back
to the original game to make it the way I wanted it: harder fights, a nanosuit that
costs you something, weight that you feel, and enemies that do not miss on purpose.

## How it plays

![A fight in the jungle from behind a rock](Docs/media/fight.gif)

A fight in the jungle. Enemies deal the same damage as you and health does not come back
by itself, so you fight from cover. The iron sights do not zoom. In the original game
enemies deal several times less damage and health regenerates on its own.

![Screen effects after hits](Docs/media/suit.gif)

Screen effects after hits. Every hit gives a distortion flash, and while you are wounded
the picture pulses with the heartbeat. The mod adds both.

![A tank turns its turret and gets a rocket](Docs/media/tank.gif)

A tank turns its turret toward me. The turret is slow now, so there is time to lean out
of the door and fire. The LAW holds one heavy rocket instead of three.

![Close fight inside a building](Docs/media/indoor.gif)

A close fight inside a building. An enemy runs into the room and drops after a short
burst. Bodies are three times heavier, so they fall down instead of flying away.

## What changed in the feel of the game

The gameplay is different, and every suit mode is useful now.

Without Armor you die very fast if you get caught in a burst. When enemies see you, they
keep pouring fire on that spot.

In the original game the only effect of damage was a red screen. Here you see it when
you are being shot at, and it is scary. The screen also shows when the suit is low on
energy. All this ties you to what is happening in the game much more.

When a bullet hits you without Armor, Nomad gets really bad at once. The game's own red
screen comes on, and on top of it there is a heartbeat. I took the heartbeat sound from a
free library and built it into a new sound bank. The sound is synced with the pulse on
the screen. The less health you have, the stronger the beat and the pulse.

![Hit without Armor: red screen and the heartbeat pulse](Docs/media/wounded.gif)

In a hard fight with low health you have to decide. Stay behind cover and try to get the
health back. Or turn Armor on, take the fire, and win a safe window before the next group
comes.

The glitch at low health may look like too much. It is there on purpose. I wanted to pass
on how Nomad feels. Otherwise a man takes a bullet from an AK and does not care. I could
have shown it in movement speed or something else, but I did not. The picture alone tells
you that you feel bad and the situation is critical. So the tactic is simple: act
carefully.

The weapon has inertia too. Nomad no longer holds the front and rear sights perfectly
lined up. They drift apart when you move, and the weapon lags when you move the mouse.

## What is inside

The mod changes the game in three layers:

- **C++**, the engine side, built with the [Crysis Mod SDK](https://github.com/ccomrade/c1-mod-sdk)
  (this repository is a fork of it): strength jump on hold, weapon inertia, iron sights
  without zoom, heavier ragdolls, a HUD crash fix. See the commits in `Code/Mod`.
- **Lua**, two new modules and hooks in the game scripts:
  [`CXP_SuitLogic.lua`](Mod/Scripts/CXP_SuitLogic.lua) (suit modes, energy, healing,
  heartbeat and screen effects) and [`CXP_Loadout.lua`](Mod/Scripts/CXP_Loadout.lua)
  (loadout weight, speed, jump, noise for the AI, weapon inertia).
- **XML and configs**: every weapon and projectile, vehicles, AI difficulty.

The mod was built with Claude Code as a pair programmer. The design, the balance numbers
and all the testing in the game are mine. Almost all of the weapon balance I changed by
hand. The vehicles took many attempts and rollbacks.

## All changes

Everything below is compared with Crysis 1.2.

- Every changed number, file by file: [Docs/parameter-changes.md](Docs/parameter-changes.md)
- Every change inside the game's own Lua scripts: [Docs/script-changes.md](Docs/script-changes.md)
- Engine code (C++): the commit history of `Code/Mod`

### Nanosuit

- Power mode is the default mode instead of Armor. When energy drops below 20, the suit switches to Power by itself.
- Only Power mode heals. Healing starts when energy is above 90% and stops when it falls to 20%. The original automatic health regeneration is switched off.
- Armor really absorbs damage, but it drains energy all the time it is on (like in Crysis 2 and 3) and slows you down.
- Speed mode drains energy all the time you move, not only when you sprint.
- Armor narrows the field of view, Speed widens it and makes the picture a bit brighter, as if the character is on stimulants.
- Two jumps in Power mode: a tap is a normal jump, holding the key for 0.25 s is a strength jump that costs 70 energy (C++).
- Player health is 200.

### Health and screen effects

- A heartbeat when you are wounded: a double beat that gets faster as health drops, with chromatic aberration and blur on every beat. The sound is my own FMOD bank with a sample from a free sound library.
- Every hit gives a short distortion flash.
- Healing is shown with a glow effect and the suit's repair sound.
- Low energy gives interference on screen and a sparking sound.
- In Armor mode the hit direction markers are hidden.

### Loadout weight

- Every weapon, grenade and charge has a weight in kg: SOCOM 1.2, FY71 4.3, SCAR 4.9, DSG-1 6.5, LAW 9.5, Hurricane minigun 10.
- The first 5 kg are free. Every extra kg costs 2.5% of speed, down to 45%. Power mode carries 12 kg for you.
- Weight lowers the jump (1.5% per kg, not lower than half) and makes Speed mode drain faster (5% per kg).
- Moving makes noise that enemies hear. The radius grows with speed and weight, up to 55 m. Crouching is quieter.
- The heavier the weapon in your hands, the more it lags behind the camera (C++, `g_weaponInertiaMultiplayer`).
- You carry 2–3 times less: SCAR ammo 280 → 140, grenades 10 → 3, C4 4 → 1. Walking speed 1.75 → 1.55.

### Weapons and ballistics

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

### Enemies

- Enemies deal the same damage as the player (originally several times less).
- Longer bursts and shorter pauses. Example, FY71: burst 1–10 → 4–31 rounds.
- The hardest difficulty (Delta, `diff_bauer.cfg`) is rewritten: instant detection, no evasion bonuses for the player, enemies keep shooting at your cover 10 times longer and fight from 5 times farther, up to 50 enemies can shoot at once (was 20). Reaction time went the other way, 0.01 → 0.25 s, so you get a split second to shoot first.
- No "mercy": when your health is low, enemies do not start missing on purpose.
- Enemy nanosuit soldiers were too tough. Their suit no longer absorbs damage and they take double damage.
- No lasers on enemy weapons.

### Vehicles

- Bullets no longer blow up vehicles. Shooting a car knocks out its engine and it stops. Vehicles still explode from explosives and fire.
- Gauss rifle does more damage to engines and rotors.
- The Korean tank is heavy: mass 30 → 45 t, more grip, the turret and the gun turn slowly, real inertia.
- Mounted and vehicle guns are retuned (damage, tracers).

### Bodies

- Bodies are 3 times heavier and fall harder, and the death impulse is weaker, so enemies no longer fly away like cotton after a shot (C++ + Lua, `g_ragdollMassScale`, `g_ragdollGravity`, `g_deathImpulseScale`).

### HUD

- Some HUD elements are removed: corner frames, hex icons, stealth compass.
- Laser dot effects are turned off.

### Engine code (C++)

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

### Tried and dropped

- Bullet penetration by material. The engine puts many different materials into one surface type, so either almost everything is shot through or almost nothing.
- Reworking enemy tactics in the AI scripts. The game has groundwork for it from the developers. A first branch (group attack through a leader) and debug logging are still in `AI_Utils.lua`, but I stopped there.

## Why it stopped

The mod does what I wanted from it. Some ideas hit the limits of a 2007 engine: bullet
penetration cannot tell materials apart well enough, and reworking enemy tactics needs
much more than scripts. Without players and feedback there was no reason to keep going.

There is still something to rebalance, the suit for one. I would change Speed and Cloak a
little, because right now they lose to Armor and Power. But I do not feel like doing it.

## Repository layout

| Path | What it is |
|---|---|
| `Code/` | C++ source of the mod DLL (Crysis Mod SDK + my changes) |
| `Mod/` | Game data: only the files the mod adds or changes, in the game's folder layout |
| `Mod/BuiltMod.bat` | Packs the mod data into `ZPatch99.pak` in the game folder |
| `tools/Launch_Original.bat`, `tools/Launch_Mod.bat` | Start the game without or with the mod: they hide or bring back `ZPatch99.pak` and add `-mod MyMod`. Put them next to `CryMP-Client64.exe` |
| `Docs/parameter-changes.md` | Every changed value in the game's XML, original → mod |
| `Docs/script-changes.md` | Every change inside the game's own Lua scripts |
| `Docs/media/` | Gameplay clips for this page |
| `Docs/SDK_README.md` | The original SDK readme: tools and build steps |

Not in this repository:

- Files of the game itself (textures, sounds, interface). The Crytek license does not allow sharing them, so the repository only has files the mod adds or changes.
- `CXP_Vars.lua`: fully commented out, its settings went back to `diff_bauer.cfg`.
- Game files where I only changed formatting (7 scripts and 1 XML).

## Build and install

1. Crysis 1.2.1 (GOG or Steam).
2. C++: follow [Docs/SDK_README.md](Docs/SDK_README.md), then build the `release-bin64` preset.
   The DLL goes to `Mods/MyMod/Bin64`. Start the game with `-mod MyMod`.
3. Game data: copy `Mod/` to `Crysis/Game/Mod` and run `BuiltMod.bat` (needs 7-Zip).

## License and credits

- Crysis Mod SDK: [ccomrade/c1-mod-sdk](https://github.com/ccomrade/c1-mod-sdk).
- Heartbeat sample: from a free sound library.
- The code is distributed under the CryENGINE 2 Mod SDK license in [LICENSE.txt](LICENSE.txt),
  free of charge and for non-commercial use only. You also need a legal copy of Crysis.

This site is not endorsed by or affiliated with Crytek or Electronic Arts. Trademarks are
the property of their respective owners. Game content copyright Crytek.
