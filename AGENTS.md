# FlatOut 2 Online

De basisregels staan in **`C:\DEV\GamesDev\AGENTS.md`**. Lees en volg die eerst. `CLAUDE.md` en `AGENTS.md` hebben dezelfde inhoud: wijzig ze altijd samen.

## Waar alles staat

- Gamemap: `C:\DEV\GamesDev\flatout-2\`
  - `mod\` = deze repo, `patatties/flatout-2-online` (de enige GitHub-repo voor deze game, publiek).
  - `repack\` = buildscripts van de ene `.exe` (`pack.ps1`, `one.ps1`). **Alleen lokaal** (git zonder remote), nooit naar GitHub: alles met spelbestanden blijft prive.
  - `work\` = spelbestanden (`gog\`), testkopieen, test-homes (`home-a/b/u`), builds en testscripts. Buiten git.
- Eindproduct: `OneDrive\Games\Games\FlatOut 2 Online.exe`.
- Saves en instellingen: `Documenten\My Games\FlatOut 2\`. Tests gebruiken `FO2_HOME` met een map in `work\`, nooit de echte My Games.
- Stand en technische details: `docs/OVERDRACHT.md`. Plan: `docs/PLAN.md`.
- Het Steam-lobbykenmerk `game=flatout2-online` (`spike/steam.h`) blijft zo, ook al heet de repo nu anders: oude versies en TwoFly zoeken erop.

## Regels van Peter voor dit project (aanvulling op C:\DEV\GamesDev\AGENTS.md)

- **Versienummer klein in het hoofdmenu** (`spike/version.h`, getekend door `spike/menu.h`).
- **Tests stil op de achtergrond:** windowed, zonder geluid, zonder muis of toetsenbord te grabben (`FO2_TEST=1`; invoer via `cmd.txt` rechtstreeks naar het spel). Peter moet ongestoord kunnen doorwerken.
- **Releases alleen via de release-agent.** Andere agents maken geen tags of releases.
- **Auto-update:** de `.exe` werkt zichzelf bij het starten bij vanaf de laatste GitHub-release van deze repo (`spike/update.h`).
