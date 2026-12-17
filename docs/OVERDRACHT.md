# Overdracht: stand van de proef

Stand: 12 december 2026. Lees eerst `CLAUDE.md` (verwijst naar `W:\GamesDev\AGENTS.md`), dan `docs/PLAN.md`, dan dit.

**Kort:** twee kopieen op een pc rijden samen een race, via LAN en via een nagebootste Steam-verbinding. Met echte Steam (Spacewar) start het spel en wordt een lobby gemaakt en teruggevonden. Een race tussen twee Steam-accounts is nog niet getest, en er is nog geen release. Alles zit in een enkele `.exe`; daaruit rijden twee kopieen samen een race.

## Spelbestanden

- Bron: de GOG offline installer (`setup_flatout_2_1.0_(26697).exe` plus `-1.bin`), met geldige handtekening van GOG. Origineel niet wijzigen.
- Uitgepakt met innoextract 1.9 (zip-SHA-256 `6989342c9b026a00a72a38f23b62a8e6a22cc5de69805cf47d68ac2fec993065`, gecontroleerd): `innoextract --gog --output-dir <werkmap>\gog <installer>`. De installer is niet uitgevoerd.
- Werkmap: `W:\GamesDev\flatout-2\work` (zie Testen). Oude werkkopieen en de GOG-installer zelf staan in `W:\GamesDev\_oud\flatout-2\`. Schrijf niet in de gelinkte bestanden: dat wijzigt `gog` mee.
- `FlatOut2.exe`: 2.990.080 bytes, gebouwd 29-09-2006, SHA-256 `612C6C45D6E675B11751FEDB3A11D7674FA381CDA1921EC852073464C3D5BA20`. Dit is de grootte die de mods van gaycoderprincess eisen. Niet ingepakt, vast basisadres 0x400000, dus vaste adressen zijn bruikbaar.
- Verder `fo2a/b/c.bfs`, `patch1.bfs`, `filesystem`, `patch`.

## Gevonden in de exe (uit de disassembly)

- Opties: `-host`, `-join`, `-join_timeout`, `-password`, `-num_players`, `-private_addr`, `-public_addr`, `-setup`, `-binarydb`, `-bedit`, `-exportstats`. De precieze schrijfwijze van de waarden is nog niet getest. Ze lijken geschikt voor TwoFly.
- Namen van scriptfuncties: `CreateLanSession`, `StartSearchLanSessions`, `CreateGameSpySession`, `StartSearchGameSpySessions`, `JoinCurrentSession`, `JoinSessionFromCommandLine`. Eventnaam: `EVENT_FIND_SESSIONS_COMPLETED`.
- Netwerk: `WS2_32.dll`, met `sendto` in 0x502250, `select` in 0x502270 en `WSASendTo`/`WSARecvFrom`. LAN-zoeken gebruikt waarschijnlijk 255.255.255.255 (0x5024B0). Poorten in `options.cfg` van de eerdere installatie: 23756 en broadcast 23757.
- Geen `CreateMutex` of `FindWindow` in de imports. Twee instanties naast elkaar werken.
- Opstarten: 0x450BA0. Berichtenlus: 0x4514xx. Die lus wacht als het spel niet actief is: `[esi+38h]` komt van WM_ACTIVATEAPP, `[esi+3Ch]` van WM_SIZE.

## De spike (`spike/`)

- `build.cmd <uitvoermap>` bouwt `hook.dll` en `run.exe` (x86, Visual Studio 2022 Build Tools).
- `run.exe <spelmap> <hook.dll> <seconden> [argumenten]` start het spel onderbroken, laadt de hook en stopt het spel na de tijd. Logboek: `spike.log` in de spelmap.
- De hook maakt het spel stil (nep-waveOut), zet het venster buiten beeld zonder het actief te maken, forceert venstermodus, houdt DirectInput leeg, blokkeert GameSpy-adressen en logt het netwerkverkeer.

Geleerd:
- FMOD crasht op 0x44F4E3 als er geen geluidsapparaat is. Daarom zet de hook de uitvoer op waveOut (patch op 0x619E33).
- Direct3D 9 (HAL) werkt niet op een verborgen bureaublad: `D3DERR_NOTAVAILABLE` in een losse test op een RTX 4080. Daarom een venster buiten beeld.

- "Unable to hook keyboard": het spel stopt met een (onzichtbaar) foutvenster als `SetWindowsHookEx` 0 teruggeeft. De hook geeft daarom een nep-handle en bewaart de toetsfunctie van het spel. Zo stuurt een test toetsen zonder het toetsenbord van de gebruiker te raken; ook het rijden loopt via die functie.
- D3D9 wisselt na `CreateDevice` de functietabel van het apparaat. Daarom wordt `Present` op de aanroepplek onderschept (0x5A6180).
- Introfilms: 0x4C8520 wordt overgeslagen.

## Twee kopieen op een pc

- `FO2_LOOP=n` (n = 2 t/m 5): het spel ziet zichzelf op 10.77.0.n, op de draad is dat 127.0.0.n. Broadcasts gaan naar de andere kopieen. Het spel slaat 127.0.0.1 over (0x5026D9). Deze vertaallaag is ook de basis voor virtuele adressen via Steam.
- Verkeer: UDP met kenmerk `FO14`, poort 23756 (spel) en 23757 (zoeken), overlapped I/O in een eigen netwerkthread.
- De speler-id is het MAC-adres uit `GetAdaptersInfo`. De host weigert een tweede speler met dezelfde id (0x4F3560, gezien als "This game session is no longer available"). Met `FO2_LOOP` krijgt elke kopie daarom een eigen adres. Voor Steam moet de id ook uniek zijn per speler.

## Testen

Werkmap: `W:\GamesDev\flatout-2\work` met `gog`, `run-a`, `run-b` (hardlinks naar `gog` plus eigen `Savegame` met een profiel) en `bin`. De scripts in `spike/` zijn kopieen van die in de werkmap en gebruiken die vaste paden.

- `start.ps1`: stopt eigen testkopieen en start A en B buiten beeld.
- `lan.ps1`: A maakt een LAN-spel, B zoekt en doet mee.
- `race.ps1`: daarna kiezen beide een auto, B is klaar, A start en geeft gas.
- `sheet.ps1 <map>`: zet de schermafdrukken naast elkaar. `go.ps1 <a|b> <sec> "cmd;cmd"`: losse opdrachten.
- `cmd.txt` in de spelmap: `key <hex>`, `down/up <hex>`, `text`, `wait <ms>`, `shot`.

Resultaat 12 december 2026: `race.ps1` geeft een race met twee spelers op een pc. A rijdt weg (66 km/u); B ziet zichzelf op plaats 2 en A verder op het kaartje. Niet getest: een hele race uitrijden, twee verschillende pc's, meer dan twee spelers.

## De Steam-laag (`spike/steam.h`)

- Elke speler krijgt een virtueel adres 10.77.h.l, berekend uit de SteamID. Op de draad is dat 127.77.h.l; daar luistert per speler en poort een socket die pakketten via ISteamNetworkingMessages doorgeeft. Het spel gebruikt zijn eigen UDP-code.
- Zoeken in het LAN-menu gaat ook naar de hosts van gevonden lobby's (kenmerk `game=flatout2-online`). Het antwoord van een host is een broadcast en gaat naar alle bekende Steam-spelers.
- Of er een spel openstaat, blijkt uit een eigen zoekvraag aan het spel (elke 2 s); dan wordt de lobby gemaakt, en anders gesloten.
- De speler-id (MAC-adres) komt uit de SteamID.
- Steam start pas na `CreateDevice`. Eerder crasht `gameoverlayrenderer.dll` daarin.
- `FO2_STEAM=1` is echte Steam en heeft een 32-bits `steam_api.dll` naast `hook.dll` nodig (niet in de repo). `FO2_STEAM=fake` met `FO2_LOOP=n` vervangt Steam door UDP op deze pc. `FO2_LOBBY`: 2 openbaar (standaard), 1 vrienden, 3 onzichtbaar.

Getest op 12 december 2026:
- `race.ps1 -steam fake`: race met twee spelers, ongeveer 33 pakketten per seconde per richting.
- `steam1.ps1`: een kopie met echte Steam, onzichtbare lobby gemaakt en na ongeveer 4 s teruggevonden in de zoeklijst.

Niet getest: pakketten via Steam tussen twee accounts, twee pc's, meer dan twee spelers, een hele race, en de overlay in beeld.

Let op bij de testscripts: na ongeveer 15 s op het titelscherm raakt de eerste toets soms kwijt. Daarom tellen de scripts vanaf de start van het spel.

## De ene .exe

- Bouwen: `build.cmd <bin> <icoon.ico>`, leg `steam_api.dll` en `d3dx9_30.dll` in `<bin>`, dan `pack.ps1` (staat alleen lokaal in `W:\GamesDev\flatout-2\repack\`, niet op GitHub) `-Game <gog-map> -Bin <bin> -Out "FlatOut 2 Online.exe"`. Het icoon komt uit de GOG-bestanden (`goggame-1207660523.ico`). De uitvoer is prive.
- Indeling (`pack.h`): starter in de eerste 4 MB (ruimte voor latere updates), daarna de spelbestanden, de kleine programmadelen, de tabel en een voet. Boven 4 GB weigert `pack.ps1`.
- De grote `.bfs`-bestanden worden nooit uitgepakt. `vfs.h` laat het spel ze rechtstreeks uit de `.exe` lezen. Het spel controleert eerst met `FindFirstFile` of een bestand bestaat; ook dat wordt afgevangen.
- Uitgepakt naar `Documenten\My Games\FlatOut 2\bin` (ongeveer 6 MB): `FlatOut2.exe`, `hook.dll`, `steam_api.dll`, `d3dx9_30.dll`. Saves en instellingen staan in `...\Savegame`, het logboek is `FlatOut2Online.log`. `FO2_HOME` kiest een andere map.
- Zonder `FO2_TEST` draait de speelstand: gewoon beeld, geluid en bediening, met Steam aan. Met `FO2_TEST=1` is het stil, buiten beeld en zonder echte invoer.
- Versie: `version.h`, getekend door `menu.h`. Het nummer verdwijnt tijdens een race (`[0x8E8424]` is dan niet 0).
- Test: `one.ps1` in `W:\GamesDev\flatout-2\repack\` (twee kopieen uit de ene `.exe`, race via nep-Steam).

Niet getest: de speelstand zelf (beeld, geluid, echte bediening), een pc zonder eerdere installatie, en terug naar het menu na een race.

## Menuscripts en "Unlock everything" (`spike/lua.h`)

- De menu's zijn Lua 5.1-scripts uit de `.bfs`-bestanden. Ze komen allemaal langs `lua_load` (`0x5B53B0`). De hook leest een script daar in zijn geheel en kan het aanpassen. `FO2_DUMPLUA=1` schrijft alle scripts naar `<map>\lua\NNNN.lua`; de namen staan in het logboek. Die scripts zijn van het spel en horen niet in de repo.
- Een script praat met de hook via `loadstring("", "=fo2 <bericht>")`.
- De optie staat in Options, Game options, en wordt bewaard als `[Game] UnlockEverything` in `FlatOut2Online.ini` in de map van het spel onder My Games. Standaard uit.
- Aan: `IsCarLocked`, `IsLevelLocked`, `IsClassLocked`, `IsSubClassLocked`, `IsCupLocked` en `IsEventLocked` antwoorden overal "niet op slot", dus ook in de carriere. De sloten in de save blijven staan. Wat je met de optie aan koopt of wint, wordt wel gewoon bewaard.
- Multiplayer geeft van zichzelf al 40 auto's en alle banen vrij, ook als ze in de carriere op slot zitten. Alleen de vijf stuntauto's ontbraken buiten de stunts. Met de optie aan zijn alle 45 auto's kiesbaar. De lobby zette een stuntauto daarna weer terug; ook dat is aangepast, ook voor medespelers die de optie uit hebben ("same as host").
- De losse levels "Test" en "Garage Test Track" zijn geen racebanen en staan er bewust niet bij.

## Automatisch bijwerken (`spike/update.h`)

- Elke start vraagt `https://github.com/patatties/flatout-2-online/releases/latest/download/checksums.txt` en `FlatOut2Online-update.txt` op (tot en met v0.1.3 de oude naam `flatout2-online`; GitHub stuurt die door) (hooguit enkele seconden wachten). `update.txt` bevat de versie en de SHA-256 van `FlatOut2Online-update.bin`; de SHA-256 van `update.txt` en `update.bin` wordt tegen `checksums.txt` gecontroleerd. Klopt er iets niet, dan wordt niets geinstalleerd. Alleen een hogere versie wordt opgehaald.
- De `.bin` bevat de starter zonder spelicoon en `hook.dll`, samen ongeveer 0,4 MB. Geen spelbestanden. Het icoon neemt de update over uit de bestaande `.exe`.
- Een draaiende `.exe` kan zichzelf niet overschrijven. De nieuwe starter draait daarom even vanuit `My Games\FlatOut 2\bin\starter.exe`, schrijft `hook.dll` in een vrije reserveplek (op 2 MB of 3 MB in de `.exe`) en daarna pas de starter. Een starter gebruikt alleen de plek met zijn eigen versie, dus een update die afbreekt voor de starter aan de beurt is, laat de oude versie werken. Valt de stroom uit tijdens het schrijven van de starter zelf (een fractie van een seconde), dan moet de `.exe` opnieuw gekopieerd worden. Na een gelukte update ruimt de starter `bin\starter.exe` (en de tijdelijke bestanden) op.
- Kan de `.exe` niet geschreven worden (alleen-lezen of in gebruik), dan zet het hulpje de nieuwe starter en `hook.dll` in `My Games\FlatOut 2\cache\` en meldt dat in `update.log`. De volgende start ziet de nieuwere versie in de cache en start die starter; die gebruikt `cache\hook.dll` en leest de spelbestanden uit de bestaande `.exe`. `cache\manifest.txt` bewaart de versie en hashes.
- Mislukt het (geen internet, kapotte download, verkeerde checksum), dan start de oude versie. Logboek: `update.log`. Uitzetten: `[Update] Auto=0` in `FlatOut2Online.ini`.
- `--update-only`: bijwerken zonder te starten en zonder vensters. Code 0 = actueel of bijgewerkt (ook via de cache), 1 = mislukt, 2 = uitgezet. De aanroep wacht tot het hulpje klaar is en geeft diens echte uitslag terug. Omdat de oude `.exe` nog draait, hernoemt het hulpje hem tijdelijk naar `.old`, kopieert hem terug en werkt de kopie bij; de volgende start ruimt de `.old` op. `version.txt` bevat de geinstalleerde versie. Al deze bestanden staan in `My Games\FlatOut 2`.
- `steam_api.dll` en `d3dx9_30.dll` zitten niet in de update.
- Getest met een lokale webserver (`FO2_UPDATE_URL`, werkt alleen samen met `FO2_TEST`): geen release, gelukt, twee updates na elkaar, verkeerde checksum (`update.txt` en `update.bin`), alleen-lezen met cache, `--update-only` die wacht op de uitslag, kapotte download, geen server, uitgezet. Niet getest: een echte release, en bijwerken op een netwerkschijf.

Repo: `patatties/flatout-2-online` (heette tot 13 december 2026 `flatout2-online`). Het Steam-lobbykenmerk blijft `game=flatout2-online` (`steam.h`), voor oude versies en TwoFly.

Release maken (door de release-agent): versie in `version.h` ophogen, `build.cmd`, daarna `release.ps1 -Bin <bin> -Out <map>`. Maak een gewone release (geen prerelease) met tag `vX.Y.Z` en precies de twee bestanden uit `<map>`.

## Breedbeeld (`spike/wide.h`, vanaf v0.1.3)

Het spel kent alleen 4:3 en rekte alles uit. Nu wordt niets meer uitgerekt; alles rekent met `g_k` = hoeveel breder dan 4:3 (3440x1440: 1,79). Bij 4:3 of smaller verandert er niets.

- **Resolutie:** standaard die van het bureaublad. Vast instellen in `FlatOut2Online.ini`: `[Display] Width=`, `Height=`. Oude, uitgerekte beeld terug: `[Display] Stretch=1`.
- **3D:** hoogte blijft, links en rechts komt er beeld bij. Beeldhoek wordt op drie plekken gemaakt: 0x551970, 0x4C9F63 en 0x4CBDFD.
- **2D:** alles gaat door de verzamelfunctie 0x5AB5D0 (`Quads`) en wordt daar naar het 4:3-midden teruggebracht. Uitzonderingen in de race: vlakken over de volle breedte blijven breed, en wat buiten het 4:3-beeld wacht wordt verborgen. Het baankaartje tekent zichzelf (0x4C7119).
- **Plek in de wereld:** naampjes boven auto's (0x473D8A), zon (0x596960) en schittering (0x597028) houden hun echte plek, via een merkteken van +100000 op x.
- **Buiten de race** (menu's, laden, filmpjes): zwarte balken, getekend bij Present.
- **Fout in het spel zelf:** regelafbreking in meldingen overschreef de eerste letter als het eerste woord te breed was ("OK#START RACE" op 1440 hoog), hersteld op 0x4965B8.
- **Testen:** `FO2_TEST=1` en `FO2_RES=3440x1440` doet alsof het scherm die stand kent. `trace` in `cmd.txt` (`spike/trace.h`) schrijft alle Direct3D-aanroepen van een beeldje en wie elk 2D-vlak tekent naar `trace.txt`.
- **Getest:** 3440x1440, 2560x1440 en 1920x1080 (menu's, race alleen, race met twee kopieen). Niet getest: echt volledig scherm op een ultrawide monitor, split-screen, derby en stunts.

## Volgende stappen

1. Speelstand door Peter laten proberen.
2. Race tussen twee Steam-accounts op twee pc's.
3. Eerste release via de release-agent, zodat het bijwerken echt werkt. Daarna de rest van `docs/PLAN.md`.
