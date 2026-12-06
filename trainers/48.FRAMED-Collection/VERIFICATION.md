# FRAMED Collection Offline Trainer v1 — Verification Report

## Target & Hash Locks
- **Game**: FRAMED Collection (GOG `gameId=1974250642`, `buildId=59864470185306663`)
- **Binary**: 32-bit x86 (`PE 0x14c`), `ImageBase=0x00400000`, `TimeDateStamp=0x5B483FE0`, MSVC 2013 + SDL2 + OpenGL 3.0 (`#version 130`) + glew32 + OpenAL
- **Vanilla SHA-256 Locks** (untouched before and after all runs):
  - `bin/Framed.exe`: `DC2E48260293C057F6CBD375B39027AE9FBC3A413948627BDB819B0531738092`
  - `bin/SDL2.dll`: `FA3C8E8ED970FB6392A83E680D8DC307739EF7B16068FC2448896303E8797ECB`
  - `bin/glew32.dll`: `30C9FDFB662F9D65C9E401400F7B100B99518E940FF33C7D16FD03865D3A3022`
  - `bin/OpenAL32.dll`: `87802322C8E63555C26FE473CE234CE7099745CCB28C02766C2224C726454039`

## Build & Export Verification
- Compiled `out\version.dll` (`1,078,272` bytes) via `python -m ziglang c++ -target x86-windows-gnu`.
- PE audit via `pefile`: Machine `0x14c`, all 17 exact `C:\Windows\SysWOW64\version.dll` exports verified present with matching undecorated names.

## Runtime Gates (Live `Framed.exe` under ASLR `base=0x00500000`)
- **Gate 1 (Boot, Proxy Load, Clean Run)**:
  - Loaded `bin\version.dll` proxy via `SDL2.dll` import; initialized MinHook + Dear ImGui OpenGL 3.0 overlay (`#version 130`).
  - Verified clean non-selftest launch runs cleanly without creating `FramedTrainer.log`.
- **Gate 2 (Live Gameplay, Feature Exercise & Visual Inspection)**:
  - Exercised via `FRAMED_SELFTEST_CMD` / `FRAMED_SELFTEST_LOG` and captured via in-process `glReadPixels` PNG verification (`1920x1080`), inspected via image viewer:
    - **F1 God Mode**: A/B live trace on FRAMED 1 Scene 3 (`ID 3`, default failing layout with doorway cop in panel 2): with F1 OFF, `playIdx=1` set `didFail=True` and kicked back to edit (`playIdx=-1`); with F1 ON (`2.0x`), `didFail` remained `False`, runner continued cleanly `playIdx 0 -> 1 -> 2 -> 3 -> 4 -> 5 -> 6` and completed Scene 3 into Scene 4 (`sceneId=4`).
    - **F2 Unlock All Chapters**: `highestUnlocked` updated to `9008` and `gameCompleted=True`; confirmed visually on FRAMED 1 Chapter Select (`gameState=5`, all 22 chapter pages unlocked).
    - **F3 Unlock All Panels & F4 Free Edit Anytime**: verified `GetLockedPanels`, `GetUnmovablePanels`, `IsPanelSpecialLocked`, `IsPanelImmovable` hooked cleanly; verified runtime `rl=0, ia=1` flags on FRAMED 2 Scene 1 (`ID 2001`).
    - **F5 Speed Multiplier**: verified cycling `1.0 -> 2.0 -> 3.0 -> 4.0 -> 0.5 -> 1.0`.
    - **F6 Panel ESP**: visually verified pixel-exact bounding rectangles (`#1 [KHÓA]`..`#6 [KHÓA]`) across FRAMED 1 Scene 3 (`6` panels) and FRAMED 2 Scene 1 (`3` panels), plus clean bottom-left status badge.
    - **F7 Instant Win / F8 Prev / F9 Next**: verified `sceneId` transitions (`3 -> 4 -> 3 -> 4`) plus safe launcher null-guard on `gm+0x57C`.
    - **F10 Fast-Forward / F11 Show-Hide / F12 EN-VI**: verified `fastForward=True`, `showMenu=False/True`, and crisp Segoe UI Vietnamese glyphs (`menuLangVi=True/False`).
- **Gate 3 (Teardown & Vanilla Integrity)**:
  - Verified zero modified vanilla files across all locked hashes.
