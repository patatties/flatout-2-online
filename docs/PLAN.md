# FlatOut 2 Online: analyse en plan

Stand: 12 december 2026. Er is een eerste proefopzet (`spike/`), nog geen werkende online-versie.

## Basis: de GOG-versie (besloten)

Peter heeft de DRM-vrije GOG-versie aangeleverd. De eerdere exe was ingepakt en er stonden StarForce-bestanden bij; die beveiliging omzeilen we niet. De GOG-exe is v1.2, leesbaar, en 2.990.080 bytes: precies wat de bestaande mods eisen. Details staan in [OVERDRACHT.md](OVERDRACHT.md).

## Repo: publiek (besloten)

Automatisch bijwerken zonder GitHub-login vereist publieke releases. De repo bevat alleen onze eigen code. Spelbestanden komen nooit in de repo of in een release.

## Wat er al bestaat (uit bronnen, niet zelf getest)

- De Steam-versie (AppID 2990) kreeg in 2024 weer online spel via OpenSpy, plus Workshop. Volgens de maker van een OpenSpy-fix is die exe versleuteld.
- De GOG-versie is DRM-vrij; multiplayer alleen via LAN.
- Mods van gaycoderprincess, waaronder Chloe Online (client-server, tot 127 spelers), eisen v1.2 met een exe van 2.990.080 bytes. De GOG-exe heeft die grootte; de mods zelf zijn nog niet getest.
- ZolikaPatch: OpenSpy, breedbeeld, split-screen.

## Bouwplan

1. **Net-spike.** Eigen DLL haakt in op de Winsock-aanroepen. LAN blijft direct; voor Steam krijgt elke speler een virtueel adres en gaan de pakketten via Steam Networking (Spacewar, AppID 480). Doel: twee spelers in een race. Dit is het grootste risico, dus dit komt eerst.
2. **Lobby-browser.** Steam-lobby's verschijnen in de bestaande multiplayerlijst van het spel, zodat het menu origineel blijft. Lobby's krijgen een kenmerk `game=flatout2-online`, omdat AppID 480 gedeeld wordt.
3. **Menu.** Klein versienummer in het hoofdmenu.
4. **Beeld.** Moderne resoluties en breedbeeld, met goede beeldhoek, HUD en menu's, en hoge framerates. Eerst meten of physics, timers en het netwerkverkeer van de framerate afhangen, ook met twee spelers op verschillende framerates. Aanwijzingen: ZolikaPatch (breedbeeld) en onze eigen metingen.
5. **Stateless.** Saves, instellingen en logs naar `Documenten\My Games\FlatOut 2\`.
6. **Verpakking en update.** Een enkele `.exe` zonder losse bestanden ernaast (besloten door Peter). Alles samen is 3,08 GB en blijft onder de 4 GB-grens van Windows; alleen als dat niet meer past, komt er een `.bin` bij. Het inpakken en de update werken (zie `OVERDRACHT.md`); er is nog geen release. De update haalt alleen ons mod-deel op, controleert de hash en vervangt het in-place, met terugval op de oude versie. De `.exe` krijgt het icoon van FlatOut 2, bij het bouwen uit de eigen spelbestanden gehaald; het icoon komt niet in de publieke repo.
7. **TwoFly.** `--update-only` (exitcodes 0/1/2), `-host lan|steam`, `-who all|friends|private`, `-name`, `-join lan:<ip>|steam:<id>`, volgens de afspraken in gamesdev-tracker.
8. **Release** via de aparte release-subagent.

Testen gebeurt met twee instanties in een venster op de achtergrond, zonder geluid en zonder invoer over te nemen. Spelen via Steam tussen twee pc's vraagt een tweede Steam-account.
