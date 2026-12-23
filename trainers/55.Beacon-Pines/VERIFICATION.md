# Verification Summary — Beacon Pines Trainer v1 & Vietnamese Pack v1

- **Build Verified**: Epic Games Store (`Beacon Pines.exe`, Unity `2021.3.6f1`, Mono **x86 `0x014C`**, `Hiding Spot`)
  - `Beacon Pines.exe` SHA-256: `212386637EE5820188A537F37D256D5A99476CDF281C5FA4867D5C276BABAA34` (unchanged)
  - `Assembly-CSharp.dll` SHA-256: `2F925AD5157A570BA71853B6ACB004B478C336D7BEF4A1ED0BAF4691B81244FC` (unchanged)
- **Loader**: Doorstop 4.4.0 (`winhttp.dll` x86) + BepInEx 5.4.23.3 x86 + HarmonyX
  - Resolved Unity `2021.3.6` stripped-corlib compatibility cleanly via `unstripped_corlib\` (Windows BCL + patched `GCHandle::get_Target`/`set_Target`), plus minimal IL compatibility patches for stripped `Module.GetPEKind`, `UnityLogSource..cctor`, `Chainloader::get_UnityVersion`, and `Chainloader::get_IsHeadless`.
- **Gate 1 — Static & Binary Contract**: Passed. Verified all Harmony target classes, methods, internal field names (`Rama._playerController`, `Character.jumpWaiter`, `Card.text`, `Fishing.timeTillBite`/`reelAmount`, `SetBubbleTextNode.text`), stripped `IMGUIModule` APIs (switched overlay to full **uGUI `Canvas` + `TextMeshProUGUI`**), and native built-in font coverage (`OpenSans-Regular`, `OpenSans-Bold`, `Merriweather-Regular` = **0/74 missing Vietnamese diacritics**).
- **Gate 2 — Automated Build & ABI**: Passed. Both `BeaconPinesTrainer.dll` and `BeaconPinesVietnamese.dll` compiled with zero errors/warnings via built-in Windows 32-bit `csc.exe`.
- **Gate 3 — Runtime Smoke & State Invariant Probe**: Passed live in `Beacon Pines.exe` (`TRAINER_SELFTEST=1`).
  - `overall_status`: **`PASS_READY_FOR_HUMAN`**
  - `hooks_applied`: **`15 / 15` (`:OK`)**
  - `charm_catalog_count`: **`32`**
  - `ui_font_resolved`: **`TrainerViDynamicSDF`**
  - Vietnamese pack loaded **`7,103` story lines**, **`33` charms**, **`77` UI terms**, and created **`3` dynamic SDFAA Vietnamese font fallbacks** (`OpenSans-Regular_VI_Fallback`, `OpenSans-Bold_VI_Fallback`, `Merriweather-Regular_VI_Fallback`) with zero exceptions.
- **Gate 4 — Closed-Loop Functional Delta**: Passed live (`manyworlds_ready: true`, `hascard_delta_ok: true` verifying `ManyWorlds.HasCard` transitions cleanly `false -> true` when `InfiniteCharms` toggles).
- **Localization Integrity Audit**: `vi_strings.tsv` (`7,103` unique lines, `725,884` bytes) — `empty=0, tag_errs=0, var_errs=0, slot_errs=0`.
- **Vanilla Integrity**: Both `Beacon Pines.exe` and `Assembly-CSharp.dll` SHA-256 verified identical before and after install + runtime test.
