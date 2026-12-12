# FlatOut 2 Online: analyse en plan

Stand: 12 december 2026. Nog niets gebouwd; de game is niet gestart en het origineel is niet gewijzigd.

## Wat er staat (gemeten)

- Europese versie met patch 1.2 (`Readme_v1.2_patch.htm`, `patch1.bfs`), samen ongeveer 3,1 GB, vooral `fo2a.bfs` en `fo2b.bfs`.
- `flatout2.exe`: 5.761.024 bytes, niet ondertekend, SHA-256 `73CDD928...CF7`. De code is ingepakt: alle secties hebben afwijkende namen en de eerste is leeg op schijf. Spelcode en netwerkcode zijn daardoor niet uit het bestand te lezen.
- `flatout2.7z` bevat een andere `flatout2.exe` (6.782.976 bytes, 7 juli 2006).
- `protect.dll/.exe/.drv` zijn van de kopieerbeveiliging StarForce (Protection Technology).
- Netwerk: Winsock (`WS2_32.dll`). `options.cfg` noemt poort 23756 en broadcastpoort 23757. Of dat UDP is, is nog niet gemeten.

## Wat er al bestaat (uit bronnen, niet zelf getest)

- De Steam-versie (AppID 2990) kreeg in 2024 weer online spel via OpenSpy, plus Workshop. Volgens de maker van een OpenSpy-fix is die exe versleuteld.
- De GOG-versie is DRM-vrij; multiplayer alleen via LAN.
- Mods van gaycoderprincess, waaronder Chloe Online (client-server, tot 127 spelers), eisen v1.2 met een exe van 2.990.080 bytes. Onze exe is dat niet. Of de GOG-exe dat wel is, is niet bevestigd.
- ZolikaPatch: OpenSpy, breedbeeld, split-screen.

## Keuze 1: de basis-exe

We omzeilen StarForce niet en pakken de ingepakte exe niet uit. Voorstel: de GOG-versie als basis. Eerste stap daarna: grootte en hash controleren.

## Keuze 2: waar releases staan

Automatisch bijwerken zonder GitHub-login vereist publieke releases. Voorstel: repo publiek, met alleen onze eigen code. Spelbestanden komen nooit in de repo of in een release.

## Bouwplan

1. **Net-spike.** Eigen DLL haakt in op de Winsock-aanroepen. LAN blijft direct; voor Steam krijgt elke speler een virtueel adres en gaan de pakketten via Steam Networking (Spacewar, AppID 480). Doel: twee spelers in een race. Dit is het grootste risico, dus dit komt eerst.
2. **Lobby-browser.** Steam-lobby's verschijnen in de bestaande multiplayerlijst van het spel, zodat het menu origineel blijft. Lobby's krijgen een kenmerk `game=flatout2-online`, omdat AppID 480 gedeeld wordt.
3. **Menu.** Klein versienummer in het hoofdmenu.
4. **Stateless.** Saves, instellingen en logs naar `Documenten\My Games\FlatOut 2\`.
5. **Verpakking en update.** Vanwege de omvang een `.exe` plus `.bin`. De update haalt alleen ons mod-deel op, controleert de hash en vervangt het in-place, met terugval op de oude versie.
6. **TwoFly.** `--update-only` (exitcodes 0/1/2), `-host lan|steam`, `-who all|friends|private`, `-name`, `-join lan:<ip>|steam:<id>`, volgens de afspraken in gamesdev-tracker.
7. **Release** via de aparte release-subagent.

Testen gebeurt met twee instanties op de achtergrond, zonder geluid en zonder invoer over te nemen. Spelen via Steam tussen twee pc's vraagt een tweede Steam-account.
