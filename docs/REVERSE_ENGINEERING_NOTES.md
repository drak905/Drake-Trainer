# Reverse Engineering & Trainer Architecture Notes

Comprehensive documentation of reverse engineering techniques, injection patterns, and runtime architectures implemented across all trainers in the **Drake Trainer** suite.

---

## 1. Engine & Injection Architecture Matrix

| Engine / Runtime | Games | Injection Route | Key Tools Used |
| :--- | :--- | :--- | :--- |
| **Unity Mono** | Shogun Showdown, Bō: Path of the Teal Lotus, 9 Years of Shadows, Ogu & the Secret Forest, Voidwrought, Knightica, Neon Abyss, Cris Tales, Enter the Gungeon, Next Up Hero, Moonlighter, Duck Paradox | **BepInEx 5.4.23 + HarmonyX** (`winhttp.dll` Doorstop) | ILSpy, dnSpy, MonoMod, HarmonyX, C# |
| **Unity Mono (Reflection & Keepers)** | Eastern Exorcist, Figment, Figment 2: Creed Valley, Jotun: Valhalla Edition, River City Girls | **Mono Metadata Reflection & Singleton Roots** | Cheat Engine Lua, Mono Data Collector |
| **Unity 6 IL2CPP (DX11)** | Down in Bermuda | **Native Proxy DLLs** (`version.dll` trainer, `winmm.dll` Vietnamese) + **MinHook** + il2cpp C API by name + Dear ImGui (D3D11) | zig cc, MinHook, Dear ImGui, UnityPy |
| **Unity 2020.3 IL2CPP (D3D11)** | Midnight Fight Express | **Native Proxy DLLs** (`version.dll` trainer, `winmm.dll` Vietnamese) + **MinHook** + il2cpp C API by name + Dear ImGui (D3D11) | zig cc, MinHook, Dear ImGui |
| **Unity IL2CPP (DX11)** | Ghost Song | **Native Proxy DLL** (`version.dll`) + **MinHook** + **Dear ImGui (DX11)** | Ghidra, Il2CppDumper, MinHook, DirectX 11 SDK |
| **Unreal Engine 4 / 4.27** | Afterimage, The Smurfs 2: The Prisoner of the Green Stone | **UE4SS Mod Loader** (`dwmapi.dll`) + Custom Lua mod | UE4SS, Lua, Unreal Engine 4 Reflection |
| **Unreal Engine 5** | Mark of the Deep | **UE4SS v4.0.0 Mod Loader** (`dwmapi.dll`) + Custom Lua mod; Vietnamese via override pak | UE4SS, Lua, repak, Unreal Engine 5 Reflection |
| **Unreal Engine 4 (Native x64)** | Creature in the Well, [REDACTED] | **Native Proxy DLL / Guarded VTable Hook** | Ghidra, Capstone, PDB symbol dump, Cheat Engine |
| **Chowdren (Construct-to-C++)** | Astral Ascent | **Native Proxy DLL** (`winmm.dll`) + Function cave hooks | Ghidra MCP, Cheat Engine, C |
| **GameMaker Studio 2 (VM)** | Death's Gambit: Afterlife | **UTMT Bytecode Hook** + **xdelta3** binary delta patch | UndertaleModTool (UTMT CLI), CSX scripts, xdelta3 |
| **HashLink / Heaps** | Dead Cells | **Bytecode Modifier** (HL bytecode structure patcher) | Custom Python bytecode parser & assembler |
| **Java 8 / LWJGL (Packr)** | Gunslugs 1, Gunslugs 2, Gunslugs 3: Rogue Tactics | **URLClassLoader Prepend** (`config.json` classpath override) | CFR decompiler, javac / JDK 8/21, Packr internals |
| **Java 17 / libGDX (Packr)** | Meganoid | **Second jar + wrapper main class** (`app\Meganoid.json` `classPath` and `mainClass`); Vietnamese pack: **`GUI` class shadow** (jar at the front of `classPath`) | javac, CFR decompiler, Python (font sheet, jar build) |
| **Java 8 / libGDX (Packr)** | Space Grunts | **Second jar + wrapper main class** (`config.json` `classPath` and `mainClass`); Vietnamese pack: **`GUI` class shadow** (jar at the front of `classPath`) | javac `--release 8`, CFR decompiler, Python (font sheet, jar build) |
| **Java 8 / libGDX (Packr)** | Space Grunts 2 | **Second jar + wrapper main class** (`config.json` `classPath` and `mainClass`); Vietnamese pack: **`GUI` and `Local` class shadow** and four replaced TrueType fonts (jar at the front of `classPath`) | javac `--release 8`, CFR decompiler, Python (translation tables, font cutting, jar build) |
| **RPG Maker MV / NW.js** | Treasure of Nadia | **Plugin entry in `www\js\plugins.js`** (one shared merge script for both packs); Vietnamese pack: run-time text replace in the plugin, game font pointed to a shipped font | PowerShell (installers, merge), JavaScript (ES2015) |
| **Native 32-bit (Direct3D 9)** | Spelunky HD | **Native Proxy DLL** (`dinput8.dll`) + **MinHook** + **Dear ImGui (D3D9)**; Vietnamese: **exe patch** (48 bytes, UTF-8 file open) + new bitmap-font glyphs + append-only `alltex.wad` | Python (pefile, capstone, Pillow), MinHook, Dear ImGui |
| **Native AOT (64-bit)** | ScourgeBringer | **Static Module-Anchored Pointer Path** | Module Base Offset + Hardware Data Breakpoint |
| **Construct 3 / WebView2** | Sol Cesto | **Chrome DevTools Protocol (CDP)** WebSocket Injector | Python websockets / CDP client, Web Worker hook |
| **Unity Mono (Direct IL)** | Wizard of Legend | **Mono.Cecil IL Injector** (`GameController.Update` hook) | Mono.Cecil 0.11.5, ILSpy, PowerShell |
| **.NET Framework 4.0 x86 (FNA)** | Rogue Legacy | **`.NET AppDomainManager` (`RogueLegacy.exe.config`) + HarmonyX** | ILSpy, HarmonyX (`net20`), GDI+ `SpriteFont` rasterizer |
| **Custom C++ Engine (32-bit, D3D9)** | 20XX | **Native Proxy DLL** (`dinput8.dll`) + **MinHook** on D3D9 `Present` / `Reset` + Dear ImGui; reads and writes the player object in memory; Vietnamese replaces the Italian column in the game's own `.bin` tables | zig c++, MinHook, Dear ImGui, Frida |
| **DrinkBox native C++ engine (x64, Direct3D 11)** | Guacamelee! 2 | **Native Proxy DLL** (`dinput8.dll`) + **MinHook** + signature scan + the game's own console variables + Dear ImGui (D3D11); Vietnamese is a 10th language entry (exe patch + `misc.dat`) | zig c++, MinHook, Dear ImGui, Frida |
| **GameMaker Studio 2 (YYC, 64-bit)** | Crashlands, Berserk Boy | **Native Proxy DLL** (`winmm.dll`) + **MinHook** on named script functions + Dear ImGui (D3D11); Vietnamese replaces the zh-CN slot in the game's own `.json` text files | zig c++, MinHook, Dear ImGui, Frida |
| **Custom Engine (emulated Master System, DX11)** | Wonder Boy: The Dragon's Trap | **Native Proxy DLL** (`winmm.dll`) + MinHook on D3D11 `Present` + Dear ImGui; edits the emulated Z80 RAM in memory | zig c++, MinHook, Dear ImGui, trace logs |

