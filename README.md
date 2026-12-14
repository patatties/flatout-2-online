# FlatOut 2 Online

Mod voor FlatOut 2 (GOG-versie 1.2): online spelen via LAN en Steam (Spacewar, AppID 480), breedbeeld zonder uitrekken, "Unlock everything", versienummer in het hoofdmenu en automatisch bijwerken via de GitHub-releases van deze repo.

Geen spelbestanden in deze repo. De mod is een starter plus `hook.dll` (`spike/`), gebouwd met `spike\build.cmd <uitvoermap> [icoon.ico]` (Visual Studio 2022 Build Tools, x86).

- Stand en technische details: `docs/OVERDRACHT.md`
- Plan: `docs/PLAN.md`
- TwoFly-manifest: `twofly.json`. `entry` is nu de ene `.exe` (`FlatOut 2 Online.exe`): de starter werkt alleen ingepakt met de spelbestanden; een losse starter voor vanilla + mod bestaat nog niet.
- Een release bevat `FlatOut2Online-update.txt` en `FlatOut2Online-update.bin` (alleen eigen code), gemaakt met `spike\release.ps1` door de release-agent.

## Opdrachtregel-opties (TwoFly)

Vanaf 0.2.0. Geef ze aan `FlatOut 2 Online.exe`. Hoofdletters maken niet uit. Waarden met spaties tussen aanhalingstekens. Het spel zelf ziet deze opties niet; de mod handelt ze af.

**Hosten**: het spel slaat de menu's over, laadt het eerste profiel en landt als host in de wachtkamer (lobby). De host hoeft alleen een auto te kiezen en op Start te drukken.

| Optie | Waarden | Standaard |
|---|---|---|
| `-host lan\|steam` | `lan`: alleen LAN, er komt geen Steam-lobby. `steam`: LAN-spel plus een Steam-lobby (Spacewar 480, `game=flatout2-online`) die TwoFly's JOIN-lijst toont. | - |
| `-who all\|friends\|private` | Steam-lobbytype: `all` openbaar, `friends` alleen vrienden, `private` alleen op uitnodiging (staat in geen enkele lijst). Bij `lan` genegeerd. | `all` |
| `-name <naam>` | Naam van het spel in de zoeklijst en de lobby. Max. 60 tekens; `"` en `\` vallen weg. In het spel zelf alleen gewone letters (ASCII). | profielnaam |
| `-password <wachtwoord>` | Alleen spelers met hetzelfde `-password` komen erin (LAN en Steam). Lobby krijgt `pw=1`. Wordt nooit gelogd. | geen |
| `-mode race\|derby\|stunt` | Soort spel. | `race`, of wat bij `-track` hoort |
| `-track <baan>` | Naam (bv. `"Downtown 2"`, spaties/tekens tellen niet mee) of nummer uit `levels.bed` (bv. `14`). Past de baan niet bij `-mode`, dan de eerste baan die wel past. | eerste baan van de modus |
| `-cars any\|derby\|race\|street` | Autoklasse. Bij `stunt` altijd de stuntauto's. | `any` |
| `-laps <n>` | Race: rondes 1-10. Derby: minuten, afgerond op 6, 9, 12 of 15. Stunt: genegeerd. | baan-standaard (4) / 6 min |
| `-max <n>` | Maximaal aantal spelers, 2-8. | 8 |

Banen per modus:
- race: Timberlands 1-3, Pinegrove 1-3, City Central 1-3, Downtown 1-3, Water Canal 1-3, Desert Oil Field, Desert Scrap Yard, Desert Town, Midwest Ranch 1-3, Farmlands 1-3, Riverbay Circuit 1-3, Motor Raceway 1-3, en de arena's Figure of Eight 1-2, Triloop Special, Speedbowl, Sand Speedway, Crash Alley, Speedway Left, Speedway Right, Speedway Special.
- derby: Gas Station Derby, Parking Lot Derby, Skyscraper Derby, Derby Bowl 1-3, plus de arena's hierboven.
- stunt: High Jump, Bowling, Ski Jump, Curling, Stone-Skipping, Ring of Fire, Field Goal, Royal Flush, Basketball, Darts, Baseball, Soccer.

**Meedoen**: het spel gaat meteen naar de zoeklijst, zoekt alleen het doel en doet mee zodra het gevonden is.

| Optie | Waarden |
|---|---|
| `-join lan:<ip>[:poort]` | IPv4-adres van de host. De poort mag erbij maar wordt genegeerd (het spel gebruikt altijd 23756/23757). `-join <ip>` mag ook. Steam staat dan uit. |
| `-join steam:<id>` | Lobby-id uit de Steam-lijst (of de SteamID64 van de host). |
| `-password <wachtwoord>` | Nodig als de lobby `pw=1` heeft. |

Lukt hosten of meedoen niet (geen profiel, geen spel gevonden binnen ongeveer 30 s, spel vol, verkeerd wachtwoord), dan blijft het gewone multiplayer-scherm staan. De reden staat in `Documenten\My Games\FlatOut 2\FlatOut2Online.log` (regels met `twofly:`).

**Overig**

| Optie | Waarden |
|---|---|
| `-unlock 1\|0` | "Unlock everything" aan of uit, alleen voor deze keer (de instelling in `FlatOut2Online.ini` blijft). Met 1 zijn in multiplayer alle 45 auto's te kiezen. Omgevingsvariabele `FO2_UNLOCK=1\|0` doet hetzelfde; `-unlock` wint. |
| `--update-only` | Alleen bijwerken, niet starten, zonder vensters. Exitcode 0 = actueel of bijgewerkt, 1 = mislukt, 2 = updates staan uit. |

Voorbeelden:

    "FlatOut 2 Online.exe" -host steam -who friends -name "Peter's race" -track "Downtown 2" -laps 3 -max 6 -unlock 1
    "FlatOut 2 Online.exe" -host lan -mode derby -password geheim
    "FlatOut 2 Online.exe" -join steam:109775241234567890 -password geheim
    "FlatOut 2 Online.exe" -join lan:192.168.1.20

**Steam-lobbygegevens** (naast `game=flatout2-online`, `proto=1`, `owner=<SteamID64>`): `name`, `ver` (mod-versie), `map` (baan), `mode` (`Race`, `Derby`, `Stunt`), `cars` (`Any`, `Derby`, `Race`, `Street`, `Stunt`, `Same as host`), `laps` (alleen bij race), `players`, `max`, `pw` (`1` of `0`) en `state` (`open` of `racing`). Ze worden bijgewerkt zodra er in de wachtkamer iets verandert. Tijdens de race blijft de lobby staan met `state=racing`. Ook een spel dat via het menu wordt gehost krijgt deze gegevens.

Versie zonder te starten: `Documenten\My Games\FlatOut 2\version.txt`.
