# Overdracht: stand van de proef

Stand: 12 december 2026. Lees eerst `CLAUDE.md`, dan `docs/PLAN.md`, dan dit.

**Kort:** de spike bouwt en het spel start ermee, maar er is nog geen beeld getekend, geen menu gehaald en geen netwerkverkeer gezien. Niets hiervan is dus al een werkende online-versie.

## Spelbestanden

- Bron: de GOG offline installer (`setup_flatout_2_1.0_(26697).exe` plus `-1.bin`), met geldige handtekening van GOG. Origineel niet wijzigen.
- Uitgepakt met innoextract 1.9 (zip-SHA-256 `6989342c9b026a00a72a38f23b62a8e6a22cc5de69805cf47d68ac2fec993065`, gecontroleerd): `innoextract --gog --output-dir <werkmap>\gog <installer>`. De installer is niet uitgevoerd.
- Werkkopie staat op de schijf naast de installer in `W:\flatout2-online-werk`: `gog` (uitgepakt), `run-a` en `run-b` (hardlinks naar `gog` plus eigen `Savegame`), `bin` (gebouwde spike), `tools`. W: is een netwerkschijf. Schrijf niet in de gelinkte bestanden: dat wijzigt `gog` mee.
- `FlatOut2.exe`: 2.990.080 bytes, gebouwd 29-09-2006, SHA-256 `612C6C45D6E675B11751FEDB3A11D7674FA381CDA1921EC852073464C3D5BA20`. Dit is de grootte die de mods van gaycoderprincess eisen. Niet ingepakt, vast basisadres 0x400000, dus vaste adressen zijn bruikbaar.
- Verder `fo2a/b/c.bfs`, `patch1.bfs`, `filesystem`, `patch`.

## Gevonden in de exe (uit de disassembly)

- Opties: `-host`, `-join`, `-join_timeout`, `-password`, `-num_players`, `-private_addr`, `-public_addr`, `-setup`, `-binarydb`, `-bedit`, `-exportstats`. De precieze schrijfwijze van de waarden is nog niet getest. Ze lijken geschikt voor TwoFly.
- Namen van scriptfuncties: `CreateLanSession`, `StartSearchLanSessions`, `CreateGameSpySession`, `StartSearchGameSpySessions`, `JoinCurrentSession`, `JoinSessionFromCommandLine`. Eventnaam: `EVENT_FIND_SESSIONS_COMPLETED`.
- Netwerk: `WS2_32.dll`, met `sendto` in 0x502250, `select` in 0x502270 en `WSASendTo`/`WSARecvFrom`. LAN-zoeken gebruikt waarschijnlijk 255.255.255.255 (0x5024B0). Poorten in `options.cfg` van de eerdere installatie: 23756 en broadcast 23757.
- Geen `CreateMutex` of `FindWindow` in de imports. Twee instanties lijken dus mogelijk, maar dat is niet getest.
- Opstarten: 0x450BA0. Berichtenlus: 0x4514xx. Die lus wacht als het spel niet actief is: `[esi+38h]` komt van WM_ACTIVATEAPP, `[esi+3Ch]` van WM_SIZE.

## De spike (`spike/`)

- `build.cmd <uitvoermap>` bouwt `hook.dll` en `run.exe` (x86, Visual Studio 2022 Build Tools).
- `run.exe <spelmap> <hook.dll> <seconden> [argumenten]` start het spel onderbroken, laadt de hook en stopt het spel na de tijd. Logboek: `spike.log` in de spelmap; daarna om de 5 seconden `shotNN.bmp`.
- De hook maakt het spel stil (nep-waveOut), zet het venster buiten beeld zonder het actief te maken, forceert venstermodus, houdt DirectInput leeg, blokkeert GameSpy-adressen en logt het netwerkverkeer.

Geleerd:
- FMOD crasht op 0x44F4E3 als er geen geluidsapparaat is. Daarom zet de hook de uitvoer op waveOut (patch op 0x619E33).
- Direct3D 9 (HAL) werkt niet op een verborgen bureaublad: `D3DERR_NOTAVAILABLE` in een losse test op een RTX 4080. Daarom een venster buiten beeld.

## Waar het nu stopt

In runs van 60 en 70 seconden lukt `CreateDevice` (1280x1024, venster). Het logboek eindigt rond 1,7 s na `LoadLibrary user32.dll`. Daarna komt er geen `Present` en dus geen schermafdruk. WM_SIZE en WM_ACTIVATEAPP meesturen hielp niet. De oorzaak is onbekend. Na de run van 60 seconden was het venster van de gebruiker nog steeds actief.

Volgende stappen:
1. Werk met een kopie op een lokale schijf; alle runs waren vanaf de netwerkschijf, en of dat meespeelt is niet onderzocht.
2. Bepaal waar de hoofdthread staat (stack opvragen) in plaats van te gokken. Kijk ook of `Present` via een swapchain loopt, want die route wordt niet gehookt.
3. Haal het hoofdmenu en controleer dat met een schermafdruk.
4. Twee instanties: `run-a` met `-host`, `run-b` met `-join`, en het LAN-verkeer loggen.
5. Daarna hetzelfde verkeer via Steam Networking (AppID 480).