---

## 2. In-Depth Injection Methodologies

### 2.1 BepInEx 5 + HarmonyX (`winhttp.dll` Doorstop)
* **Target Games**: *Shogun Showdown*, *Bō: Path of the Teal Lotus*, *9 Years of Shadows*, *Ogu and the Secret Forest*, *Voidwrought*, *Knightica*, *Neon Abyss*, *Cris Tales*, *Enter the Gungeon*.
* **Mechanism**:
  - The game executable loads Windows `winhttp.dll` dynamically on startup.
  - Placing a custom `winhttp.dll` (Unity Doorstop) in the game root diverts execution to BepInEx before the Mono runtime finishes initialization.
  - HarmonyX applies non-destructive runtime IL detours (Prefixes, Postfixes, and Transpilers) in memory.
  - **Zero modified game files**: uninstalling simply requires removing `winhttp.dll` and `BepInEx/`.
  - *Neon Abyss* (Unity 2018.4.21, Epic build) ships stripped `mscorlib` and `UnityEngine` modules, so BepInEx 5.4.23.3 loads no plugin until `unstripped_corlib\` (14 full corlib files and the 29 Unity modules the game ships, from `unity.bepinex.dev`) is added and `doorstop_config.ini` sets `dll_search_path_override = unstripped_corlib`. The trainer and the Vietnamese pack (a Harmony patch that adds an I2 `vi` language and a run-time TMP font) share this core through install manifests: it is removed only with the last plugin. The game quits when not started by the Epic Games Launcher.

### 2.2 Native Proxy DLLs + MinHook + DirectX 11 ImGui
* **Target Games**: *Ghost Song*, *Astral Ascent*, *Creature in the Well*, *Guacamelee! STCE*.
* **Mechanism**:
  - Hijacks standard system exports (`version.dll`, `winmm.dll`, `xinput1_3.dll`, `dinput8.dll`) using `*.def` export forwarding to `%WINDIR%\System32\*.dll`.
  - Inside `DllMain(DLL_PROCESS_ATTACH)`, a background worker thread initializes hooks via MinHook.
  - In *Ghost Song*, the trainer hooks `IDXGISwapChain::Present` to inject a full **Dear ImGui** overlay, synchronized with the game render loop and mouse/keyboard input.

### 2.3 Packr / ClassLoader Classpath Injection
* **Target Games**: *Gunslugs*, *Gunslugs 2*, *Gunslugs 3: Rogue Tactics*.
* **Mechanism**:
  - The games ship as 64-bit Packr executables packaging a bundled JRE (`jre/bin/server/jvm.dll`) and game assets in `*.dat` files.
  - Packr reads `config.json` to build a `URLClassLoader` from the `"classpath"` (or `"classPath"`) array.
  - By modifying `config.json` to place our custom JAR (`gunslugs-trainer.jar`) ahead of `gunslugs.dat`, Java resolves our patched classes first without altering the executable or original dat file.
  - In *Gunslugs*, native borderless fullscreen window mode was injected to resolve a notorious legacy LWJGL 2 desktop resolution crash on Windows 10/11.

### 2.4 GameMaker Studio 2 VM & xdelta3
* **Target Games**: *Death's Gambit: Afterlife*.
* **Mechanism**:
  - UTMT CLI executed automated CSX scripts against `data.win`, inserting trainer hotkeys and global stat clamps directly into `scr_player_jump`, `obj_unit_parent`, and `GlobalVariables Step_0`.
  - The resulting modified binary was converted into a compact ~1 MB `xdelta3` patch.
  - The portable installer automatically verifies SHA-256 hashes of the target file, creates a `.VANILLA` backup, and applies the delta patch with 100% byte verification.

### 2.5 HashLink Bytecode Patching
* **Target Games**: *Dead Cells*.
* **Mechanism**:
  - Dead Cells uses Shiro Games' HashLink virtual machine.
  - Python-based bytecode scanning locates opcode sequences for gold reduction, cell consumption, and invulnerability timers, replacing decrements with no-ops or additions.

### 2.6 Unity 2022 New Input System & Addressables Localization
* **Target Games**: *Knightica*.
* **Mechanism**:
  - Knightica compiles Unity `2022.3.62f2` with `activeInputHandler = 1` (New Input System only), so calling `UnityEngine.Input` throws `InvalidOperationException`. The trainer uses `Unity.InputSystem.Keyboard.current` and targets game simulation APIs directly (`CommanderData`, `TroopBehaviour`, `Currency`, `ItemData`, `ShopData`, `FormationData`, `TimeManager`, `CurrentWorld`, `UnlockableDatabase`).
  - Rather than patching Addressables `.bundle` archives on disk, the Vietnamese localization plugin appends a native `vi` `Locale` (`Tiếng Việt`) to `LocalesProvider.Locales`, serves cloned `StringTable` instances through `ITableProvider`, and registers four dynamic `TMP_FontAsset` fallbacks (Noto Sans Regular/Bold/SemiBold/BoldItalic) via `FontFallbackHandler`.

### 2.7 Unreal Engine 5 UE4SS Lua Mod & Locres Override Pak
* **Target Games**: *Mark of the Deep*.
* **Mechanism**:
  - UE4SS v4.0.0 runs on the shipping UE 5.6.1 executable with stock settings. The game ships its own cheat library (`BP_CheatFunctionLibrary`: `SetGold`, `SetAllAbilities`, `KillNearbyEnemies`, ...), which works when built with `StaticConstructObject`. The object is not rooted, so the trainer builds a fresh one per use to avoid a garbage-collection crash.
  - God Mode pre-hooks `CoreGameInstance:DecreaseCurrentHP` and `UpdateCurrentHP`, so no flag is written into the save (the game's own God Mode flag is saved into the slot).
  - The Vietnamese pack needs no Lua: the game's `en` `.locres` (version 3) is rewritten string by string and mounted through an override pak (`pakchunk99-Windows_P.pak`) together with a Cardo font that has the 64 missing Vietnamese letters added.

### 2.8 .NET Framework 4.0 AppDomainManager + HarmonyX (FNA)
* **Target Games**: *Rogue Legacy*.
* **Mechanism**:
  - Instead of modifying `RogueLegacy.exe` on disk, a custom `.NET Framework 4.0` x86 `AppDomainManager` (`RLModLoader.dll`) is configured via `RogueLegacy.exe.config`, resolving HarmonyX dependencies from `Mods\Core\` and loading `Mods\*.dll` before `FNA` game startup.
  - Because `Game.PlayerStats.GodMode` couples player invulnerability to enemy one-hit kill (`9,999,999` damage), the trainer patches `PlayerObj.HitPlayer`, `EnemyObj.HitEnemy`, `PlayerStats.set_Gold`, `PlayerObj.TotalDoubleJumps`/`TotalAirDashes`/`TotalMovementSpeed`/`MaxWeight`, `MapObj.DrawRenderTargets`, and `ProceduralLevelScreen.Draw` independently via HarmonyX.
  - Bundled XNA `.xnb` sprite fonts lack Vietnamese diacritics and have `DefaultCharacter = null`. The Vietnamese plugin extracts all 1,619 `LocStrings.resources` entries into embedded UTF-8 tables, rasterizes four Noto Sans `SpriteFont` atlases (`ViSmall`, `ViRegular`, `ViBold`, `ViLarge`) at runtime via `System.Drawing` + FNA's internal `SpriteFont` constructor, registers them in `SpriteFontArray.SpriteFontList`, and injects `Tiếng Việt` into `Options -> Language` cleanly.

### 2.9 Emulated Master System in a Custom Engine (Native winmm.dll Proxy)
* **Target Games**: *Wonder Boy: The Dragon's Trap* (Epic Games build 1.03g, DX11 `wb.exe`).
* **Mechanism**:
  - The game runs the original Master System ROM inside an emulator. Life, gold, items and the hero object live in the emulated Z80 RAM, which the trainer finds from fixed addresses of this exact exe build (PE timestamp and image size are checked; any other build disables the trainer).
  - A `winmm.dll` proxy forwards every export to `System32\winmm.dll`, hooks `IDXGISwapChain::Present` with MinHook and draws its own Dear ImGui menu (F10). Hotkeys are F3-F7 and F10-F12.
  - God Mode and Unlimited Gold also turn the game's `LIFE_SUB` and `GOLD_SUB` routines into `RET` in memory. Reveal Locations and Get All Stones write the savegame slot the same way the game's own debug cheats do. No game file is edited.
  - The Vietnamese pack needs no code: the game loads the Swedish overlay `bin_pc\strings\lang_04_sv.csv` as a language slot with its own name, code and font rows, so Vietnamese takes that slot together with two Dragon Viet Sans fonts (Josefin Sans VF, renamed under the SIL OFL).

### 2.10 Unity 2019 Mono & Articy Localization Overlay (Cris Tales)
* **Target Games**: *Cris Tales* (`Cristales.exe`, Unity `2019.4.9f1` Mono x64).
* **Mechanism**:
  - The trainer hooks 22 managed methods across `RPGUnit`, `StatsManager`, `SyncroValueManager`, `InventoryManager`, `Item`, `PlayerUnitMovement`, `MatiasMovement`, `DragonController`, `RTEManager`, `RTEStandard`, `BattleTrigger`, and `EndBattleStatsScreen`, plus renders a world-space ESP (`InteractibleChest`, `InteractibleObject`, `ExplorationSceneChanger`) and `OnGUI` window (`Insert`/`Home`). Because Cris Tales is a 2.5D NavMesh JRPG with no jump mechanic (`PlayerPhysics` is unused), exploration acceleration relies on NavMesh speed (`F5`) and encounter skip (`F9`).
  - Cris Tales has no in-game Language tab in Options and loads `ArticyLocalizationPackage` (`loc_all objects_en`) at boot. Rather than rebuilding `resources.assets`, the Vietnamese plugin (`CrisTalesVietnamese.dll`) intercepts `ArticyLocalizationManager` (`SwitchLanguage`, `PackageLoaded`, `LocalizeInternal`) and `SubtitlesController.StartSubtitles`, overlays 13,000 player-facing Articy entries and 5 cinematic `.srt` subtitles cleanly in memory, generates 4 dynamic Noto Sans SDF fonts (`CtVi_{Regular,Bold,SemiBold,BoldItalic}`, 229 glyphs each), guards them from `LocalizationManager.CleanFonts()`, and supports live `F10` Tiếng Việt ↔ English switching. Both packages share BepInEx 5.4.23.3 via coexistence install manifests.

### 2.11 Unity 2017 Mono & Language Slot (Enter the Gungeon)
* **Target Games**: *Enter the Gungeon* (Epic build 2.1.9, Unity `2017.4.27f1` Mono x64).
* **Mechanism**:
  - Stock BepInEx 5.4.23.3 x64 loads a net35 plugin with no unstripped libraries and no `dll_search_path_override`. The game starts without the Epic launcher. The installers check `EtG.exe` and `Assembly-CSharp.dll` by SHA-256 and refuse any other version.
  - The trainer (`EtGTrainer.dll`) patches the game's own damage, currency, ammo, dodge-roll and stat code with Harmony. The game has no jump, so F4 lets a new dodge roll start in the middle of a roll instead. F10 uses the same stat call as the game's own Hegemony Credit pickup, so the credits stay in the save.
  - The Vietnamese plugin (`EtGVietnamese.dll`) adds `TIẾNG VIỆT` as a 12th language on the unused `RUBEL_TEST` slot (saves stay valid) with Harmony patches on the `StringTableManager` loaders and the language option list. Text comes from files in the plugin folder. One Noto Sans SemiBold font is baked offline into a bitmap atlas for the `dfGUI` labels and for the `tk2d` dialogue boxes.
  - Both packs share one BepInEx core through install manifests (`EtG_core_manifest.txt`): it is installed only when missing and removed only with the last plugin.

### 2.12 32-bit C++ Engine & Italian Column Swap (20XX)
* **Target Games**: *20XX* (Epic build 1.42.13, 32-bit `20XX.exe`, D3D9).
* **Mechanism**:
  - The trainer is a 32-bit `dinput8.dll` proxy that forwards `DirectInput8Create` to `System32`, hooks D3D9 `Present` and `Reset` with MinHook and draws a keyboard-only Dear ImGui menu (F9). It checks the `20XX.exe` SHA-256 and switches itself off on any other build. No game file is edited, and the build uses `zig c++` only (no Visual Studio).
  - God Mode, energy, air jumps and speed work on the player entity (health and energy fields, the Box2D body and the jump velocity). A "TRAINER ON" banner lists the active features because the online score upload could not be blocked cleanly.
  - The Vietnamese pack needs no code. The game keeps every language in one column of its `data\*.bin` tables, so Vietnamese replaces the Italian column (same column count) and the picker name becomes "Tiếng Việt". The Prototype font has no Vietnamese marks, so 100 glyphs, composed from the game's own letters plus marks from a font already in the game folder, were added to all 47 `*_default.font` atlases. The installers check the exe hash and restore the original files by hash.

### 2.13 Unity 2017.1 Mono, Offline Guard & Language Slot (Next Up Hero)
* **Target Games**: *Next Up Hero* (Epic build 1.0.5, Unity `2017.1.3` Mono x64, TextMeshPro 1.0.55).
* **Mechanism**:
  - Stock BepInEx 5.4.23.3 x64 loads two net35 plugins side by side. The installers check `NextUpHero.exe` and `Assembly-CSharp.dll` by SHA-256 and refuse any other build, and share one BepInEx core through `NUH_core_manifest.txt` (added only when missing, removed only with the last plugin).
  - The trainer (`NuhTrainer.dll`) patches the game's own health, token, dash, speed, camera and damage code with Harmony. It runs only when `PhotonNetwork.offlineMode`, `PlayFabManager.offlineModeActive` and no server are all true, so online it changes nothing. The game has no offline prompt, so the trainer starts the game's own offline connection routine by reflection (F12, or START without an Epic account ID). The game has no jump and no map: F5 keeps the dash meter full, F7 and F8 draw pickup markers and widen the camera.
  - The Vietnamese plugin (`NuhVietnamese.dll`) adds `Vietnamese` to the I2 `LanguageSource` at run time (11 languages become 12) on the unused `SupportedLanguages.End` slot, with Harmony patches on `TitleScreenUI`. One OFL font family (Exo 2) serves `UnityEngine.UI.Text` (taken from the game's asset bundles) and pre-baked TextMeshPro SDF atlases replace the game's TMP fonts in place.

### 2.14 GameMaker YYC Named-Script Hooks & zh-CN Slot (Crashlands)
* **Target Games**: *Crashlands* (Epic build v1.5.139 / publish 100.0.164.0, GameMaker YYC, 64-bit).
* **Mechanism**:
  - A YYC build has no bytecode to patch, so the trainer is a `winmm.dll` proxy that forwards the real exports. At start it reads the exe's own table of named script functions and hooks the ones it needs by name with MinHook, so it does not depend on fixed addresses. A small fixed-address read for the god-mode flag is used only when the exe's PE timestamp and size match the supported build. The installer checks the `Crashlands.exe` SHA-256 and refuses any other build; no game file is edited.
  - Every call into the game's own script functions runs on the game thread inside a hook, only while the player object is known. The overlay thread and the hotkey thread only set flags or post requests. The online functions of the game are never called, and every feature switches off in a Hardcore save.
  - The game has no money and no jump, so "add resources" gives the item and amount chosen in the menu through the game's own item function, and "no cooldown" replaces the jump feature. The game exits at once when started outside the Epic launcher, so the README says to start it from Epic.
  - The Vietnamese pack needs no code. The game ships one extra language (Chinese, zh-CN) as plain `.json` text files, so Vietnamese replaces that slot (5 files) and the picker name becomes "Tiếng Việt". The font the game already ships for Chinese draws all Vietnamese letters. The installers check the exe and `data.win` hashes, keep the 5 originals in a backup folder and restore them by hash.

### 2.15 DrinkBox Console Variables & Language Slot (Guacamelee! 2)
* **Target Games**: *Guacamelee! 2* (Epic build of 2023-07-07, `Game64.exe` x64, 7,563,776 bytes, Direct3D 11, no anti-cheat). Neither pack was run in the game: the game quits without an Epic login code, so every trainer key and every Vietnamese screen is untested.
* **Mechanism**:
  - The retail build still carries the developer console variables (for example the invincibility, infinite-mana and fly flags). The trainer is a `dinput8.dll` proxy that finds them at start-up by their registered names, and finds the money, speed, damage and map functions by byte signatures, so it does not depend on fixed addresses. Money and speed use MinHook detours; the map uses the game's own reveal routine. Epic Online Services is never called or hooked.
  - The installers check the `Game64.exe` SHA-256 and refuse any other build. The trainer package changes no game file.
  - Language files are UTF-16 tab-separated tables inside `misc.dat` (an archive that rebuilds byte for byte). Vietnamese fills the empty ChineseTraditional column (language id 7), so no shipped language is lost. The language menu is hard-coded to 9 entries, so `Game64.exe` gets one extra section that adds the 10th entry; every original address stays the same. The Latin `.fnt` bitmap fonts get the missing Vietnamese letters composited in.
  - The pack ships xdelta files and a backup folder; install, re-install and uninstall were checked by hash on a throw-away folder only.

### 2.16 il2cpp C API by Name & Text-Database Hook (Down in Bermuda)
* **Target Game**: *Down in Bermuda* (Epic build 1.8.5 [635], Unity 6000.3.26f1 IL2CPP, metadata v39, x64, Direct3D 11, no anti-cheat). `GameAssembly.dll` SHA-256 `04CC5F6E...A418`. A direct start of the exe stays on the Epic login (`TitleLoginEpic`); the game is started through the Epic launcher and the login is never bypassed.
* **Mechanism**:
  - Trainer: a `version.dll` proxy (UnityPlayer imports `VERSION.dll`) with MinHook and Dear ImGui on `IDXGISwapChain::Present`. Classes and methods are looked up by name through the il2cpp C API (371 exports), so no fixed address is used. One detour on `AppDelegate.Update` (found through `MethodInfo.methodPointer`) gives a tick on the main thread. The loader waits for `d3d11.dll` plus 6 seconds: calling il2cpp earlier crashed the game ("Fatal error in GC").
  - Vietnamese: a `winmm.dll` proxy hooks `TextDatabase.GetText(category, id)` and answers from `strings_vi.tsv` (400 entries; ids are unique only per category). The language slot is Français (Canada) (PlatformLanguage 55). While Vietnamese is active, `Text.set_text` swaps Futura-PT-Medium (96 Vietnamese letters missing) for the game's own NotoSansCJK-Regular.
  - The two packs use different proxy files (`version.dll` and `winmm.dll`), so they install and uninstall in any order.
  - Epic cloud saves sync `epic\cloud\*.sav`, so restoring local save files does not undo uploaded progress; the game's own `AppDelegate.ResetGame` does.

### 2.17 Unity 2019 Mono, I2 Localization Column & Game-Own God Mode (Moonlighter)
* **Target Game**: *Moonlighter* (GOG build 1.14.37.14, Unity `2019.2.7f2` Mono x64). The installers check `Moonlighter.exe` and `Assembly-CSharp.dll` by SHA-256 and refuse any other build. The game starts without GOG Galaxy.
* **Mechanism**:
  - Stock BepInEx 5.4.23.3 x64 loads a plugin with no override and no unstripped libraries; no game file is edited. Plugins are built with `csc.exe` (C# 5) against the game's own Managed libraries.
  - The trainer (`MoonlighterTrainer.dll`) uses 5 Harmony patches. God mode calls the game's own `SetGodMode` / `SetNormalMode` (invincible, flying layer; `GodModeStyle = block` is a damage-block prefix instead). Unlimited gold skips a negative `addGold`, the one spend entry that 19 game sites use. The game has no jump, so F4 keeps the roll ready and skips the fall call. Automap calls the game's own `MinimapPanel.Reveal`. F10 calls `TeleportToFloorEnd` only when the floor has an exit or a boss door, because the game's method leaves the room before it checks.
  - The Vietnamese plugin (`MoonlighterVietnamese.dll`) adds a `LanguageData` (`vi`) and one column to every I2 `TermData` through a Harmony postfix on `LocalizationManager.AddSource`, filled from `vi.tsv` (3,373 terms; missing terms fall back to English). Vietnamese uses the game's own Fairfax font through prefixes on `FontSizeManager.Awake` and `FontSizeLocalize.Awake`. The language is saved in `options.ini`; uninstall resets it to English after a hash-checked backup.
  - Both packs share one BepInEx core through install manifests (`Moonlighter_core_manifest.txt`): it is installed only when missing and removed only with the last plugin. Both packs passed the sandbox install and uninstall tests in both orders.

### 2.18 GameMaker YYC Named Hooks, ds_map Game State & zh-CN Font Slot (Berserk Boy)
* **Target Game**: *Berserk Boy* (GOG build 1.0.6, `BERSERK BOY.exe` 0.0.6.3, GameMaker YYC x64, D3D11). All code is compiled into the exe, so a `data.win` script patch is not possible. The installers check the exe by SHA-256 and refuse any other build. The game starts without GOG Galaxy.
* **Mechanism**:
  - The trainer is a `winmm.dll` proxy (the real exports are forwarded) with MinHook and Dear ImGui on the D3D11 `Present` hook. About 1.5 s after start it reads the exe's `.data` table of (name, function, data) triples and hooks by name, so no function address is fixed. Two exe RVAs are pinned and PE-checked: the global instance pointer and the runner's legacy-call helper.
  - The game state is one GML `ds_map`, `global._data_map` (`hp`, `mp`, `ep`, `lives`, `money`, `bank_money` and nested maps). The trainer reads and writes it with the game's own `ds_map_find_value` / `ds_map_set`, never the save file. Three hooks: `gml_Object_PlayerObj_Step_0` (per-frame work and queued actions), `gml_Script_player_harm` (god mode) and `gml_Script_plat_phys_kinematic_do_movement` (speed x2 scales `hspd`; air jump sets `vspd` when jump is pressed in the air).
  - The game has no items and no map, so the matching features became lives / energy / berserk (F7) and unlock worlds (F8, experimental, effect unproven). The game's debug menu is never called.
  - The Vietnamese pack replaces the Simplified Chinese slot (the language list is built into the exe): the `SIMPLIFIED_CHINESE` column of `loc_all.csv` holds Vietnamese, 15 `CH_*` bitmap fonts are re-baked (238 glyphs each, SIL OFL fonts) into the font textures, and `data.win` changes only in the FONT chunk, 15 TPAG entries and 2 TXTR size fields (an xdelta from the vanilla file, round trip checked by hash). The game wraps this slot by character, so 442 long strings carry explicit `\n` at word edges. `CH_russo_one_48` had room for only 23 glyphs, so its font object was moved into the unused tail of `CH_russo_one_32`; the level-select screen that uses it was not seen.
  - The two packs touch different files and were tested in both install orders; both end at the vanilla hashes after uninstall.

### 2.19 Unity 2020.3 IL2CPP Named Hooks & LocalizationManager Language Entry (Midnight Fight Express)
* **Target Game**: *Midnight Fight Express* (GOG build 1.021, Unity 2020.3.32f1, IL2CPP x64, D3D11, `GameAssembly.dll` SHA-256 `680D78DD...E9C2`). The game starts with GOG Galaxy running; starting it without Galaxy was not tested.
* **Mechanism**:
  - The trainer is a `version.dll` proxy with MinHook and Dear ImGui. It finds il2cpp classes and methods by name through the il2cpp C API, never by offset, and hooks 8 methods. The per-frame tick is a detour of `RewiredInputController.Update`. The overlay detours `IDXGISwapChain::Present`, whose address comes from a throw-away D3D11 device. It edits no game file.
  - The Vietnamese pack is a `winmm.dll` proxy with MinHook, 5 hooks on `LocalizationManager` by fixed RVA with a 16-byte prologue check. It adds "Vietnamese" to `AllLanguagesNames`, makes `Localize` return the text of `MFEVietnamese\strings_vi.tsv` (3,189 keys) and falls back to English for a missing key. On another `GameAssembly.dll` hash the DLL stays inert and the installer stops.
  - The two packs use different files (`version.dll` + `MFETrainer\` and `winmm.dll` + `MFEVietnamese\`). They were tested in both install orders on a fake folder and loaded together in one real start (8 of 8 and 5 of 5 hooks). A foreign `version.dll` or `winmm.dll` is kept as `.orig` and restored on uninstall.
  - Not proven: F6 (show items; the game's `FindAllFocusElements` throws outside Focus mode), F8, one-hit kill, and god mode against real hits.

### 2.20 Java 17 libGDX Wrapper Main Class & GUI Class Shadow (Meganoid)
* **Target Game**: *Meganoid 2017* (GOG build v2.2.3, packr launcher, bundled Java 17 runtime, libGDX 1.13.1, `Meganoid.jar` SHA-256 `84D888AB...C75738`). The game starts with GOG Galaxy running; starting it without Galaxy was not tested.
* **Mechanism**:
  - The bundled runtime has no `java.instrument` module, so no `-javaagent`. The trainer is a second jar added at the end of `classPath` in `app\Meganoid.json`, with `mainClass` set to `drake.meganoid.Boot`. `Boot` starts a watcher thread and then calls the real `DesktopLauncher.main`. The thread waits for the libGDX window and replaces its `listener` field by reflection with a wrapper that calls the game's `render()` and then the trainer (keys, effects, overlay). Two private fields are read by reflection. `Meganoid.exe`, `Meganoid.jar` and `runtime\` are not changed.
  - The Vietnamese pack is `MeganoidVI.jar` at the front of `classPath`. It holds a patched copy of the game's only text renderer, `com.orangepixel.utils.GUI`, which wins over the copy in `Meganoid.jar`. It adds a translation lookup (exact match, then wildcard rules, English if missing), a taller line step for lines with marks, an F11 language switch, and a larger `uipcfont.png` with 67 Vietnamese capitals made from the game's own glyphs. `mainClass` is not touched.
  - Both installers edit `app\Meganoid.json` by JSON parse, keep the pristine original as `Meganoid.json.orig`, refuse any other `Meganoid.jar` hash, and remove only their own entry. Tested in both install orders on a fake folder and in one real start with both loaded.
  - A decompiler (CFR) moved `CharValue -= 65` into a short-circuit condition, so letters in fonts 2 and 3 were not drawn. It was fixed in the pack source and checked in the running game.
  - Not proven: god mode against real hits, firing the F5 weapons, F7 on a real hidden item, and F4 and F6 in the real game folder.

### 2.21 Java 8 libGDX Wrapper Main Class & GUI Class Shadow (Space Grunts)
* **Target Game**: *Space Grunts* by Orangepixel (GOG build v1.7.5, game id 1538951699, packr launcher, bundled Java 8u262, libGDX 1.12.1, `spacegrunts.dat` SHA-256 `BF9FFDD2...074016`). It is a plain unsigned jar with a `.dat` extension. The game starts with GOG Galaxy running; starting it without Galaxy was not tested.
* **Mechanism**:
  - The trainer is a second jar added at the end of `classPath` in `config.json`, with `mainClass` set to `drake.spacegrunts.Boot`. `Boot` starts a watcher thread and then calls the real `Main.main`. The thread waits for the libGDX window and replaces its `listener` field by reflection with a hook that calls the game's `render()` and then the trainer (keys, effects, overlay). The jar holds two classes in the game's own package (`com.orangepixel.spacegrunts`); both jars share one `URLClassLoader` and the manifest is not sealed, so the package-private game fields are read directly. `spacegrunts.exe`, `spacegrunts.dat` and `jre\` are not changed.
  - The game is turn-based with no money, jump or walking speed, so the trainer maps them to the nearest thing: +1 level-up point and +2 key cards, a teleporter and home beacon kept in the bag, and a turn switch (the one the game's own time-warp items use) that skips every second monster round.
  - The Vietnamese pack is `SpaceGruntsVI.jar` at the front of `classPath`. It holds a patched copy of the game's only text renderer, `com.orangepixel.utils.GUI`, which wins over the copy in `spacegrunts.dat`. It adds a translation lookup (exact match, then wildcard rules, English if missing), a taller line step for lines with marks, an F11 language switch, and a larger `uipcfont.png` (512x128) with 67 Vietnamese capitals made from the game's own 3x5 glyphs. `mainClass` is not touched.
  - Both installers edit `config.json` through one shared parse-and-write merge script, keep the pristine original as `config.json.orig`, refuse any other `spacegrunts.dat` hash, and remove only their own entry. Tested in both install orders on a fake folder and in one real start with both loaded.
  - Not proven: god mode against real hits, F5 against real monsters, F6 item markers, and fullscreen.

### 2.22 Java 8 libGDX Wrapper Main Class & GUI / Local Shadow (Space Grunts 2)
* **Target Game**: *Space Grunts 2* by Orangepixel (GOG build v2.0.1b, game id 1682258648, packr launcher, bundled Java 8u262, libGDX 1.11.0, `spacegrunts2.dat` SHA-256 `0E32B249...DCCB27`). It is a turn-based card roguelike with no money, jump or walking speed. The game starts with GOG Galaxy running; starting it without Galaxy was not tested.
* **Mechanism**:
  - The trainer is a second jar added at the end of `classPath` in `config.json`, with `mainClass` set to `drake.spacegrunts2.Boot`. `Boot` starts a watcher thread and then calls the real `desktop.Main.main`. The thread replaces the libGDX window `listener` by reflection with a hook that calls the game's `render()` and then the trainer (keys, effects, overlay). Game fields are public, so only the four private turn counters of the card deck need reflection. `spacegrunts2.exe`, `spacegrunts2.dat` and `jre\` are not changed.
  - The game state is read from `ArcadeCanvas.GameState` (7 = in a level, 21 = card battle). God mode raises energy to 999 and pauses within 3 tiles of a level exit so the level-end save holds real values. The substitutes for money, jump and speed are one level-up, Teleport and Beam Out cards kept at 999 uses, and an extra map step / card per round. A turn is closed after 6 cards because cards that never leave the hand can overflow the game's 8 played-card slots (an `ArrayIndexOutOfBoundsException` found and fixed during testing).
  - The Vietnamese pack is `SpaceGrunts2VI.jar` at the front of `classPath`. It shadows `com.orangepixel.utils.GUI` (FreeType loader asks for the Latin and Vietnamese glyph set, all text goes through a lookup) and `Local` (loads `locals/sg2vi.properties`, 444 keys, in Vietnamese mode), switched at run time with F11. The four TrueType files are shadowed by Tiny5 (SIL OFL 1.1) with units-per-em and line metrics set so that one design pixel is one screen pixel. `mainClass` is not touched.
  - Both installers edit `config.json` through one shared parse-and-write merge script, keep the pristine original as `config.json.orig`, refuse any other `spacegrunts2.dat` hash, and remove only their own entry. Tested in both install orders on a fake folder and in one real start with both loaded.
  - Not proven: god mode in long fights and against hazards, the landing place of the Teleport card, F5 with monsters in view, F6 item markers, and F11 inside a level.

### 2.23 RPG Maker MV Plugin Entry & Run-Time Text Swap (Treasure of Nadia)
* **Target Game**: *Treasure of Nadia* (GOG build 1592693763, `System.json` versionId 25067903, RPG Maker MV 1.6.1 on NW.js 0.29, `rpg_core.js` SHA-256 `9020B78D...AF7C5B`).
* **Mechanism**:
  - The trainer is one plugin, `www\js\plugins\DrakeTrainer.js`, with an ini file and one line at the end of `www\js\plugins.js`. Money is variable 2; speed and no-clip are engine hooks (`realMoveSpeed`, `isDebugThrough`). No game switch is written. The game's data and images are not changed.
  - The NW.js page URL is `chrome-extension://<id>/www/...`, not `file://`, so the plugin finds its folder from `process.execPath`. `Graphics.initialize()` sets every existing z-index to 0, so the HTML overlay is built on the first frame after boot, not at plugin load.
  - The Vietnamese pack is the plugin `DrakeVI.js` plus a tab-separated text table. English text is swapped at run time and a missing key stays English, so no `www\data` file is edited and saves are unaffected. `GameFont` is pointed to `mplus-1m-regular.ttf`, which ships with the game.
  - Both installers edit `plugins.js` through one shared merge script, keep the pristine original as `plugins.js.orig` until the last pack is removed, and refuse another game build or a running game. Tested in both install orders on a fake folder and in one real start.
  - Not proven: overlay position in full screen, gamepad, saving and loading with a feature on, and long play.

