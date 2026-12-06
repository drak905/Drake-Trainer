# Verification Report - Smurfs2-Trainer-v1

- **Target build verified**: The Smurfs 2 - The Prisoner of the Green Stone (GOG `1.03.01`, `gameId=1906012961`, `buildId=56997659418857909`, UE `4.27.2`)
- **Vanilla hashes preserved (`0` modified binaries or paks)**:
  - `SM2.exe`: `0B3AE3430D44F966EF9EE8E7F767B5DAF6969FA61965E6DAB136FFC569344068`
  - `SM2\Binaries\Win64\SM2-Win64-Shipping.exe`: `4ED48419012931D0FD90F651A9BD24518D0F16839C7851C053BBEAFA2F3D49C0`
  - `SM2\Content\Paks\pakchunk0-WindowsNoEditor.pak`: `992E1D7467102E0FE8FFC81B773363764173696AE250D859D21948CC1BA1F5A4`

## 1. UE4SS & Native Hook Verification
- UE4SS v4.0.0 (`dwmapi.dll`) initialized cleanly under `SM2.exe -windowed -ResX=1280 -ResY=720` with `bUseUObjectArrayCache = false`.
- All 6 native UFunction hooks registered (`UE4SS.log`):
  - `/Script/SM2.SM2HealthComponent:ApplyDamage` (`true`)
  - `/Script/SM2.SM2HealthComponent:ApplyPercentageDamage` (`true`)
  - `/Script/SM2.SM2HealthComponent:ApplyDelayedDamage` (`true`)
  - `/Script/SM2.SM2HealthComponent:ForceKill` (`true`)
  - `/Script/SM2.JumpComponent:DecreaseRemainingJumps` (`true`)
  - `/Script/SM2.SM2PlayerCharacter:RefreshTotalMoveSpeed` (`true`)

## 2. Live Runtime Feature Verification (`/Game/SM2/Maps/01_Forest/L_01_Forest_Master`)
Because the automated verification host session runs on a locked Windows desktop where hardware `SendInput` events cannot be dispatched into the foreground window, `RegisterKeyBind` calls loaded cleanly at startup while gameplay feature checks were invoked through the temporary `dev.lua` action trigger (`_G.SM2_TRAINER.ACTIONS`) in the live 3D level:

- **F1 God Mode + F9 Full Heal**:
  - `max=80.0`, `hp0=80.0`, God ON -> `GetIsInvulnerable()=true`, injected `ApplyDamage(25.0)` blocked (`hp_after_25_god=80.0`, `god_blocked=0->1`).
  - God OFF -> `GetIsInvulnerable()=false`, `ApplyDamage(25.0)` dropped HP to `55.0`; `F9` Full Heal restored HP to `80.0`.
- **F2 Add Crystals**:
  - PlayerState debug spawn in `L_01_Forest_Master` began at `(999999, 999999)`; pressing `F2` incremented currency to `(1009999, 1000049)` (`+10,000` soft / `+50` hard), confirmed visibly on both trainer footer and in-game top-right counter (`live_3d_coexist.png`).
- **F4 Unlimited Jump & Air Dash**:
  - Jump ON -> `MaxJumps=99`, `RemainingJumps=99`, `bIsCheating=true`, calling `DecreaseRemainingJumps()` kept `RemainingJumps=99` (`jump_resets=0->1`); Jump OFF -> restored `MaxJumps=2`.
- **F5 Move Speed**:
  - Baseline `MaxWalkSpeed=545.0` scaled cleanly through `2x=1090.0` -> `3x=1635.0` -> `1.5x=817.5` -> `OFF=545.0`.
- **F6 World Item ESP**:
  - Projected up to 24 nearest crystals, Big Crystals, Green Stones, and collectibles cleanly in 3D space (`esp_count=611..626` nearby world candidates observed; screen-space clustering de-overlap added and verified).
- **F8 No Overheat & Max Signature**:
  - Confirmed `ShootComponent` valid and `SignatureComponent:CanUseAbility()=true`.
- **F11 HUD Toggle & Visual Layout**:
  - Confirmed panel collapse/expand (`hud=true -> false`) via PrintWindow captures (`vi_title.png`, `vi_main_menu.png`, `vi_options_menu.png`, `live_3d_coexist_fixed.png`) showing zero overlap against left-aligned game menus and top-right currency HUDs.

## 3. Honest Limitations / Untested Paths
- `L_01_Forest_Master`'s starting area had `alive_enemies=0` (`OpenLevel` into challenge map `L_D01_Master` closed because challenge sublevels require in-level flow triggers). Therefore **F7 One-Hit Kill** and **F10 Kill Nearby Enemies** HP reductions were verified at the hook/component level only, not against a live spawned `SM2EnemyBase` in combat.
- **F3 Unlimited Crystals** floor logic (`< 99999 / < 999`) did not need to top up during `OpenLevel` because `L_01_Forest_Master` debug `SM2PlayerState` initialized at `999,999`.
- Physical keyboard `F1`–`F11` presses were not exercisable directly through the locked host desktop (mouse clicks / `PostMessage(WM_KEYDOWN)` menu inputs worked on UMG widgets; `RegisterKeyBind` registrations succeeded without error).

## 4. Coexistence & Packaging Checks
- Tested alongside `Smurfs2-Vietnamese-v1` (`pakchunk99-WindowsNoEditor_P.pak`) both in live runtime gameplay and in an automated two-order sandbox install/uninstall matrix (`0` leftover files, vanilla hashes unchanged).
