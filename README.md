# FlatOut 2 Online

Mod voor FlatOut 2 (GOG-versie 1.2): online spelen via LAN en Steam (Spacewar, AppID 480), breedbeeld zonder uitrekken, "Unlock everything", versienummer in het hoofdmenu en automatisch bijwerken via de GitHub-releases van deze repo.

Geen spelbestanden in deze repo. De mod is een starter plus `hook.dll` (`spike/`), gebouwd met `spike\build.cmd <uitvoermap> [icoon.ico]` (Visual Studio 2022 Build Tools, x86).

- Stand en technische details: `docs/OVERDRACHT.md`
- Plan: `docs/PLAN.md`
- TwoFly-manifest: `twofly.json`. `entry` is nu de ene `.exe` (`FlatOut 2 Online.exe`): de starter werkt alleen ingepakt met de spelbestanden; een losse starter voor vanilla + mod bestaat nog niet.
- Een release bevat `FlatOut2Online-update.txt` en `FlatOut2Online-update.bin` (alleen eigen code), gemaakt met `spike\release.ps1` door de release-agent.