### 2.24 Unreal Engine 4.27 UE4SS Lua Mod & Raw `.ufont` Override Pak (The Smurfs 2 - The Prisoner of the Green Stone)
* **Target Game**: *The Smurfs 2 - The Prisoner of the Green Stone* (OSome Studio / Microids, GOG build `1.03.01`, `gameId=1906012961`, `buildId=56997659418857909`, custom UE `4.27.2` `UE427CustoSM2` x64, `SM2-Win64-Shipping.exe` SHA-256 `4ED48419...3D49C0`, unencrypted V11 paks with bundled PDB symbols).
* **Mechanism**:
  - **Trainer (`SM2_Trainer`)**: UE4SS v4.0.0 (`dwmapi.dll`, `bUseUObjectArrayCache = false`) loads Lua hooks for `/Script/SM2.SM2HealthComponent` (`ApplyDamage`, `ApplyPercentageDamage`, `ApplyDelayedDamage`, `ForceKill`), `SM2PlayerState` (`AddCurrency`), `JumpComponent` (`DecreaseRemainingJumps`), `DashComponent`, `SM2ShootComponent`, `SM2SignatureComponent`, and `RefreshTotalMoveSpeed`, paired with a `HitTestInvisible` mid-right UMG panel (`hud_x=1500, hud_y=300`) and de-overlapped 24-slot 3D-to-2D World Item ESP.
  - **Vietnamese Pack (`Smurfs2-Vietnamese-v1`)**: Unlike UE5 `.ufont` containers (which use an `i32` length header before TTF bytes), UE 4.27 stores raw TTF data directly at offset `0`. Packing `BeVietnamPro-Bold.ttf` (527 glyphs, SIL OFL 1.1) verbatim as `SMURFS-CHEWY.ufont` and `FredokaOne-Regular.ufont` alongside a hash-preserving v3 `Game.locres` (`en` slot, `2,764` keys / `2,397` unique strings) in an unencrypted V11 Zlib `pakchunk99-WindowsNoEditor_P.pak` requires zero UE4SS dependency and coexists cleanly with `SM2_Trainer` in either install order.

