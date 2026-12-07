# Snake Core verification

- Target: Snake Core 1.6.1, Windows GOG build `59858667114583676` (game ID `1276268370`).
- Original game JAR SHA-256: `2C12F9AA1CBF875AFB4266086C651B625D99AE1A99155820E3107839CA99BB3C`.
- REA archive inventory evidence: `ev_6f7323f2cd5a35e8fbc6b6081689c989e84fe34e651dd30933214b39b5f81f52`. CFR and JDK bytecode disassembly identified gameplay and localization methods. The package builder validates the input JAR and verifies bytecode hook counts. The installer checks source and reconstructed class hashes.
- The bundled GOG launcher loaded the overlay and the Vietnamese resource bundle in a sandbox. The libGDX runtime harness drove the F-key handler using synthetic key states and verified F1 damage on/off, F2 +500 credits, F3 refill, F4 shield duration and ground pickup expiry, F5 velocity, F6 map rendering, F7 healing, and F12 bundle and glyph switching.
- The package installed and uninstalled against a sandbox copy, handled repeated install/remove calls, rejected a mismatched JAR, and restored the original launcher JSON byte for byte.
- The runtime test covers an opening mission and targeted state checks. It does not cover a full campaign or physical keyboard input.

## Repeat the runtime test

Install the package in a sandbox copy, set the working directory to that copied game folder, and use a disposable profile directory. With JDK 21, compile and run the harness using the paths below.

```powershell
javac --release 17 -encoding UTF-8 -cp 'Snake Core.jar' -d 'C:\Temp\SnakeCoreQA' 'C:\path\to\src\VerifyRuntime.java'
java '-Duser.home=C:\Temp\SnakeCoreQA\profile' '-Ddrake.snakecore.selftest=true' -cp 'C:\Temp\SnakeCoreQA;Drake-SnakeCore.jar;Snake Core.jar' VerifyRuntime 'C:\Temp\SnakeCoreQA\gameplay.png'
```
