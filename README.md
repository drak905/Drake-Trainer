# Drake Trainer

[![License: AGPL-3.0](https://img.shields.io/badge/License-AGPL--3.0-blue.svg)](LICENSE)
[![Platform: Windows | macOS](https://img.shields.io/badge/Platform-Windows%2010%20%7C%2011%20%7C%20macOS-0078D6.svg)](https://microsoft.com/windows)
[![Games Supported](https://img.shields.io/badge/Games%20Supported-55%20Titles-brightgreen.svg)](#game-catalog--feature-matrix)
[![Standalone](https://img.shields.io/badge/Injection-Zero%20External%20Tools-orange.svg)](#key-highlights)

> The project web page ([drak905.github.io/Drake-Trainer](https://drak905.github.io/Drake-Trainer/)) opens in **Vietnamese** by default. Use the **VI | EN** switch in the header, or add `?lang=en` to the address, for English.

A curated preservation suite of custom **game trainers, in-game HUD overlay menus, native DLL proxy injectors, BepInEx Harmony plugins, and bytecode patches** created by Drake.

Every trainer in this repository is built to be **100% portable, non-destructive, and self-contained**. They require no Cheat Engine, no paid trainer subscriptions, and no complex injection tools.

---

## Key Highlights

- **Dual 1-Click Launchers**: Every trainer provides `Install.bat` (double-click to install) and `install.ps1` (with automatic game path detection for Steam, Epic Games, and GOG Galaxy).
- **Clean Uninstallation**: Original vanilla files are automatically backed up as `.VANILLA`. Double-clicking `Uninstall.bat` instantly restores the game to its pristine vanilla state.
- **In-Game Menus & Overlays**: Featuring Dear ImGui DirectX 11 overlays, UE4SS interactive HUDs, and native retro pixel radar / ESP maps.
- **Complete Rebuildable Source Code**: Full C/C++, C#, Java, Python, and Lua source code and build scripts are included for every trainer.
- **Coexistence Ready**: Built to coexist seamlessly with custom localization packs and community mods.

---

## Game Catalog & Feature Matrix

| # | Game | Engine | Injection Route | Key Features | Folder |
| :-: | :--- | :--- | :--- | :--- | :-: |
| **01** | **[Afterimage](trainers/01.Afterimage)** | Unreal Engine 4 | UE4SS Lua Mod (`dwmapi.dll`) | God Mode (`F1`), Add +100 to every bag item (`F2`), Add +100,000 money (`F10`), Unlimited Jump (`F3`), Game Speed x2 (`F4`), Infinite Dash (`End`), Infinite Mana (`F5`), One-Hit Kill (`F6`), Full Heal (`F7`), Map Item Markers (`PageUp`), Reveal Full Map (`Del`), Add +5 Talent Points (`PageDown`), Minimap Camera (`F12`) | [View](trainers/01.Afterimage) |
| **02** | **[Astral Ascent](trainers/02.Astral-Ascent)** | Chowdren (C++) | Native Proxy DLL (`winmm.dll`) | In-Game Trainer Panel (`F10`) with God Mode, Infinite Mana, Unlimited Air Jumps, One-Hit Kill, Currency Modifiers (+1000 / set 99999 / infinite), Max HP setter and Heal, Editor for 123 game variables | [View](trainers/02.Astral-Ascent) |
| **03** | **[Bō: Path of the Teal Lotus](trainers/03.Bo-Path-of-the-Teal-Lotus)** | Unity Mono | BepInEx 5 + Harmony (`winhttp.dll`) | God Mode (`F1`), Collectibles on map (`F2`), Add Money (`F3`), Infinite Money (`F4`), Unlimited Jump (`F5`), Speed x2 (`F6`), One-Hit Kill (`F7`), Infinite Tea (`F8`), Full Heal (`F9`), Infinite Items (`F10`), Add Items (`F11`), Return to safe ground (`Home`) | [View](trainers/03.Bo-Path-of-the-Teal-Lotus) |
| **04** | **[Creature in the Well](trainers/04.Creature-in-the-Well)** | Unreal Engine 4 | Native Proxy DLL (`xinput1_3.dll`) | God Mode (`F1`), Infinite Money (`F2`), Add Money (`F3`), Unlimited Dash (`F4`), Speed x2 (`F5`), One-Hit Kill (`F6`), Full Heal (`F7`) | [View](trainers/04.Creature-in-the-Well) |
| **05** | **[Dead Cells](trainers/05.Dead-Cells)** | HashLink / Heaps | Bytecode Patcher | God Mode (`F1`), Add money (`F2`), Unlimited gold & cells (`F3`), Unlimited Jumps (`F4`), Speed x2 (`F5`), Reveal map & items (`F6`), Unlimited items (`F7`), Full heal (`F8`), Trainer menu (`F12`) | [View](trainers/05.Dead-Cells) |
| **06** | **[Death's Gambit: Afterlife](trainers/06.Deaths-Gambit-Afterlife)** | GameMaker Studio 2 | UTMT Hook + `xdelta3` Patch | God Mode + Infinite Healing Feathers (`F1`), Infinite Endurance + Soul Energy + Ammo (`F2`), Essence Pickup Bonus +999 (`F3`), Unlimited Jump (`F4`), One-Hit Kill (`F5`), +99,999 Ultra Essence (`G`) | [View](trainers/06.Deaths-Gambit-Afterlife) |
| **07** | **[Ghost Song](trainers/07.Ghost-Song)** | Unity IL2CPP (DX11) | Native Proxy (`version.dll`) + ImGui | In-Game Dear ImGui Menu (`Insert`/`F10`), God Mode (`F1`), Add Spirit (`F2`), Infinite Spirit (`F3`), Unlimited Jump (`F4`), Move speed x2 (`F5`), One-Hit Kill (`F6`), Heal (`F7`), Infinite Stamina (`F8`), Show all on map (`F9`), Give all items (`F11`) | [View](trainers/07.Ghost-Song) |
| **08** | **[Guacamelee! STCE](trainers/08.Guacamelee-STCE)** | Custom C++ Engine | Native Proxy DLL (`dinput8.dll`) | God Mode (`F1`), Infinite Stamina (`F2`), Add +10,000 Pesos (`F3`), Unlimited Money (`F4`), Unlimited Jump (`F5`), Move Speed x2 (`F6`), Show Entire Map + Items (`F7`), One-Hit Kill (`F8`), Infinite Intenso (`F10`), Game debug menu (`F11`) | [View](trainers/08.Guacamelee-STCE) |
| **09** | **[Gunslugs](trainers/09.Gunslugs)** | Java 8 / LWJGL 2 | Classpath Prepend (`config.json`) | God Mode (`F1`), Add +500 Coins (`F2`), Unlimited Money & Items (`F3`), Unlimited Jump (Jetpack) (`F4`), Move Speed x2 (`F5`), Show All Items on Map (ESP) (`F6`), One-Hit Kill (`F7`), Cycle Weapon (`F8`) | [View](trainers/09.Gunslugs) |
| **10** | **[Gunslugs 2](trainers/10.Gunslugs-2)** | Java 8 / LWJGL 2 | Classpath Prepend (`config.json`) | God Mode (`F1`), Add +500 Coins (`F2`), Unlimited Money & Items (`F3`), Unlimited Jump (`F4`), Move Speed x2 (`F5`), Show All Items on Map (ESP) (`F6`), One-Hit Kill (`F7`), Cycle Weapon (`F8`) | [View](trainers/10.Gunslugs-2) |
| **11** | **[Gunslugs 3: Rogue Tactics](trainers/11.Gunslugs-3-Rogue-Tactics)** | Java 8 / LWJGL | Classpath Prepend (`config.json`) | God Mode (`F1`), Add Money & Resources (`F2`), Unlimited Money & Items (`F3`), Unlimited Jump (`F4`), Move Speed x2 (`F5`), Show All Items on Map (ESP) (`F6`), One-Hit Kill (`F7`), Cycle Weapon (`F8`) | [View](trainers/11.Gunslugs-3-Rogue-Tactics) |
| **12** | **[9 Years of Shadows](trainers/12.Nine-Years-of-Shadows)** | Unity Mono | BepInEx 5 + Harmony (`winhttp.dll`) | God Mode (`F1`), Add Coins (`F2`), Infinite Money (`F3`), Unlimited Jump (`F4`), Speed x2 (`F5`), One-Hit Kill (`F6`), Infinite Magic (`F7`), Full Heal (`F8`), Reveal Map (`F10`), Items on Map (`F11`), Unlimited Items (`F12`), Walk Through Gates (`Home`), Walk Through Walls (`End`) | [View](trainers/12.Nine-Years-of-Shadows) |
| **13** | **[Ogu and the Secret Forest](trainers/13.Ogu-and-the-Secret-Forest)** | Unity Mono | BepInEx 5 + Harmony (`winhttp.dll`) | God Mode (`F1`), Add Money (`F2`), Infinite Money (`F3`), Speed x2 (`F4`), No Cooldowns (`F5`), One-Hit Kill (`F6`), Full Heal (`F7`) | [View](trainers/13.Ogu-and-the-Secret-Forest) |
| **14** | **[Shogun Showdown](trainers/14.Shogun-Showdown)** | Unity 2021 Mono | BepInEx 5.4.23 + HarmonyX | God Mode (`F1`), Add Coins +100 (`F2`), Infinite Money (`F3`), Unlimited Special Move (`F4`), Game Speed x2 (`F5`), Move Distance x2 (`F6`), One-Hit Kill (`F7`), No Tile Cooldown (`F8`), Infinite Consumables (`F9`), Reveal Map (`F10`), Full Heal (`F11`), Add Meta Currency +100 (`PageUp`), Give next consumable (`PageDown`) | [View](trainers/14.Shogun-Showdown) |
| **15** | **[Voidwrought](trainers/15.Voidwrought)** | Unity Mono | BepInEx 5 + Harmony (`winhttp.dll`) | God Mode (`F1`), Add Money (`F2`), Infinite Money + Items (`F3`), Unlimited Jump (`F4`), Speed x2 (`F5`), One-Hit Kill (`F6`), Full Heal (`F7`), Infinite Flasks + Charges (`F8`), Show Items (`F9`), Reveal Whole Map (`F10`), Noclip (`F11`), Fill material / currency stacks (`Home`), Unlock every relic and crest (`End`) | [View](trainers/15.Voidwrought) |
| **16** | **[Wizard of Legend](trainers/16.Wizard-of-Legend)** | Unity Mono | Mono.Cecil IL Injector | Unlocks Native Developer Debug Menu (`Backspace`), God Mode (`2`), Max Difficulty (`1`), Slow-mo (`3`), Fullscreen Minimap (`4`), +9999 Gold / +999 Chaos Gems, Wrath of Developer (Kill All) | [View](trainers/16.Wizard-of-Legend) |
| **17** | **[Eastern Exorcist](trainers/17.Eastern-Exorcist)** | Unity Mono | Mono Metadata Reflection | Damage Immunity (`TakeDamageFactor = 0`), Attack 10x, Soul 10x, 2x Move Speed, Free Level-Ups, Free Skill Nodes | [View](trainers/17.Eastern-Exorcist) |
| **18** | **[Figment](trainers/18.Figment)** | Unity Mono | Singleton Root Keeper | No Damage (`isInvulnerable = 1`), Character Speed 2.0x, Camera Zoom Expansion (`2.66x`), Scene-Transition Auto-Keeper | [View](trainers/18.Figment) |
| **19** | **[Figment 2: Creed Valley](trainers/19.Figment-2-Creed-Valley)** | Unity Mono | Root-Motion Animator Hook | God Mode (`isInvulnerable = 1`), Animation & Run Speed 3.0x, Max Health, Shard Collector, Camera Zoom 5.0x | [View](trainers/19.Figment-2-Creed-Valley) |
| **20** | **[Jotun: Valhalla Edition](trainers/20.Jotun-Valhalla-Edition)** | Unity Mono | Pawn Metadata Reflection | God Power Charges 99 (never deplete), Move Speed 4.0x, Normal Attack 100 dmg, Charged Attack 100 dmg | [View](trainers/20.Jotun-Valhalla-Edition) |
| **21** | **[[REDACTED]](trainers/21.Redacted)** | Unreal Engine 4 | Guarded VTable Hook | No Damage (Player VTable Guarded), 100x Collected Items Multiplier, Live Currency Wallet Resolver | [View](trainers/21.Redacted) |
| **22** | **[River City Girls](trainers/22.River-City-Girls)** | Unity Mono | Persistent Mono Root Keeper | No Damage (Invincibility), One-Hit Kill (100,000x dmg), Money & XP Gain 10x, Speed 2.0x, Max All Character Stats | [View](trainers/22.River-City-Girls) |
| **23** | **[ScourgeBringer](trainers/23.ScourgeBringer)** | Native AOT (64-bit) | Static Module Pointer Path | Infinite HP / Max HP, Blood Shards, Skill Points, Unlimited Buff Stacks (Reload +500%, Sword +500%, Gun +500%) | [View](trainers/23.ScourgeBringer) |
| **24** | **[Sol Cesto](trainers/24.Sol-Cesto)** | Construct 3 / WebView2 | Chrome DevTools Protocol (CDP) | Dual Launcher (`PlaySolCesto.bat`), God Mode (Infinite Lives & Shields), Infinite Gold & Keys, Instant Room Clear, Unlock All Stars | [View](trainers/24.Sol-Cesto) |
| **25** | **[SpeedBrawl](trainers/25.SpeedBrawl)** | Unity 2019 Mono | BepInEx 5.4.23 + HarmonyX (`winhttp.dll`) | In-Game Menu (`Insert`), God Mode (`F1`), Unlimited Air Jumps (`F2`), 2x Move Speed (`F3`), Infinite Stamina/Special (`F4`), Infinite Coins (`F5`), Add +100k Coins (`F6`), Infinite Items (`F7`), Unlock All Gear (`F8`), Show All Items/ESP (`F9`), One-Hit Kill (`F10`), Unlock All Championships (`F11`), Force Save (`Home`) | [View](trainers/25.SpeedBrawl) |
| **26** | **[Knightica](trainers/26.Knightica)** | Unity 2022 Mono | BepInEx 5.4.23 + HarmonyX (`winhttp.dll`) | In-Game Menu (`Insert`/`Home`), God Mode (`F1`), +10k Gold & +50 Rerolls (`F2`), Infinite Money & Items (`F3`), Unlimited Rerolls & All Board Tiles (`F4`), 1x/2x/4x Speed (`F5`), Map Steps & Enemy/Item Intel (`F6`), One-Hit Kill (`F7`), Level Up Shop & Troop XP (`F8`), Unlock All Commanders & Codex (`F9`) | [View](trainers/26.Knightica) |
| **27** | **[Mark of the Deep](trainers/27.Mark-of-the-Deep)** | Unreal Engine 5.6 | UE4SS v4.0.0 Lua mod (`dwmapi.dll`) | In-Game Panel (`F11` hides/shows), God Mode (`F1`), +5,000 Gold (`F2`), Unlimited Money & Items (`F3`), Unlimited Jump on `J` (`F4`), 2x Move Speed (`F5`), Show Full Map (`F6`), Infinite SP (`F7`), Full Heal (`F8`), Unlock All Abilities/Firearms/Trinkets (`F9`), Kill Nearby Enemies (`F10`) | [View](trainers/27.Mark-of-the-Deep) |
| **28** | **[Rogue Legacy](trainers/28.Rogue-Legacy)** | .NET 4.0 x86 (FNA) | `RLModLoader` `AppDomainManager` + HarmonyX | In-Game Menu (`Insert`/`Home`), God Mode (`F1`), +50k Gold (`F2`), Unlimited Money/Mana/Weight (`F3`), Unlimited Jump & Air Dash (`F4`), Move Speed `1x`/`2x`/`3x` (`F5`), Full Map Reveal & Item ESP (`F6`), One-Hit Kill (`F7`), Unlock Blueprints & Runes (`F8`), Unlock All Abilities (`F9`), Full Heal / Max Manor / Kill Room | [View](trainers/28.Rogue-Legacy) |
| **29** | **[Wonder Boy: The Dragon's Trap](trainers/29.Wonder-Boy-The-Dragons-Trap)** | Custom Engine (emulated Master System) | Native Proxy DLL (`winmm.dll`) + MinHook + ImGui DX11 | In-Game Menu (`F10`), God Mode (`F3`), Add Gold (`F4`), Unlimited Money & Items (`F5`), Unlimited Jump (`F6`), 2x Move Speed (`F7`), Reveal All Locations (`F11`), Get All 6 Stones (`F12`), One-Hit Kill (menu, experimental) | [View](trainers/29.Wonder-Boy-The-Dragons-Trap) |
| **30** | **[Neon Abyss](trainers/30.Neon-Abyss)** | Unity 2018.4 Mono | BepInEx 5.4.23.3 + Harmony (`winhttp.dll`) | In-Game Menu (`F8`), God Mode (`F1`), +1,000 Coins (`F2`), Unlimited Money & Items (`F3`), Unlimited Jump (`F4`), 2x Move Speed (`F5`), Show All Rooms & Items on Map (`F6`), Heal (`F7`), One-Hit Kill (`F9`); achievements are off while a feature is on | [View](trainers/30.Neon-Abyss) |
| **31** | **[Cris Tales](trainers/31.Cris-Tales)** | Unity 2019.4 Mono | BepInEx 5.4.23.3 + HarmonyX (`winhttp.dll`) | In-Game Menu (`Insert`/`Home`), God Mode (`F1`), +50k Marbles (`F2`), Unlimited Money & Items (`F3`), Infinite MP & Max Syncro (`F4`), 1x/2x/3x Move Speed (`F5`), Show All Chests & Items ESP (`F6`), One-Hit Kill (`F7`), Auto Perfect RTE (`F8`), No Random Encounters (`F9`), Full Heal / Instant Win / 1x-5x EXP & Gold / +10 Items | [View](trainers/31.Cris-Tales) |
| **32** | **[Enter the Gungeon](trainers/32.Enter-the-Gungeon)** | Unity 2017.4 Mono | BepInEx 5.4.23.3 + Harmony (`winhttp.dll`) | In-Game Menu (`F8`), God Mode (`F1`), +500 Casings (`F2`), Unlimited Money & Items (`F3`), Unlimited Dodge-Roll Chain (`F4`, the game has no jump), 2x Move Speed (`F5`), Reveal Map (`F6`), Heal (`F7`), One-Hit Kill (`F9`), +100 Hegemony Credits kept in the save (`F10`); no Epic app needed to start | [View](trainers/32.Enter-the-Gungeon) |
| **33** | **[20XX](trainers/33.20XX)** | Custom C++ Engine (32-bit, D3D9) | Native Proxy DLL (`dinput8.dll`) + MinHook + Dear ImGui | In-Game Menu (`F9`, keyboard only), God Mode (`F1`), Unlimited Energy (`F3`), Unlimited Jump / air jumps (`F4`), 2x Move Speed (`F5`), Refill Health & Energy (`F7`), Menu Language VI / EN (`F11`); money, items and one-hit kill are not in v1, the game has no map; online score upload is not blocked | [View](trainers/33.20XX) |
| **34** | **[Next Up Hero](trainers/34.Next-Up-Hero)** | Unity 2017.1 Mono | BepInEx 5.4.23.3 + Harmony (`winhttp.dll`) | **Offline only** (online the trainer is off; `F12` goes offline). In-Game Menu (`F9`, `Shift+F9` VI / EN), God Mode (`F1`), Heal (`F2`), Add 1000 Tokens (`F3`), Unlimited Tokens (`F4`), Unlimited Dash (`F5`, no jump in game), 2x Move Speed (`F6`), Pickup Markers (`F7`) + Wide Camera (`F8`) (no map in game), One-Hit Kill (`F10`), Unlock All Items (`F11`); God Mode and One-Hit Kill tested with the game's damage method only, not real fights or bosses; offline save may sync to the server later | [View](trainers/34.Next-Up-Hero) |
| **35** | **[Crashlands](trainers/35.Crashlands)** | GameMaker Studio 2 (YYC, 64-bit) | Native Proxy DLL (`winmm.dll`) + MinHook + Dear ImGui (D3D11) | In-Game Menu (`F10` / `Insert`), God Mode (`F1`), Add Resources (`F3`, the game has no money), 2x Move Speed (`F6`), Unlock All Recipes (`F8`, game message only seen), Teleport (`F9`) seen working; Heal (`F2`), Unlimited Items (`F4`), No Cooldown (`F5`, the game has no jump) and Reveal Map (`F7`) **not tested**; off in Hardcore saves; start the game from Epic; synced stats / achievements may be raised | [View](trainers/35.Crashlands) |
| **36** | **[Guacamelee! 2](trainers/36.Guacamelee-2)** | DrinkBox native C++ engine (x64, Direct3D 11) | Native Proxy DLL (`dinput8.dll`) + MinHook + Dear ImGui (D3D11) | In-Game Menu (`F12` / `Insert`), God Mode (`F1`), Infinite Stamina (`F2`), Add Gold (`F3`), Unlimited Money (`F4`), Unlimited Jump (`F5`), Move Speed x2 (`F6` / `F9`), Show Whole Map (`F7`), One-Hit Kill (`F8`, off by default), Infinite Intenso (`F10`), Add Platinum (`F11`); **every key and the menu are not tested in the game** (needs the Epic login); start the game from Epic; achievements / leaderboard warning | [View](trainers/36.Guacamelee-2) |
| **37** | **[Down in Bermuda](trainers/37.Down-in-Bermuda)** | Unity IL2CPP (Windows x64 / macOS Universal) | Native Proxy (`version.dll` Win / `GameAssembly.dylib` Mac) + Dear ImGui (D3D11 / Metal) + il2cpp C API by name | In-Game Menu (`F9` / `Insert` / `Cmd+Shift+M`), Unlock All Islands (`F1`), Reveal Star Map (`F2`), Fill Star Gates (`F3`), All Keys (`F4`), All Relics (`F5`), Time x2 (`F6`), Item Markers (`F7`), Gate Debug Skip (`F8`), Menu Language EN / VI (`F11`), Diagnostics (`F12`); puzzle game, so **no god mode, money or jump**; includes native macOS Universal port in `macos/` | [View](trainers/37.Down-in-Bermuda) |
| **38** | **[Moonlighter](trainers/38.Moonlighter)** | Unity 2019.2 Mono (GOG build 1.14.37.14) | BepInEx 5.4.23.3 + Harmony (`winhttp.dll`) | In-Game Menu (`F9`), God Mode (`F1`, flies), +100,000 Gold (`F2`), Unlimited Gold (`F3`), Roll Without Cooldown + No Hole Fall (`F4`, the game has no jump), 2x Move Speed (`F5`), Automap (`F6`), Full Heal (`F7`), Unlimited Potions (`F8`), Teleport to Floor End (`F10`), Menu Language EN / VI (`F11`), Give Item Stack (`F12`); tested with real F-keys in a scratch copy, not tested: god mode through walls and bosses, real hits and traps, a real shop buy, a real hole, a real potion use, the boss-door teleport; gold of 5,000 and up unlocks the gold achievements in the save | [View](trainers/38.Moonlighter) |
| **39** | **[Berserk Boy](trainers/39.Berserk-Boy)** | GameMaker Studio 2 (YYC, 64-bit; GOG build 1.0.6, exe 0.0.6.3) | Native Proxy DLL (`winmm.dll`) + MinHook on named script functions + Dear ImGui (D3D11) | In-Game Menu (`F10` / `Insert`), God Mode (`F1`), Refill Health / Energy / Berserk (`F2`), Add Money (`F3`), Unlimited Money (`F4`), 2x Move Speed (`F5`), Unlimited Air Jump (`F6`), Unlimited Lives / Energy / Berserk (`F7`, the game has no items), Unlock All Worlds (`F8`, experimental, the game has no map); tested with real F-keys in a scratch copy, not tested: god mode against real enemies, spikes and pits, F8 effect, speed and jump in a real level, controller; works without GOG Galaxy; cheats change the save | [View](trainers/39.Berserk-Boy) |
| **40** | **[Midnight Fight Express](trainers/40.Midnight-Fight-Express)** | Unity 2020.3.32f1 IL2CPP (x64, D3D11; GOG build 1.021) | Native Proxy DLL (`version.dll`) + MinHook (8 hooks, il2cpp classes found by name) + Dear ImGui (D3D11) | In-Game Menu (`F9` / `Insert`), God Mode (`F1`), Add Money + skill points (`F2`), Unlimited Money (`F3`), No Fall Death + Unlimited Stamina (`F4`), 2x Move Speed (`F5`), Show Pickups / Weapons / Characters (`F6`, unproven), Full Heal + Rage (`F7`), Unlimited Ammo + Unbreakable Weapons (`F8`, not tested), Menu Language VI / EN (`F11`); tried with real keys in a real game start, not tested: F6, F8, one-hit kill, god mode against real hits, F4 against a real fall, GOG Galaxy closed; the game has no jump button; cheats can affect GOG achievements and leaderboards; money stays in the save | [View](trainers/40.Midnight-Fight-Express) |
| **41** | **[Meganoid](trainers/41.Meganoid)** | Java 17 / libGDX 1.13.1 (packr launcher; GOG build v2.2.3) | Second jar (`MeganoidTrainer.jar`) + wrapper main class (`drake.meganoid.Boot`) set in `app\Meganoid.json`; the game listener is swapped by reflection; no game file changed | In-Game Menu (`F9`), God Mode (`F1`), +100 Diamonds (`F2`), Unlimited Diamonds (`F3`), Unlimited Jump (`F4`), Unlimited Items (`F5`), 2x Move Speed (`F6`, player only), Show Hidden Items + Lights On (`F7`, the game has no map), Full Heal (`F8`), Log (`F12`); tried with real keys in a real game start; not tested: F1 against real enemies and hazards, firing the F5 weapons, F7 on a hidden item, F4 and F6 in the real folder (scratch copy only), GOG Galaxy closed, gamepad; cheated values stay in the run save; Steam achievements could unlock if Steam runs | [View](trainers/41.Meganoid) |
| **42** | **[Space Grunts](trainers/42.Space-Grunts)** | Java 8u262 / libGDX 1.12.1 (packr launcher; GOG build v1.7.5) | Second jar (`SpaceGruntsTrainer.jar`) + wrapper main class (`drake.spacegrunts.Boot`) set in `config.json`; the game listener is swapped by reflection; no game file changed | In-Game Menu (`F9`), God Mode (`F1`), Add Money (`F2`: +1 level-up point and +2 key cards, the game is turn-based with no money), Unlimited Ammo / Key Cards / Items (`F3`), Unlimited Jump (`F4`: unlimited teleporter and home beacon), Speed x2 (`F5`: monsters skip every second round), Show Whole Map (`F6`), Full Heal (`F8`), Log (`F12`); tried with real keys on a scratch copy and in the real folder; not tested: F1 against real monsters and hazards, F5 with monsters in view, F6 item markers, fullscreen, GOG Galaxy closed, gamepad; cheated values stay in the run save | [View](trainers/42.Space-Grunts) |
| **43** | **[Space Grunts 2](trainers/43.Space-Grunts-2)** | Java 8u262 / libGDX 1.11.0 (packr launcher; GOG build v2.0.1b) | Second jar (`SpaceGrunts2Trainer.jar`) + wrapper main class (`drake.spacegrunts2.Boot`) set in `config.json`; the game listener is swapped by reflection; no game file changed | In-Game Menu (`F9`), God Mode (`F1`), Add Money (`F2`: one level-up per press, the game is turn-based with no money), Unlimited Cards / Items / Keys (`F3`), Unlimited Jump (`F4`: Teleport and Beam Out cards that never run out), Speed x2 (`F5`: extra map step per monster round and extra card per fight round), Show Whole Level (`F6`), Full Heal (`F8`), Log (`F12`); tried with real keys on a scratch copy, real folder only install, hook and menu; not tested: god mode in long fights and against hazards, Teleport landing place, F5 with monsters in view, F6 item markers, fullscreen, other characters, GOG Galaxy closed, gamepad; F3 + F5 card cap at 6 per turn; cheated values stay in the run save; the game's own newsletter pop-up on quit is left alone | [View](trainers/43.Space-Grunts-2) |
| **44** | **[Treasure of Nadia](trainers/44.Treasure-of-Nadia)** | RPG Maker MV 1.6.1 / NW.js 0.29 (GOG build 25067903; 18+ adult game) | One plugin (`DrakeTrainer.js` + `DrakeTrainer.ini`) and one line in `www\js\plugins.js` (merge script shared with the Vietnamese pack); no game file replaced | In-Game Menu (`F1`), Add Money (`F6`, +10,000 per press), Unlimited Money (`F7`), Unlimited Items (`F8`, owned items kept at 99), Move Speed x2 (`F9`), Show Items on the Map (`F10`), No-clip (`F11`, stands in for God Mode and Unlimited Jump: the game has no health, fights or jumping), Menu Language EN/VI (`F12`); tried with real keys on a scratch copy; in the real folder it loaded, showed the menu and logged F1, F6, F10, F11, F12; not tested: full screen and stretch overlay position, gamepad, saving and loading with a feature on, long play, speed during events, every shop, other game versions; cheated money and item counts stay in the save | [View](trainers/44.Treasure-of-Nadia) |
| **45** | **[The Smurfs 2 - The Prisoner of the Green Stone](trainers/45.The-Smurfs-2-Green-Stone)** | Unreal Engine 4.27 (`UE427CustoSM2`, GOG build `1.03.01`) | UE4SS v4.0.0 Lua Mod (`dwmapi.dll`) + mid-right clickable UMG HUD; no game file modified | Mid-Right Panel (`F11` / `Insert`), God Mode (`F1`), +10,000 Green Crystals & +50 Flora (`F2`), Unlimited Crystals & Flora (`F3`), Unlimited Jump & Air Dash (`F4`), 1.5x/2x/3x Move Speed (`F5`), World Item ESP (`F6`, up to 24 nearest crystals/stones/portals), One-Hit Kill (`F7`), No Overheat & Max Signature (`F8`), Full Heal (`F9`), Kill Nearby Enemies (`F10`); verified live in `L_01_Forest_Master` via `dev.lua` instrumentation bridge (`F1`, `F2`, `F4`, `F5`, `F6`, `F8`, `F9`, `F11`); not tested live: `F7`/`F10` against spawned enemies, `F3` floor below 99,999, physical keyboard input on locked desktop; cheated currency writes into active save | [View](trainers/45.The-Smurfs-2-Green-Stone) |
| **46** | **[Spelunky HD](trainers/46.Spelunky)** | Native 32-bit game, Direct3D 9 (GOG build gog-9) | Native Proxy DLL (`dinput8.dll`) + MinHook (D3D9 `Present` / `Reset`) + Dear ImGui; adds only `dinput8.dll` and `SpelunkyTrainer.ini`; `Spelunky.exe` and `Data\` not edited; the installer accepts only the original exe and the Vietnamese-pack exe | In-Game Menu (`F9`), God Mode (`F1`: hearts locked at 20, no landing damage; a crush still kills), Add Money (`F2`, +10000 per press), Unlimited Jump (`F3`), Unlimited Money / Bombs / Ropes (`F4`), Run Speed x2 (`F5`), Item Radar (`F6`: gold bars only), Refill (`F7`), Menu Language VI/EN (`F11`); tried live on a scratch copy and in the real folder with the Vietnamese pack; not tested: god mode against enemies, spikes, pits, lava and explosions, radar beyond gold bars, Adventure levels (only Tutorial 1 played), Steam build, multiplayer; offline single player only | [View](trainers/46.Spelunky) |
| **47** | **[Duck Paradox](trainers/47.Duck-Paradox)** | Unity 2021.1.12f1 Mono x64 (GOG build 1.0.0.2) | BepInEx 5.4.23.3 + HarmonyX Plugin (`winhttp.dll`); zero vanilla binary or asset edits | In-Game Menu (`F11` / `Insert`, top-right y=200), God Mode (`F1`), +10k Survival Pts / +5 Lives / Fuel & TM (`F2`), Unlimited Fuel / Lives / Pts / Special Ammo (`F3`), Unlimited Jump & Air Dash (`F4`), Speed Cycle 2x/3x/1.5x (`F5`), Items & Secrets ESP (`F6`, hides `HideTilemap`), One-Hit Kill (`F7`: live verified on `BossHealth`; regular `Enemy` hook inspected only), Full Heal & Shield (`F8`), Charge Time Machine (`F9`), Kill All (`F10`), Menu Language EN/VI (`F12`); verified live alongside Vietnamese pack via `DP_SELFTEST_CMD` due to locked desktop; GOG offline single-player build only | [View](trainers/47.Duck-Paradox) |
| **48** | **[FRAMED Collection](trainers/48.FRAMED-Collection)** | Custom C++ (32-bit x86 MSVC 2013, SDL2 + OpenGL 3.0; GOG buildId `59864470185306663`) | Native Proxy DLL (`bin\version.dll`, all 17 Windows `VERSION.dll` exports forwarded) + MinHook + Dear ImGui (`#version 130`); zero vanilla file edits | In-Game Menu (`F11` hide/show, `F12` EN/VI with Segoe UI Vietnamese font), God Mode (`F1` A/B live verified in Scene 3), Unlock All Chapters (`F2`, 22 FRAMED 1 chapters & `highestUnlocked=9008`), Unlock All Panels (`F3`), Free Edit Anytime (`F4`, verified `rl=0, ia=1` in FRAMED 2 Scene 1), Speed Cycle `0.5x`–`4.0x` (`F5`), Panel Bounding ESP + Status Pill (`F6`), Instant Win (`F7`), Prev/Next Chapter (`F8`/`F9`), Native Fast-Forward (`F10`); verified live via `glReadPixels` (`1920x1080`) + `FRAMED_SELFTEST_CMD` alongside Vietnamese pack; GOG build only | [View](trainers/48.FRAMED-Collection) |
| **49** | **[Snake Core](trainers/49.Snake-Core)** | Java 17 / libGDX 1.14 | Java bytecode overlay via GOG classpath | God mode, +500 Plasma, unlimited Plasma, persistent pickups and shield, squad speed x2, pickup map, heal squad, bilingual menu | [View](trainers/49.Snake-Core) |
| **50** | **[Symphonia](trainers/50.Symphonia)** | Unity 2019.1.8 Mono x64 (GOG build `V1.0`) | BepInEx 5.4.23.3 + HarmonyX Plugin (`winhttp.dll`); zero vanilla binary or asset edits | In-Game Menu (`F11` / `Insert` top-right, `F12` EN/VI), God Mode / Anti-Hazard (`F1` A/B verified), +25 Music Fragments (`F2`), Unlimited Fragments >= 200 & Combo Freeze (`F3`), Unlimited Jump & Air Dash (`F4`), Move Speed `2x/3x/1.5x` (`F5`), Items & Secrets ESP + `FakeBloc` fade & room pill (`F6`), Collect Room Fragments (`F7`), 2D Free Fly / No-Clip (`F8`), Warp to Next Zone (`F9`), 0.5x Slow-Motion (`F10`); verified live alongside Vietnamese pack via `SYMPHONIA_SELFTEST_CMD` due to locked desktop; GOG `V1.0` offline single-player build only | [View](trainers/50.Symphonia) |
| **51** | **[Disco Elysium: The Final Cut](trainers/51.Disco-Elysium)** | Unity 2020.3.12f1 IL2CPP (macOS Universal `arm64` + `x86_64`, Metal) | Native Proxy Dylib (`GameAssembly.dylib` `LC_REEXPORT_DYLIB`) + atomic `mach_vm_remap`/HDE64 + Dear ImGui Metal | In-Game Menu (`F9` / `Insert` / `Cmd+Shift+M`, `F11` EN/VI), God Mode (`F1`), +100.00 Réal (`F2`), Unlimited Money & Healing Charges (`F3`), +5 Skill Points & +500 XP (`F4`), Move Speed x2 (`F5`, `1.0x`–`4.0x`), Always Pass Skill Checks (`F6`), Show All Items & Interactables + Native Highlights (`F7`), Full Heal & Finish Thoughts (`F8`), Diagnostics (`F12`); no jump exists in game (not faked); verified live on Apple Silicon alongside `DiscoElysium-Vietnamese-macOS-v1` | [View](trainers/51.Disco-Elysium) |
| **52** | **[Agent A: A Puzzle in Disguise](trainers/52.Agent-A)** | Unity 6000.3.26f1 IL2CPP (macOS Universal `arm64` + `x86_64`, Metal) | Native Proxy Dylib (`GameAssembly.dylib` `LC_REEXPORT_DYLIB`) + `AppDelegate.Update` MethodInfo dispatch + Dear ImGui Metal | In-Game Menu (`F9` / `Insert` / `Cmd+Shift+M`, `F11` VI/EN; `F10` reserved for VI Pack), Freeze Speedrun Timer (`F1`), Collect Room Items (`F2`), Give Room Keys & All 132 Items (`F3`), Solve Room Puzzles (`F4`), Game Speed `1.0x`–`3.0x` & Instant Transitions (`F5`), Show All Items/Puzzles/Portals/Hotspots ESP (`F6`), Open Doors & Skip Cutscene (`F7`), Unlock 31 Achievements/Missions & Chapter 1–5 Jump (`F8`), Diagnostics (`F12`); no HP, money, or jump in game (not faked); verified live on Apple Silicon alongside `AgentA-Vietnamese-macOS-v1` (CLI launch halts at `TitleLoginEpic`, so in-chapter mutations verified at IL2CPP metadata/method level) | [View](trainers/52.Agent-A) |
| **53** | **[Turmoil](trainers/53.Turmoil)** | Unity 2020.3.47f1 Mono (macOS Universal `arm64` + `x86_64`, Metal) | Native Proxy Dylib (`libmonobdwgc-2.0.dylib` `LC_REEXPORT_DYLIB`) + `mono_runtime_invoke` wrapper + Dear ImGui Metal | In-Game Menu (`F9` / `Insert` / `Cmd+Shift+M`, `F11` VI/EN; `F10` reserved for VI Pack), God Mode / No Spills / Zero Fines / Timer Freeze / No Overheat (`F1`), Add Money +$50k Level & Town (`F2`), Unlimited Money & $0 Shop & Unit Caps (`F3`), Unlock Town Upgrades, Artifacts & 51% Stocks (`F4`), Unit & Drill Speed `1.0x`–`4.0x` + Game Speed `1.0x`–`5.0x` (`F5`), Underground ESP & Hide Fog (`F6`), High Oil/Petrol Market Prices (`F7`), Uncover Fog & Max Unit Tiers (`F8`), Diagnostics (`F12`); no HP/jump in game (not faked); verified live on Apple Silicon alongside `Turmoil-Vietnamese-macOS-v1` (CLI exits ~1.85s at `EOSManager.Login()`, so Town/Level mutations verified at IL/Mono metadata/method level) | [View](trainers/53.Turmoil) |
| **54** | **[Dungeon Clawler](trainers/54.Dungeon-Clawler)** | Unity 6000.0.58f2 Mono x64 (Epic Games Store) | BepInEx 5.4.23.3 + HarmonyX Plugin (`winhttp.dll`); zero vanilla file edits | In-Game Menu (`F11` / `Insert`, `F12` VI/EN), God Mode (`F1`), +500 Gold (`F2`), Unlimited Drops (`F3`), Unlimited Money & Free Shop (`F4`), Move & Game Speed `2x/3x/1.5x` (`F5`), Items & Map Rooms ESP (`F6`), One-Hit Kill (`F7`), Super Magnet / Crit / Luck (`F8`), Full Heal + 50 Block (`F9`), Spawn +3 Upgraded Items (`F10`); coexists with `DungeonClawler-Vietnamese-v1` | [View](trainers/54.Dungeon-Clawler) |
| **55** | **[Beacon Pines](trainers/55.Beacon-Pines)** | Unity 2021.3.6f1 Mono x86 (Epic Games Store) | BepInEx 5.4.23.3 x86 + HarmonyX Plugin (`winhttp.dll`, native uGUI overlay); zero vanilla file edits | In-Game uGUI Menu (`F11` / `Insert`, `F12` VI/EN), God Mode / Hazard Shield (`F1`), Unlock All 32 Charms (`F2`), Unlimited Jump (`F3`), Infinite Charms & Unlock All Choices (`F4`), Move Speed `2x/3x/1.5x` (`F5`), Show All Items / Triggers / Exits / Hazards ESP (`F6`), Instant Fishing (`F7`), Camera Zoom Out (`F8`), Unlock & Open Chronicle (`F9`), Fast Dialogue 10x (`F10`), plus Day/Night, Quick Save, Finish To-Dos & Text; coexists with `BeaconPines-Vietnamese-v1` | [View](trainers/55.Beacon-Pines) |

---

## Preserved Vietnamese Localization Packs

In addition to trainers, this repository preserves 41 complete Vietnamese language packs developed alongside the reverse-engineering toolchain (+ macOS ports):

| Game | Version | Method | Directory |
| :--- | :---: | :--- | :--- |
| **20XX** | v1.0.0 | Italian Language Column Replaced in `data\*.bin` (1,894 cells) + 47 Font Atlases Extended with 100 Vietnamese Glyphs (hash-checked install and uninstall) | [translations/20XX-Vietnamese-v1](translations/20XX-Vietnamese-v1) |
| **Afterimage** | v3.1.0 | UE4SS RichTextBlock Hook & Runtime Dict | [translations/Afterimage-Vietnamese-v3.1](translations/Afterimage-Vietnamese-v3.1) |
| **Agent A: A Puzzle in Disguise** | v1.0.0 | macOS Universal (`arm64` + `x86_64`) `UnityPlayer.dylib` Proxy (`9/9` IL2CPP hooks, `Portuguese (Brazil)` slot replaced with `Tiếng Việt`, **100% Full-Game `1,932` unique / `2,462` slots** in `strings_vi.tsv`, ~`1ms` load; `Onyx`/`ONYX`/`AZESUT` preserved verbatim; `Roboto-Regular`/`Roboto-Bold` `134/134` glyph swap + `AmericanTypewriter` preserved; `F10` / `Cmd+Shift+V` EN↔VI toggle; coexists with trainer) | [translations/AgentA-Vietnamese-v1](translations/AgentA-Vietnamese-v1) |
| **Astral Ascent** | v1.0.0 | Localisation Dictionary Replacement (13,808 entries, game 2.7.6) | [translations/AstralAscent-Vietnamese-v1](translations/AstralAscent-Vietnamese-v1) |
| **Bō: Path of the Teal Lotus** | v1.0.0 | BepInEx Text Mesh Pro (TMP) Font Injection | [translations/Bo-Vietnamese-v1](translations/Bo-Vietnamese-v1) |
| **Crashlands** | v1.0.0 | Chinese (zh-CN) Slot Replaced with Vietnamese in 5 Data `.json` Files (about 8,830 text units; hash-checked install and uninstall; machine-assisted text) | [translations/Crashlands-Vietnamese-v1](translations/Crashlands-Vietnamese-v1) |
| **Cris Tales** | v1.0.0 | BepInEx 5 Plugin (`ArticyLocalizationManager` overlay + `SubtitlesController`, 13,000 strings + 5 SRTs, 4x Noto Sans SDF fonts, `F10` toggle) | [translations/CrisTales-Vietnamese-v1](translations/CrisTales-Vietnamese-v1) |
| **Dead Cells** | v1.0.0 | PAK Asset Injection & HashLink String Hook | [translations/DeadCells-Vietnamese-v1](translations/DeadCells-Vietnamese-v1) |
| **Death's Gambit: Afterlife** | v1.0.0 | New Language Column in the Game's Own Table + Noto Serif Font (`xdelta3` patch) | [translations/DeathsGambit-Vietnamese-v1](translations/DeathsGambit-Vietnamese-v1) |
| **Disco Elysium: The Final Cut** | v1.3.0 | macOS Universal (`arm64` + `x86_64`) `UnityPlayer.dylib` Proxy (`23/23` hooks: `I2.Loc` + `LanguageListProvider` + `CollageLocalization` + `ConversationLogger`, `TIẾNG VIỆT` added directly to Options -> Settings -> Language at index `13`) + **100% Full-Game Vietnamese (`79,558` built-in entries / ~1.13M words across `ui_vi.tsv` + `dialogue_vi.tsv`: all UI, menus, 24 skills, items, thoughts, tasks, Collage Mode, and all 1,501 story conversations/alternates/tooltips, ~80ms load)** + 6 Weight-Matched HideFlags-Hardened Pre-Warmed `2048x2048` SIL OFL 1.1 `Barlow Semi Condensed` & `Spectral` TMP SDF Fonts (`134/134` diacritics via `m_CharacterLookupDictionary`) + `Coffee.UISoftMask` Live Resolution Fix + Custom `.po`/`.tsv` Override Loader (`F10` / `Cmd+Shift+V`; verified live in New Game dialogue on Apple Silicon `arm64`) | [translations/DiscoElysium-Vietnamese-v1](translations/DiscoElysium-Vietnamese-v1) |
| **Down in Bermuda** | v1.0.0 | `winmm.dll` Proxy (Windows) / `UnityPlayer.dylib` Proxy (macOS Universal) + il2cpp API (`Français (Canada)` Replaced with **Tiếng Việt**, 400 texts, NotoSansCJK; coexists with trainer) | [translations/DownInBermuda-Vietnamese-v1](translations/DownInBermuda-Vietnamese-v1) |
| **Duck Paradox** | v1.0.0 | BepInEx 5 Plugin (`TIẾNG VIỆT` added as 11th language at index `10`, 315/315 `LanguageDictionary` keys + runtime `Be Vietnam Pro Bold` SDF font, 527 glyphs, SIL OFL 1.1; auto-selected on first run; resets `PlayerPrefs` `Lang >= 10` on uninstall; shares BepInEx core with trainer; verified live on Menu, Options, Hub, World 1, Survival, and Boss; machine-assisted) | [translations/DuckParadox-Vietnamese-v1](translations/DuckParadox-Vietnamese-v1) |
| **Dungeon Clawler** | v1.0.0 | BepInEx 5 Plugin (`Tiếng Việt` / `vi` added at runtime to I2 Localization, **1,437 / 1,437 terms — 100%**, 0 placeholder/tag mismatches) + dynamic SDFAA `Noto Sans Regular & Bold` fallback fonts; zero original files modified; shares BepInEx core with trainer | [translations/DungeonClawler-Vietnamese-v1](translations/DungeonClawler-Vietnamese-v1) |
| **Beacon Pines** | v1.0.0 | BepInEx 5 x86 Plugin (**7,103 / 7,103 unique story lines + 33 Charms + 77 UI terms — 100%**, 0 tag/variable/slot errors) + dynamic SDFAA fallbacks from built-in `OpenSans-Regular`, `OpenSans-Bold`, and `Merriweather-Regular` (0/74 missing VI diacritics); zero original files modified; shares BepInEx core with trainer | [translations/BeaconPines-Vietnamese-v1](translations/BeaconPines-Vietnamese-v1) |
| **Enter the Gungeon** | v1.0.0 | BepInEx 5 Plugin (`TIẾNG VIỆT` as 12th language, 5,920 texts + bitmap Noto Sans font; shares the BepInEx core with the trainer) | [translations/EnterTheGungeon-Vietnamese-v1](translations/EnterTheGungeon-Vietnamese-v1) |
| **FRAMED Collection** | v1.0.0 | Native `assets\mod\` Engine Override (36 PNG UI textures rendered with Be Vietnam Pro Bold OFL via `Win32File::ResolveFilePath` priority lookup; zero EXE/archive edits; live verified on Collection Launcher, Settings, Chapter Select, and FRAMED 1 & 2 gameplay alongside trainer; `settings\controls_pc.png` verified via offline `controls_preview.png` and staged in payload) | [translations/FramedCollection-Vietnamese-v1](translations/FramedCollection-Vietnamese-v1) |
| **Snake Core** | v1.0.0 | Vietnamese game UI bundle, selected hardcoded labels, and Noto Sans glyphs included with the trainer | [translations/SnakeCore-Vietnamese-v1](translations/SnakeCore-Vietnamese-v1) |
| **Symphonia** | v1.0.0 | BepInEx 5 Plugin (`Tiếng Việt` added as 3rd language slot `2` in Settings -> Language, 52/52 `LocalizationData` keys, 5 `PlaceIndicationData` zones, 5 noble ranks, On/Off labels + runtime dynamic `Palatino Linotype` serif font replacing `BASKVILL` + `1920x1080` `UI_ControlsVI_XBox.png`; auto-selected on first launch; resets `PlayerPrefs` `Language >= 2` on uninstall; shares BepInEx core with trainer; verified live on Main Menu, Settings, Controls, Credits, Pause, Collectible Screen (`153 / 200`); `PlaceIndication` & late scroll hooked cleanly; logo & `UI_CreditNames` score art stay original; machine-assisted) | [translations/Symphonia-Vietnamese-v1](translations/Symphonia-Vietnamese-v1) |
| **Ghost Song** | v1.0.0 | Unity TextMeshPro Sub-Mesh Font Fallback | [translations/GhostSong-Vietnamese-v1](translations/GhostSong-Vietnamese-v1) |
| **Guacamelee! 2** | v1.0.0 | 10th Language Entry **Tiếng Việt** (Exe Patch + `misc.dat` Language Column + Font Glyphs; hash-checked install and uninstall; about 3,190 texts; machine-assisted; **not seen in the game**) | [translations/Guacamelee2-Vietnamese-v1](translations/Guacamelee2-Vietnamese-v1) |
| **Guacamelee! STCE** | v1.0.0 | Bitmap Font Atlas Replacement & String Dict | [translations/Guacamelee-STCE-Vietnamese-v1](translations/Guacamelee-STCE-Vietnamese-v1) |
| **Knightica** | v1.0.0 | BepInEx 5 Plugin (`LocalesProvider` + `ITableProvider` + Noto Sans SDF, 1,816 strings) | [translations/Knightica-Vietnamese-v1](translations/Knightica-Vietnamese-v1) |
| **Mark of the Deep** | v1.0.0 | Override Pak (`pakchunk99-Windows_P.pak`) Replacing the `en` Locres (3,221 strings) + Cardo Font Extended with 64 Vietnamese Letters | [translations/MarkOfTheDeep-Vietnamese-v1](translations/MarkOfTheDeep-Vietnamese-v1) |
| **Moonlighter** | v1.0.0 | BepInEx 5 Plugin (`Tiếng Việt` as the 14th language, about 3,370 texts, the game's own Fairfax font; no game file changed; shares the BepInEx core with the trainer; seen on the language list, main menu, intro, options, HUD and inventory; machine-assisted, not read by a native speaker) | [translations/Moonlighter-Vietnamese-v1](translations/Moonlighter-Vietnamese-v1) |
| **Berserk Boy** | v1.0.0 | Simplified Chinese Slot Replaced with Vietnamese (`data.win` xdelta for font tables, `loc_all.csv`, 2 font textures; about 1,450 texts; 15 fonts re-baked with Noto Sans, Saira Semi Condensed and Chakra Petch; exe untouched; Uninstall brings Chinese back; seen on the language screen, menus, options, intro and pause menu; not seen: level select, shop, bosses, credits; machine-assisted, not read by a native speaker) | [translations/BerserkBoy-Vietnamese-v1](translations/BerserkBoy-Vietnamese-v1) |
| **Midnight Fight Express** | v1.0.0 | Extra Language (`Tiếng Việt` as the 10th language after Portuguese (Brazil); `winmm.dll` proxy with MinHook on LocalizationManager, 3,189 strings, English fallback; no game file changed, no language removed; GOG build 1.021; main menu, language list and settings seen in the real game, more scenes in a scratch copy; not seen: combat HUD, skills, level summary, credits; switch to English before uninstalling; machine-assisted, not read by a native speaker) | [translations/MidnightFightExpress-Vietnamese-v1](translations/MidnightFightExpress-Vietnamese-v1) |
| **Meganoid** | v1.0.0 | Extra Language (Vietnamese shown once installed, no language menu; `MeganoidVI.jar` at the front of `classPath` shadows the game's `GUI` text class; 67 Vietnamese capitals added to the game font sheet; 372 strings + 14 wildcard rules, English fallback; `F11` switches Vietnamese / English; GOG build v2.2.3; title, options, settings, credits start, dialogue, item pages and game over seen; not seen: shops, hack station, intermissions, gamepad setup, high scores, load game; text in images stays English; machine-assisted, not read by a native speaker) | [translations/Meganoid-Vietnamese-v1](translations/Meganoid-Vietnamese-v1) |
| **Space Grunts** | v1.0.0 | Extra Language (Vietnamese shown once installed, no language menu; `SpaceGruntsVI.jar` at the front of `classPath` shadows the game's `GUI` text class; 67 Vietnamese capitals added to the game font sheet; about 530 strings + 28 wildcard rules, English fallback; `F11` switches Vietnamese / English; GOG build v1.7.5; menus, options, keyboard setup, character select, dialogue, tutorial box, inventory, map, pause and data menus seen; not seen: monster datacard pages, log entries, trade, CPU screen, item pop-ups, death screen, leaderboards; text in images stays English; machine-assisted, not read by a native speaker) | [translations/SpaceGrunts-Vietnamese-v1](translations/SpaceGrunts-Vietnamese-v1) |
| **Space Grunts 2** | v1.0.0 | Extra Language (Vietnamese shown once installed, no language menu; `SpaceGrunts2VI.jar` at the front of `classPath` shadows the game's `GUI` and `Local` classes; the four TrueType fonts replaced by Tiny5 (SIL OFL 1.1, licence kept in the pack); 444 bundle entries + 199 hard-coded texts, 9 rules and 42 fragments, English fallback; `F11` switches Vietnamese / English; GOG build v2.0.1b; menus, character select, tutorials, HUD, pause menu with cards, a card battle, statistics, codex menu, options and keyboard setup seen; not seen: game over, leaderboards, daily run, Alien Research and Entities pages, audio page, F11 inside a level; text in images stays English; machine-assisted, not read by a native speaker) | [translations/SpaceGrunts2-Vietnamese-v1](translations/SpaceGrunts2-Vietnamese-v1) |
| **Treasure of Nadia** | v1.0.0 | Extra Language (plugin `DrakeVI.js` + text table swap English for Vietnamese at run time; no game data file edited, saves unaffected; GameFont pointed to the shipped M+ font, original kept as `.orig`; menus, options, system terms, items, places, hints, choices and message boxes: 8,025 English words in 1,332 lines; story talk stays English in this pack; title menu, options screen and first Yes/No question seen in the real folder; not seen: phone, hints, item screens, shops, crafting, map, credits, saving and loading; machine-assisted, not proofread by a person) | [translations/Nadia-Vietnamese-v1](translations/Nadia-Vietnamese-v1) |
| **Turmoil** | v1.0.0 | macOS Universal (`arm64` + `x86_64`) `UnityPlayer.dylib` Proxy (hooks `mono_runtime_invoke` inside `libmonobdwgc-2.0.dylib.orig`, adds native 16th **`Tiếng Việt`** button into `LanguageSettingsMenu.AllLanguages` 4×4 grid + **100% Full-Game `2,011` entries / `17,614+` words** in `strings_vi.tsv` covering Base Game, *The Heat Is On*, *Deeper Underground*, Multiplayer, Weekly Challenges & 3 hardcoded UI strings, ~`1ms` load; `Spectral-Regular`/`Spectral-Bold` `2048×2048` `SDFAA` dynamic `TMP_FontAsset` with `134/134` VI glyphs + legacy `UI.Text` swap; `PlayerPrefs('TurmoilVI.Enabled')` safe persistence; `F10` / `Cmd+Shift+V` live toggle; coexists with trainer) | [translations/Turmoil-Vietnamese-v1](translations/Turmoil-Vietnamese-v1) |
| **The Smurfs 2 - The Prisoner of the Green Stone** | v1.0.0 | Standalone Override Pak (`pakchunk99-WindowsNoEditor_P.pak`, no UE4SS) Replacing `en` Locres (`2,764` entries / `2,397` unique strings) + Be Vietnam Pro Bold Font (SIL OFL 1.1, 527 glyphs, raw offset-0 `.ufont`); keep Options -> Ngôn Ngữ on `Mặc Định` (Default); seen live: start prompt, main menu, save slots, settings/language, loading card, and 3D quest/dialogue UI in `L_01_Forest_Master`; static Blueprint labels `Options` and `Return` stay English; shops, Codex and late chapters checked by script parity (`0` errors) only | [translations/Smurfs2-Vietnamese-v1](translations/Smurfs2-Vietnamese-v1) |
| **Spelunky HD** | v1.0.0 | Extra Language (Vietnamese replaces the Italian slot, third flag in Settings > Language is a red flag with a yellow star; `Spelunky.exe` patched in 48 bytes so only the Italian / Vietnamese file is read as UTF-8, original kept as `.VANILLA`; 1,259 keys, 1,233 translated and 26 shopkeeper names kept; 102 new glyphs added to the three bitmap fonts; `alltex.wad` append-only; GOG build gog-9 only; title, main menu, help, Settings, character select, pickup text, journal pages and tutorial title seen, plus one real-folder start; not seen: pause menu, shops, death screen, later journal pages, the other 5 worlds, multiplayer screens; text in images stays English; machine-assisted, not read by a native speaker) | [translations/Spelunky-Vietnamese-v1](translations/Spelunky-Vietnamese-v1) |
| **Neon Abyss** | v1.0.0 | BepInEx 5 Plugin (I2 language `vi` added at run time + run-time TMP font from LiberationSans, 2,631 terms; shares the BepInEx core with the trainer) | [translations/NeonAbyss-Vietnamese-v1](translations/NeonAbyss-Vietnamese-v1) |
| **Next Up Hero** | v1.0.0 | BepInEx 5 Plugin (I2 language `Vietnamese` added at run time as the 12th language, 1,436 terms) + Exo 2 font for UI.Text and pre-baked TextMeshPro atlases (hash-checked install and uninstall; shares the BepInEx core with the trainer) | [translations/NextUpHero-Vietnamese-v1](translations/NextUpHero-Vietnamese-v1) |
| **9 Years of Shadows** | v1.0.0 | BepInEx Font Injector & UI String Table | [translations/NineYearsOfShadows-Vietnamese-v1](translations/NineYearsOfShadows-Vietnamese-v1) |
| **Rogue Legacy** | v1.0.0 | `RLModLoader` AppDomainManager + 4x Runtime Noto Sans `SpriteFont` Builders (1,619 strings) | [translations/RogueLegacy-Vietnamese-v1](translations/RogueLegacy-Vietnamese-v1) |
| **Voidwrought** | v1.0.0 | BepInEx Unity Localization Interceptor | [translations/Voidwrought-Vietnamese-v1](translations/Voidwrought-Vietnamese-v1) |
| **Wizard of Legend** | v1.0.0 | BepInEx 5 Plugin (Harmony) Language Entry | [translations/WizardOfLegend-Vietnamese-v1](translations/WizardOfLegend-Vietnamese-v1) |
| **Wonder Boy: The Dragon's Trap** | v1.0.0 | Language Overlay Slot Swap (`lang_04_sv.csv`, 514 Strings) + 2 Dragon Viet Sans Fonts (Josefin Sans, OFL) | [translations/WonderBoyDT-Vietnamese-v1](translations/WonderBoyDT-Vietnamese-v1) |
| **ScourgeBringer** | v1.0.0 | Italian Slot Replaced with Vietnamese (`Content\Localizations\IT`, 1,268 entries; shown as **Tiếng Việt**; fixed 4-file patch: catalog + 23 pixel-font labels strictly fitted to vanilla rects in `common_2.xnb` + 9 controls-diagram labels in `common_3.xnb` with pixel `BẮN` + 11 F1 feedback-overlay labels in `feedback.xnb`; byte-exact uninstall via `*.VANILLA`; portable Windows PowerShell installer; TDD-verified offline: 51/51 pack checks + 11/11 installer checks; awaiting fresh live capture after pixel-font fix because direct launch opens an Epic OAuth permission prompt behind the purple spinner; machine-assisted, not proofread by a native speaker) | [translations/ScourgeBringer-Vietnamese-v1](translations/ScourgeBringer-Vietnamese-v1) |

---

## Quickstart & Installation

### Option 1: Using Pre-Built Standalone Packages (Recommended)
1. Download the pre-built `.zip` for your game from the **[packages/](packages/)** folder or from [GitHub Releases](https://github.com/drak905/Drake-Trainer/releases).
2. Extract the archive anywhere on your PC.
3. Double-click `Install.bat` (or right-click `install.ps1` → **Run with PowerShell**).
4. Launch your game and enjoy!

### Option 2: Clone the Repository
```bash
git clone https://github.com/drak905/Drake-Trainer.git
cd Drake-Trainer/trainers/14.Shogun-Showdown
./Install.bat
```

> **Game on another drive?** The Astral Ascent, Death's Gambit, Guacamelee! STCE and Wizard of Legend installers (trainers and Vietnamese packs) look in the Epic manifest first and then in `EpicGames\<game>` on every drive, so a game moved to `F:\EpicGames` is found without extra steps. Use `-GameDir` / `-GamePath` for any other place.

### To Uninstall
Double-click `Uninstall.bat` in the trainer folder. The script automatically removes the injection loader and restores the original vanilla backup (`.VANILLA`).

---

## Repository Structure

```text
Drake-Trainer/
├── README.md                          # Master documentation and game matrix (this file)
├── .gitignore                         # Build and OS artifact exclusions
├── docs/
│   └── REVERSE_ENGINEERING_NOTES.md   # Detailed technical reversing write-ups per engine
├── packages/                          # Ready-to-use standalone ZIP archives (84 packages)
├── trainers/                          # Organized trainer projects (50 games)
│   ├── 01.Afterimage/
│   ├── 02.Astral-Ascent/
│   ├── 03.Bo-Path-of-the-Teal-Lotus/
│   ├── 04.Creature-in-the-Well/
│   ├── 05.Dead-Cells/
│   ├── 06.Deaths-Gambit-Afterlife/
│   ├── 07.Ghost-Song/
│   ├── 08.Guacamelee-STCE/
│   ├── 09.Gunslugs/
│   ├── 10.Gunslugs-2/
│   ├── 11.Gunslugs-3-Rogue-Tactics/
│   ├── 12.Nine-Years-of-Shadows/
│   ├── 13.Ogu-and-the-Secret-Forest/
│   ├── 14.Shogun-Showdown/
│   ├── 15.Voidwrought/
│   ├── 16.Wizard-of-Legend/
│   ├── 17.Eastern-Exorcist/
│   ├── 18.Figment/
│   ├── 19.Figment-2-Creed-Valley/
│   ├── 20.Jotun-Valhalla-Edition/
│   ├── 21.Redacted/
│   ├── 22.River-City-Girls/
│   ├── 23.ScourgeBringer/
│   ├── 24.Sol-Cesto/
│   ├── 25.SpeedBrawl/
│   ├── 26.Knightica/
│   ├── 27.Mark-of-the-Deep/
│   ├── 28.Rogue-Legacy/
│   ├── 29.Wonder-Boy-The-Dragons-Trap/
│   ├── 30.Neon-Abyss/
│   ├── 31.Cris-Tales/
│   ├── 32.Enter-the-Gungeon/
│   ├── 33.20XX/
│   ├── 34.Next-Up-Hero/
│   ├── 35.Crashlands/
│   ├── 36.Guacamelee-2/
│   ├── 37.Down-in-Bermuda/
│   ├── 38.Moonlighter/
│   ├── 39.Berserk-Boy/
│   ├── 40.Midnight-Fight-Express/
│   ├── 41.Meganoid/
│   ├── 42.Space-Grunts/
│   ├── 43.Space-Grunts-2/
│   ├── 44.Treasure-of-Nadia/
│   ├── 45.The-Smurfs-2-Green-Stone/
│   ├── 46.Spelunky/
│   ├── 47.Duck-Paradox/
│   ├── 48.FRAMED-Collection/
│   ├── 49.Snake-Core/
│   └── 50.Symphonia/
├── tools/                             # Reversing bridges and automation
│   └── vision-trainer/                # Vision-based trainer and Cheat Engine MCP bridge
└── translations/                      # Preserved Vietnamese localization packs (35 games)
    ├── 20XX-Vietnamese-v1/
    ├── Afterimage-Vietnamese-v3.1/
    ├── AstralAscent-Vietnamese-v1/
    ├── BerserkBoy-Vietnamese-v1/
    ├── Bo-Vietnamese-v1/
    ├── Crashlands-Vietnamese-v1/
    ├── CrisTales-Vietnamese-v1/
    ├── DeadCells-Vietnamese-v1/
    ├── DeathsGambit-Vietnamese-v1/
    ├── DownInBermuda-Vietnamese-v1/
    ├── DuckParadox-Vietnamese-v1/
    ├── EnterTheGungeon-Vietnamese-v1/
    ├── FramedCollection-Vietnamese-v1/
    ├── SnakeCore-Vietnamese-v1/
    ├── GhostSong-Vietnamese-v1/
    ├── Guacamelee-STCE-Vietnamese-v1/
    ├── Guacamelee2-Vietnamese-v1/
    ├── Knightica-Vietnamese-v1/
    ├── MarkOfTheDeep-Vietnamese-v1/
    ├── Meganoid-Vietnamese-v1/
    ├── MidnightFightExpress-Vietnamese-v1/
    ├── Moonlighter-Vietnamese-v1/
    ├── Nadia-Vietnamese-v1/
    ├── NeonAbyss-Vietnamese-v1/
    ├── NextUpHero-Vietnamese-v1/
    ├── NineYearsOfShadows-Vietnamese-v1/
    ├── RogueLegacy-Vietnamese-v1/
    ├── Smurfs2-Vietnamese-v1/
    ├── SpaceGrunts-Vietnamese-v1/
    ├── SpaceGrunts2-Vietnamese-v1/
    ├── Spelunky-Vietnamese-v1/
    ├── Symphonia-Vietnamese-v1/
    ├── Voidwrought-Vietnamese-v1/
    ├── WizardOfLegend-Vietnamese-v1/
    └── WonderBoyDT-Vietnamese-v1/
```

---

## Technical Documentation

For in-depth explanations of how each engine was analyzed, decompiled, and patched:
👉 Read **[docs/REVERSE_ENGINEERING_NOTES.md](docs/REVERSE_ENGINEERING_NOTES.md)**.

---

## License

Copyright (C) 2026 drak905

The reverse-engineering frameworks, custom proxy DLLs, Harmony plugins, and loader scripts in this repository are published under the **GNU Affero General Public License v3.0 (AGPL-3.0)**. The full text is in [LICENSE](LICENSE).

**Why AGPL-3.0.** Using the AGPL-3.0 license as a shield against commercial competitors. Instead of a fully permissive license (MIT or Apache 2.0), this project uses AGPL-3.0.

**Protection mechanism.** AGPL-3.0 requires any third party who modifies the source code and provides it as a service over a network (e.g. a SaaS web platform, a translation API, or a commercial application) to make the entire source code of their system publicly available. This keeps the software free for individuals and research groups, while preventing commercial competitors from freeloading on the core R&D engine to offer closed-source competing services.

**Third-party components keep their own licenses.** Bundled components such as Dear ImGui (MIT), MinHook (BSD-2-Clause), BepInEx (LGPL-2.1), HarmonyX / MonoMod (MIT), UE4SS (MIT), xdelta3 (Apache-2.0) and fonts (OFL) are not relicensed. Their license files and notices stay in the packages and folders that contain them.

### Giấy phép (Tiếng Việt)

Bản quyền (C) 2026 drak905

Các framework dịch ngược, DLL proxy tùy chỉnh, plugin Harmony và script loader trong kho mã này được phát hành theo **GNU Affero General Public License v3.0 (AGPL-3.0)**. Toàn văn nằm trong [LICENSE](LICENSE).

**Vì sao chọn AGPL-3.0.** Dùng giấy phép AGPL-3.0 như một tấm khiên chống lại các đối thủ thương mại. Thay vì một giấy phép hoàn toàn cho phép (MIT hoặc Apache 2.0), dự án này dùng AGPL-3.0.

**Cơ chế bảo vệ.** AGPL-3.0 yêu cầu bất kỳ bên thứ ba nào sửa đổi mã nguồn và cung cấp nó như một dịch vụ qua mạng (ví dụ nền tảng web SaaS, API dịch thuật hoặc ứng dụng thương mại) phải công khai toàn bộ mã nguồn của hệ thống của họ. Nhờ vậy phần mềm vẫn miễn phí cho cá nhân và nhóm nghiên cứu, đồng thời ngăn các đối thủ thương mại hưởng lợi miễn phí từ phần lõi R&D để cung cấp các dịch vụ cạnh tranh mã nguồn đóng.

**Thành phần của bên thứ ba giữ nguyên giấy phép riêng.** Các thành phần đi kèm như Dear ImGui (MIT), MinHook (BSD-2-Clause), BepInEx (LGPL-2.1), HarmonyX / MonoMod (MIT), UE4SS (MIT), xdelta3 (Apache-2.0) và phông chữ (OFL) không bị đổi giấy phép. Tệp giấy phép và thông báo của chúng vẫn nằm trong các gói và thư mục chứa chúng.

## Disclaimer

- These trainers are developed strictly for **offline, single-player gaming, modding accessibility, and reverse-engineering research**.
- All game trademarks, copyrights, and assets belong to their respective developers and publishers.