### 2.25 Native D3D9 Proxy Trainer & UTF-8 Exe Patch for the Italian Slot (Spelunky HD)
* **Target Game**: *Spelunky HD* (GOG build gog-9, 32-bit, Direct3D 9, `Spelunky.exe` SHA-256 `F2C2D430...BE29`).
* **Mechanism**:
  - The trainer is an x86 `dinput8.dll` proxy. It loads before the game, hooks D3D9 `Present` / `Reset` with MinHook, draws the menu with Dear ImGui (system font, none shipped) and runs the features once per frame from the `Present` hook. `Spelunky.exe` is never edited. A hash gate accepts only the original exe and the Vietnamese-pack exe.
  - Game state is read through two globals (the game state and a holder that points to player 1). God mode locks hearts at 20 and NOPs the landing-damage decrement. Unlimited jump resets the vertical speed on a new jump press in the air. Speed adds the frame's own step once more and undoes it when a wall stops the next frame. The radar scans private heap memory every 45th frame for the gold-bar object type and draws a box at the bottom-left (there is no world-to-screen overlay).
  - Not covered by god mode: a crush or being embedded in rock sets health to 0 and calls the die function directly (confirmed to kill). Other health-write sites were seen but not hooked.
  - The Vietnamese pack replaces `Data\Localization\italian.pct` (Language 2). The game opens language files with a narrow `fopen`, so a 5-byte `jmp` goes to a position-independent stub in the exe's `0xCC` padding. When the language is 2, the stub swaps the open mode for `r, ccs=UTF-8`; other languages run the original code. The exe changes by 48 bytes in three runs, and the original is kept as `.VANILLA`.
  - 102 new glyphs were composed from the game's own letters and marks (plus drawn hook, breve, horn, dot and the bar of d) in `fontmain`, `fonthud` and `fontkid`. For characters at or above 0x100 the HUD font reads rect, offsets and advance from `fontmain.fnt` but draws from the `fonthud` texture, so the two carry identical rects. The sheets are DXT1 with 1-bit transparency and are re-encoded with a transparency-aware encoder; `alltex.wad` is append-only, with 4 lines added to the `.wix` index. The third flag in `hudelements.png` is redrawn as a red flag with a yellow star.
  - Both installers check each file is original or ours and refuse anything else or a running game. They work in either order. Tested in a sandbox (22 of 22 checks for the Vietnamese pack) and in one real-folder run each.
  - Not proven: god mode against enemies and hazards, the radar beyond gold bars, Adventure levels, and most Vietnamese screens (pause menu, shops, death screen).

