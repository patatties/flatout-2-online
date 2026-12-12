# Overdracht: stand van de proef

Stand: 12 december 2026. Lees eerst `CLAUDE.md`, dan `docs/PLAN.md`, dan dit.

**Kort:** het spel start op de achtergrond en twee kopieen op een pc rijden samen een LAN-race. Via Steam werkt er nog niets, en er is nog geen versie om uit te brengen.

## Spelbestanden

- Bron: de GOG offline installer (`setup_flatout_2_1.0_(26697).exe` plus `-1.bin`), met geldige handtekening van GOG. Origineel niet wijzigen.
- Uitgepakt met innoextract 1.9 (zip-SHA-256 `6989342c9b026a00a72a38f23b62a8e6a22cc5de69805cf47d68ac2fec993065`, gecontroleerd): `innoextract --gog --output-dir <werkmap>\gog <installer>`. De installer is niet uitgevoerd.
- Werkkopie op de laptop: `C:\flatout2work` (zie Testen). De oude werkkopie staat op `W:\flatout2-online-werk`. Schrijf niet in de gelinkte bestanden: dat wijzigt `gog` mee.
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

Werkmap op de laptop: `C:\flatout2work` met `gog`, `run-a`, `run-b` (hardlinks naar `gog` plus eigen `Savegame` met een profiel) en `bin`. De scripts in `spike/` zijn kopieen van die in de werkmap en gebruiken die vaste paden.

- `start.ps1`: stopt eigen testkopieen en start A en B buiten beeld.
- `lan.ps1`: A maakt een LAN-spel, B zoekt en doet mee.
- `race.ps1`: daarna kiezen beide een auto, B is klaar, A start en geeft gas.
- `sheet.ps1 <map>`: zet de schermafdrukken naast elkaar. `go.ps1 <a|b> <sec> "cmd;cmd"`: losse opdrachten.
- `cmd.txt` in de spelmap: `key <hex>`, `down/up <hex>`, `text`, `wait <ms>`, `shot`.

Resultaat 12 december 2026: `race.ps1` geeft een race met twee spelers op een pc. A rijdt weg (66 km/u); B ziet zichzelf op plaats 2 en A verder op het kaartje. Niet getest: een hele race uitrijden, twee verschillende pc's, meer dan twee spelers.

## Volgende stappen

1. Dezelfde pakketten via Steam Networking (AppID 480), met virtuele adressen per SteamID. Een echte test vraagt twee Steam-accounts op twee pc's.
2. Daarna de stappen 2 t/m 7 van `docs/PLAN.md`.
