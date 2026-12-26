# Windows QA checklist — Qt 6.12.1 MinGW 64-bit

This environment has no Qt. EXE was not produced.

## Build
1. Install Qt 6.12.1 MinGW 64-bit.
2. Set QTDIR.
3. Run tools/windows/build-release.bat
4. Run tools/windows/deploy.bat
5. Copy the whole build-release folder to a clean Windows machine.

## Checks
- Splash shows logo, "FKGames Pack Studio başlatılıyor...", progress bar.
- Main window 1440x900, centered.
- Six themes apply instantly and persist.
- Turkish/English switch persists.
- Help menu has Discord: FKGamesOfficial -> https://discord.gg/wsTXZMfReQ
- Project name placeholder is Proje Adı.
- Type 2 open, list, extract, create.
- .fkgames open, list, extract, create.
- No AES / Type 0-1-3-6 claim in the UI.