### 2.26 Unity 2021 Mono BepInEx 5 Trainer & Runtime SDF Localization Slot (Duck Paradox)
* **Target Game**: *Duck Paradox* (Magic Games / Midwest Games, GOG build `1.0.0.2`, `gameId=1816031813`, `buildId=57983711867172359`, Unity `2021.1.12f1` Mono x64; `Duck Paradox.exe` SHA-256 `6521B27D...006E71`, `Assembly-CSharp.dll` `43644411...74CC7`; `LeaderboardsService` is already an offline stub).
* **Mechanism**:
  - **Trainer (`DuckParadoxTrainer.dll`)**: HarmonyX hooks `Player.TakeDamage`/`die`/`ConsumeFuel`, `OxygenComponent.LoseOxygen`, `PlayerModeDefault.ExecuteInputJump`/`HandleMovement`/`UpdateDashStatus`, `PlayerModeDuck`, `Enemy.TakeDamage`, and `BossHealth.ApplyDamage`, paired with a top-right draggable IMGUI menu (`y=200` clearing stage HUD counters; `F11`/`Insert`, `F12` EN/VI) and 2D screen-space ESP markers + `HideTilemap` alpha fade (`0.22f`) without mutating permanent save upgrade flags (`upgradeExtraJumps` restored on toggle OFF).
  - **Vietnamese Pack (`DuckParadoxVietnamese.dll`)**: Extracts all `315` keys from `sharedassets0.assets` `LanguageDictionary`, injects `TIẾNG VIỆT` as an 11th `eSupportedLanguage` slot (index `10`) into `LocalizationService.Awake` and `SettingsController.PrevLanguage`/`NextLanguage`, overrides `LocalizationFontCollection.GetFontAsset` with a runtime-compiled `BeVietnamPro-Bold.ttf` (`SIL OFL 1.1`, `527` glyphs, `HideFlags.HideAndDontSave`) SDF font asset, and localizes `TimeMachine.ChargeTimeMachine` (`"Sẵn sàng!"`). Both packs share `DuckParadox_core_manifest.txt` and pass Order A & Order B sandbox coexistence round-trips cleanly (`Uninstall.ps1` resets registry `PlayerPrefs` `Lang_h* >= 10` back to `0`).
  - **Untested / Limits**: Regular non-boss `Enemy` combat waves (`enemies=0` at tested spawn timings, so `F7`/`F10` on regular `Enemy` relies on C# hook inspection while `F7` was live-tested on `BossHealth`), physical keyboard `SendInput` (desktop locked; hotkeys tested via opt-in `DP_SELFTEST_CMD` bridge), Steam/Epic builds (refused by hash check).

### 2.27 Native x86 SDL2+OpenGL3 Proxy Trainer & Native `assets\mod\` UI Localization (FRAMED Collection)
* **Target Game**: *FRAMED Collection* (Loveshack Entertainment, GOG `gameId=1974250642`, `buildId=59864470185306663`; 32-bit x86 MSVC 2013 binary `bin\Framed.exe` using `SDL2.dll`, `glew32.dll`, `OpenAL32.dll`, and OpenGL 3.0 `#version 130`; `bin\Framed.exe` SHA-256 `DC2E4826...8092`, `bin\SDL2.dll` `FA3C8E8E...ECB`).
* **Mechanism**:
  - **Trainer (`FramedCollection-Trainer-v1`, #48)**: Native x86 `bin\version.dll` proxy compiled with `ziglang` (`-target x86-windows-gnu`, `0x14c` machine, `.reloc` present) forwarding all `17` standard Windows `VERSION.dll` exports without modifying `Framed.exe`, `SDL2.dll`, or asset archives. Hooks WGL `wglSwapBuffers` + SDL2 window proc (`CallWindowProcA`) for an ImGui OpenGL 3.0 `#version 130` bilingual EN/VI control menu (`F11` hide/show, `F12` EN/VI with Windows `Segoe UI` Vietnamese glyphs) and installs MinHook detours across `GameManager` / `Scene` / `Runner` (`F1` God Mode fail suppression, `F2` Unlock All Chapters `highestUnlocked=9008`, `F3`/`F4` `GetLockedPanels`/`GetUnmovablePanels`/`IsPanelSpecialLocked`/`IsPanelImmovable`, `F5` `mulss xmm1` playback speed `0.5x`–`4.0x`, `F6` Panel Bounding ESP + non-overlapping bottom-left HUD badge, `F7` Instant Win, `F8`/`F9` Prev/Next Scene with `gm+0x57C` null-guard when triggered on the Launcher, `F10` `fastForward`, and `queuedReturnTitle` via `OnLevelSelected(-1)`).
  - **Vietnamese Pack (`FramedCollection-Vietnamese-v1`, #33)**: Zero-code native override leveraging `Win32File::FileExists` (`0x10A7C60`) and `Win32File::ResolveFilePath` (`0x10A7830`), which check `../assets/mod/<relPath>` (`0x10A74A0`) ahead of `../assets/<lang>/`, `../assets/win/`, and `../assets/base/`. Deploys `36` high-resolution PNG textures rendered with `BeVietnamPro-Bold` (`SIL OFL 1.1`) covering the Collection Launcher (`BỘ SƯU TẬP FRAMED`), Settings UI (`CỬA SỔ`, `ÂM THANH`, `ĐIỀU KHIỂN`, `ĐẶT LẠI TIẾN TRÌNH`), Quit confirmation dialogs, Chapter Select titles (`MENU CHÍNH`), and `assets\mod\ui\settings\controls_pc.png` (`2880x1620`). Completely disjoint from `bin\version.dll` — installs, uninstalls, and coexists in any order.
* **Untested / Limits**: Automated Settings button click stayed on Settings without navigating into the Controls sub-screen, so `assets\mod\ui\settings\controls_pc.png` was visually verified on `controls_preview.png` rather than live-captured on the in-game Controls screen; live hotkeys were exercised via `FRAMED_SELFTEST_CMD` due to the locked test host desktop; only opening FRAMED 1 & 2 scenes were played live rather than full story playthroughs; non-GOG builds fail the SHA-256 lock in `Install.bat`.

---

### 2.28 Unity 2019.1 Mono BepInEx 5 Trainer & Dynamic Serif Localization Slot (Symphonia)
* **Target Game**: *Symphonia* (Sunny Peak / Headup Games, GOG build `V1.0`, `gameId=2069516170`, `buildId=54533854502806685`, Unity `2019.1.8.7944413` Mono x64 + Rewired + FMOD; `Symphonia.exe` SHA-256 `2DEC7E7C...46DD5`, `UnityPlayer.dll` `75BDAB7C...F3A603`, `Symphonia_Data\Managed\Assembly-CSharp.dll` `ED428974...CC21ED`; PlayerPrefs `HKCU\Software\DefaultCompany\Symphonia`).
* **Mechanism**:
  - **Trainer (`SymphoniaTrainer.dll`, #50)**: BepInEx 5.4.23.3 + HarmonyX (`winhttp.dll`) with zero vanilla file changes. Hooks `Killzone.DeathPlayer`, `com.isartdigital.spear.PlayerCharacter.Dead` (blocking hazard death and adding safe upward bounce + dash reset), `CollectibleCombo` / `Collectible` (F2 `+25` fragments up to `9999`, F3 `>= 200` + combo timer lock, F7 collect room fragments), `PlayerCharacter` jump/dash state (F4 mid-air `m_hasJump` + `Jump(false)` + `m_HasDashed = false`), `PlayerSettings` ground/air movement speed & acceleration (`F5` `2.0x -> 3.0x -> 1.5x -> 1.0x`), `FakeBloc` + world-to-screen ESP markers + bottom-left status pill suppressed over menus (`F6`), `CharacterController2D.Teleport` 2D Free Fly (`F8`), `TeleporterSettings` warp across the 4 zones with `m_fadeEffect` null-guard (`F9`), and `Time.timeScale` `0.5x` Slow-Motion respecting `Pause`/`UnPause` (`F10`), controlled via a draggable EN/VI IMGUI overlay (`F11` / `Insert` hide/show, `F12` EN/VI).
  - **Vietnamese Pack (`SymphoniaVietnamese.dll`, #34 card / 35th dir)**: Extracts all `52` `LocalizationData` XML keys plus `5` `PlaceIndicationData` zone banners and `5` `CollectibleCounterScreen` noble rank tiers, injects `Tiếng Việt` into the unused `Languages.Spanish` (`index 2`) slot, intercepts `UIManager.WaitForLocalisationInit` (`<WaitForLocalisationInit>d__38`) so slot `2` is preserved across startup instead of defaulting to French after 3 seconds, exposes `"Tiếng Việt"` as the 3rd `HorizontalSelection` option (`Bật`/`Tắt` option values), swaps vanilla `BASKVILL` (missing 18 Vietnamese diacritic characters) at runtime for Windows `Font.CreateDynamicFontFromOSFont(["Palatino Linotype", "Times New Roman", "Cambria", "Segoe UI", "Arial"], 40)`, widens single-line `RectTransform` highlight dots / scales Pause & Credits top banners (`0.65f`), and binds `1920x1080` `UI_ControlsVI_XBox.png` on `ControllerScreen.OnEnable` without `ArgumentOutOfRangeException`. Shares `Symphonia_core_manifest.txt` cleanly with the trainer across any install/uninstall order (`Uninstall.ps1` resets `PlayerPrefs` `Language >= 2` back to `0`).
* **Untested / Limits**: Stepping manually into every distinct `Killzone` collider across later rooms (`F1` verified via `PlayerCharacter.Dead` A/B hook execution and `Killzone.DeathPlayer` inspection), physical `WASD` holds during `FreeFly` on the locked test host desktop (`F8` verified via `CharacterController2D.Teleport` & `PrefixPlayerFixedUpdate` inspection), physical keyboard `SendInput` (hotkeys triggered via opt-in `SYMPHONIA_SELFTEST_CMD` bridge, dormant when unset), `PlaceIndication` zone banners in a dedicated screenshot (hooked cleanly in code), and non-GOG builds (refused by SHA-256 verification). Title logo art, scrolling `UI_CreditNames` score artwork, and team member personal names stay original; translation is machine-assisted.

---

## 3. Coexistence & Reliability Principles

1. **Safety First**: All trainers feature automatic backups of vanilla files (`.VANILLA` extension) and verified uninstallation scripts.
2. **Translation Compatibility**: Dual-loader architectures ensure trainers run concurrently with Vietnamese translation packs (e.g., UE4SS coexistence for *Afterimage*, BepInEx coexistence for *Voidwrought* and *Bō*).
3. **No External Dependencies**: Portable packages require zero installed runtimes (Python, Java, or .NET SDKs are not required by end-users; scripts are pure PowerShell/Batch with bundled pre-compiled DLLs/JARs).
