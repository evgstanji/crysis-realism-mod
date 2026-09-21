# Crysis (2007) realism mod

I played the Crysis remaster, did not like what it did to the gameplay, and went back
to the original game to make it the way I wanted it: harder fights, a nanosuit that
costs you something, weight that you feel, and enemies that do not miss on purpose.

The mod changes the game in three layers:

- **C++** — engine side, built with the [Crysis Mod SDK](https://github.com/ccomrade/c1-mod-sdk)
  (this repository is a fork of it): strength jump on hold, weapon inertia, iron sights
  without zoom, heavier ragdolls, a HUD crash fix. See the commits in `Code/Mod`.
- **Lua** — two new modules and hooks in the game scripts:
  [`CXP_SuitLogic.lua`](Mod/Scripts/CXP_SuitLogic.lua) (suit modes, energy, healing,
  heartbeat and screen effects) and [`CXP_Loadout.lua`](Mod/Scripts/CXP_Loadout.lua)
  (loadout weight, speed, jump, noise for the AI, weapon inertia).
- **XML and configs** — every weapon and projectile, vehicles, AI difficulty.

<!-- video link goes here -->

## What is different

The short version is below, the full list is in [CHANGES.md](CHANGES.md).

- Only Power mode heals, and healing costs energy. Armor and Speed drain energy all the time.
- Everything you carry has weight: it changes your speed, your jump and how far enemies hear you.
- All bullets drop with gravity, every round is a tracer, iron sights do not zoom, no laser sights.
- Enemies deal the same damage as you, fire long bursts, keep your cover under fire and never give you a "mercy" miss.
- Bullets stop a car by knocking out its engine instead of blowing it up. Tanks are heavy and turn slowly.
- A heartbeat, blur and hit flashes show how badly you are hurt.

## Repository layout

| Path | What it is |
|---|---|
| `Code/` | C++ source of the mod DLL (Crysis Mod SDK + my changes) |
| `Mod/` | Game data: only the files the mod adds or changes, in the game's folder layout |
| `Mod/BuiltMod.bat` | Packs the mod data into `ZPatch99.pak` in the game folder |
| `tools/Launch_Original.bat`, `tools/Launch_Mod.bat` | Start the game without or with the mod: they hide or bring back `ZPatch99.pak` and add `-mod MyMod`. Put them next to `CryMP-Client64.exe` |
| `CHANGES.md` | What changed, by gameplay |
| `Docs/parameter-changes.md` | Every changed value in the game's XML, original → mod |
| `Docs/script-changes.md` | Every change inside the game's own Lua scripts |
| `Docs/SDK_README.md` | The original SDK readme: tools and build steps |

## Build and install

1. Crysis 1.2.1 (GOG or Steam).
2. C++: follow [Docs/SDK_README.md](Docs/SDK_README.md), then build the `release-bin64` preset.
   The DLL goes to `Mods/MyMod/Bin64`. Start the game with `-mod MyMod`.
3. Game data: copy `Mod/` to `Crysis/Game/Mod` and run `BuiltMod.bat` (needs 7-Zip).

## Why it stopped

The mod does what I wanted from it. Some ideas hit the limits of a 2007 engine: bullet
penetration cannot tell materials apart well enough, and reworking enemy tactics needs
much more than scripts. Without players and feedback there was no reason to keep going.

The mod was built with Claude Code as a pair programmer. The design, the balance numbers
and all the testing in the game are mine.

## License and credits

- Crysis Mod SDK: [ccomrade/c1-mod-sdk](https://github.com/ccomrade/c1-mod-sdk).
- Heartbeat sample: from a free sound library.
- The code is distributed under the CryENGINE 2 Mod SDK license in [LICENSE.txt](LICENSE.txt),
  free of charge and for non-commercial use only. You also need a legal copy of Crysis.

This site is not endorsed by or affiliated with Crytek or Electronic Arts. Trademarks are
the property of their respective owners. Game content copyright Crytek.
