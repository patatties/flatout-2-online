# FlatOut 2 Online

Mod/modernisering van FlatOut 2 met online spelen via LAN en Steam.

Hieronder staan de programmeerregels van Peter. Ze gelden voor de coördinator en voor alle threads en (sub)agents.
`CLAUDE.md` en `AGENTS.md` hebben dezelfde inhoud: wijzig ze altijd samen.

## Werkwijze

- **De coördinator coördineert.** Hij ontwikkelt niets zelf en zoekt zelf niets uit, behalve heel korte, snelle dingen. Al het grotere werk gaat naar subagents, zodat de coördinator bereikbaar blijft voor Peter terwijl zij werken.
- **Kies een model dat bij de taak past**, voor zover de usage limits dat toestaan. Is een taak te pittig, geef hem dan aan een subagent met een sterker model.
- **Releases** worden gemaakt door een losse release-subagent. Die heeft de autorisaties om alles te releasen.
- **Ontwikkelwerk gebeurt in `OneDrive\GamesDev`**, in een eigen map die de agent daar voor zichzelf aanmaakt. Voor dit project is dat deze map: `OneDrive\gamesdev\flatout2-online-claude`. Andere mappen in `GamesDev` zijn van andere agents of projecten.

## Issues en verzoeken

- **gamesdev-tracker:** monitor **ieder uur** de issues in de repo `patatties/gamesdev-tracker` en pak op wat voor dit project relevant is.
- **TwoFly** is de centrale launcher. Verzoeken die TwoFly bij dit project indient, moeten worden verwerkt. TwoFly kijkt zelf ook naar de gamesdev-tracker.

## Testen

- Testruns waar Peter niet bij betrokken is, draaien zelfstandig op de achtergrond: **zonder geluid** en **zonder muis of toetsenbord te grabben**. Peter moet ongestoord kunnen doorwerken op de ontwikkelserver.
- **Altijd in een venster** (windowed) en op de achtergrond, nooit schermvullend.
- Vang in testruns nooit het echte toetsenbord of de echte muis van het ontwikkelstation af. Geef testinvoer rechtstreeks aan het spel door.

## Eisen aan mods en builds

- **Versienummer:** toon het versienummer van de mod klein ergens in het hoofdmenu, voor troubleshooting en testen.
- **Auto-update:** mods en exe's die in publieke repo's worden bijgehouden, updaten automatisch bij het starten. Games waar we aan werken en die we modden, passen nieuwe releases van hun GitHub-repo automatisch toe.
- **Eén executable:** games waar we aan werken, packen we voor privédoeleinden samen in één `.exe`, zodat ze makkelijk mee te nemen zijn. Ook die `.exe` houdt zichzelf actueel: bij een nieuwe release werkt hij het bestaande bestand ter plekke bij.
- **Te groot voor één `.exe`?** Maak dan een `.exe` en een `.bin`, waarbij de `.bin` de overige onderdelen bevat.
- **Icoon:** elke `.exe` die we maken, krijgt het relevante icoon (`.ico`) van de game.
- **Stateless exe's:** games die naar één `.exe` worden gerepackt zijn stateless. Game-instellingen en andere stateful informatie worden opgeslagen in de gebruikersprofielmap, onder `Documenten\My Games\`.

## Beeld

- **Moderne resoluties en framerates:** moderniseer games zodat ze goed omgaan met moderne resoluties (ook breedbeeld) en hoge framerates.

## Online spelen

- **Moderniseer met courante LAN- en Steam-communicatie.** Spelen via internet moet via Steam makkelijk zijn.
- **De interface past bij hoe het spel altijd al was.**
- **Steam-fallback:** is een game niet of lastig op Steam te krijgen, of niet Steam-native, gebruik dan Spacewar (AppID 480).
- **Lobby-browser:** voeg er een toe, zodat mensen lopende games makkelijk kunnen vinden als een game succesvol wordt.
