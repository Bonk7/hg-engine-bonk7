# BonkHG

Deze handleiding beschrijft de wijzigingen op de branch `bonkhg` van [Bonk7/hg-engine-bonk7](https://github.com/Bonk7/hg-engine-bonk7/tree/bonkhg). Het is een HeartGold-enhancement met aangepaste wilde encounters en trainerteams in Johto en Kanto, geïnspireerd op Storm Silver. Er zijn geen levelcaps.

## Lokaal bouwen op Linux of WSL

Als je bestaande clone op `bonkhg` staat en `origin` naar de fork wijst, volstaat na iedere update:

```sh
git pull --ff-only
make -j3
```

Open na **Done. See output test.nds** het bestand `test.nds` uit deze repository. De build maakt of herstelt zelf de lokale Python-omgeving en haalt zo nodig de nitrogfx-submodule op. Je hoeft geen venv te activeren, geen losse Python-pakketten te installeren en geen gegenereerde bestanden uit de cloud te kopiëren.

### Eenmalige installatie

- Gebruik een Git-clone. Controleer met `git remote -v` of `origin` naar de fork wijst en met `git branch --show-current` of je op `bonkhg` staat. Ga zo nodig naar die branch met `git switch bonkhg`.
- Plaats je eigen schone Amerikaanse HeartGold-ROM met gamecode `IPKE` als `rom.nds` in de hoofdmap. Bewaar je bestaande saves en de originele ROM apart. Git levert de basis-ROM niet mee.
- Op Debian, Ubuntu en Ubuntu onder WSL installeer je eenmalig de systeempakketten. Installeer ook een actuele stabiele Rust-toolchain via [rustup](https://rustup.rs/) en zorg dat `cargo --version` werkt. De eerste build downloadt tools en Python-pakketten en heeft daarvoor internet nodig.

```sh
sudo apt update
sudo apt install build-essential git libpng-dev cmake pkg-config python3 python3-venv gcc-arm-none-eabi binutils-arm-none-eabi libnewlib-arm-none-eabi curl
```

Voor andere systemen staan de installatie-instructies in de [upstream README](../README.md). Als je bij een bestaande clone toch een oude build of foutmelding krijgt, controleer eerst de branch en de naam van het ROM-bestand. `make clean` gevolgd door `make -j3` maakt de afgeleide ROM-data opnieuw. De bron-ROM en emulator-saves vallen buiten deze opruimactie. Bij een fout in de build is de eerste foutmelding meestal het nuttigst. `Error 2` onderaan meldt alleen dat een stap eerder is mislukt.

## Praktische testroute

Gebruik DeSmuME of melonDS met twee emulatorprofielen of afzonderlijke savebestanden. Start één **Normal game** voor verhaal en regressies en één **Debug menu** voor snelle controles. Sla in het spel zelf op vóór een belangrijke test. Laad bij een andere ROM-build de normale in-game save via **Continue**. Emulator-savestates bevatten ook code en geheugen van de oude ROM.

### 1. Nieuwe save en eerste badge

| Test | Zo controleer je het |
| --- | --- |
| Debugopt-in | Kies in de slaapkamer de gewenste modus. Open buiten het spelermenu met **X**, druk op **SELECT** en vergelijk beide saves. Alleen op de debugsave verschijnt het menu. |
| Zoekfuncties | Zoek op een deel van een itemnaam, zoals `SHINY`, en op een deel van een soortnaam, zoals `PIKA`. Geef één item en één Pokémon en controleer tas, team en gekozen level. Voeg een badge toe en controleer de Trainer Card. Badge-toekenning verandert geen verhaalvlaggen. |
| Warps en snelle winst | Kies **Warp to town**. Controleer aankomst, wandelen en in- en uitlopen van een gebouw, bijvoorbeeld bij Violet en daarna in Kanto. Tijdens de gevechtskeuze geeft **L+A** op de debugsave een directe overwinning. Test op de normale save ook dat deze combinatie geen overwinning geeft. |
| Wilde encounters en trainers | Speel Route 30, Route 31 en Sprout Tower. Vergelijk soorten, levels en teams met de Pokédex-gids en de trainerdata. Herhaal halverwege Johto, rond de League en in Kanto. Test gras, water, hengel en verschillende dagdelen waar die relevant zijn. |
| Verhaal-Mega | Spreek Elm bij de ingang van Sprout Tower, versla Sage Li en meld je terug. Controleer **Mega Quest Log**, **Mega Ring** en **Beedrillite**. Spreek Falkner vóór en na Elms opdracht. Laat Beedrill de steen vasthouden en activeer Mega Evolution in het aanvalsmenu. |

### 2. Pokémon Center, route en gevecht

| Feature | Test en verwacht resultaat |
| --- | --- |
| Center-diensten | Loop naar de drie voormalige linkbalies boven in het Center. Links vind je training, EV’s, IV’s, Box Link en eieren. In het midden vind je Move Reminder en Egg Moves. Rechts staan Team Exp. Share, gevechtsinstellingen, Mega Evolution en kleding. Bij de League zijn teamdiensten en aanvallen samengevoegd aan de linkerbalie. De verpleegster geneest en de Shiny Trial heeft een eigen NPC. |
| Training en statbewerking | Train een Pokémon onder het getoonde doellevel. Gebruik Move Reminder om eventueel gemiste zetten te leren. Verplaats de selectie met **omhoog/omlaag** en schuif met **links/rechts**. Gebruik **L/R** voor grotere stappen, **X** om de gekozen stat te wissen en **Y** om alle waarden te wissen. Met **A** pas je de wijzigingen toe en met **B** annuleer je ze. Controleer 252 per stat en 510 totaal. Na de Champion kun je hetzelfde doen voor IV's, tot 31 per stat. |
| Move Reminder en Exp. Share | Laat een vergeten zet gratis terugleren. Zet team-Exp. Share aan/uit, win een gevecht en vergelijk de ervaring van een Pokémon die niet heeft meegevochten. Sla op en laad de instelling opnieuw. |
| Egg Moves | Kies **Egg Moves** bij de middelste balie in een Pokémon Center. Selecteer een Pokémon en bekijk type, categorie, kracht, nauwkeurigheid, PP en beschrijving met de D-pad. Een aangeleerde zet kost ₽500. Annuleren kost niets. Een Pokémon met vier zetten gebruikt het normale vervangscherm. Controleer ook annuleren en een Pokémon zonder nieuwe Egg Moves. De Training-pagina in de Pokédex verwijst naar de medewerker. |
| Mega Stone Box | Zodra je een Mega Ring of een Mega Stone bezit, verschijnt de **Mega Stone Box** bij **Key Items** als je de tas opent. Kies **Use** om je stenen te bekijken of aan een Pokémon te geven. Met **B** ga je terug naar de tas. **Mega** en **SELECT** blijven beschikbaar als snelkoppeling. |
| Box Link | Haal het sleutelitem bij de linkerbalie. Open buiten een Center de box vanuit de tas. Sla Story, Catching en Training op, verplaats teamleden naar de box en laad een preset. Probeer ook een preset met een ontbrekend teamlid of een teamlid met Mail. Een mislukte wissel laat het team intact. |
| Hergebruik van Repel | Gebruik een Repel en loop tot het effect afloopt. Bevestig het aanbod om hetzelfde type opnieuw te gebruiken en controleer de voorraad. |
| Field HMs en rematches | Probeer een geschikte veldactie met de juiste HM en badge, zonder de zet aan een teamlid te leren. Bel vervolgens een rematchcontact buiten het oorspronkelijke tijdvenster. De gewone voortgangsvoorwaarden gelden nog. |
| Nature Mints en abilities | Controleer een gewone Poké Mart bij 3 badges voor Mints en Ability Capsule en bij 8 badges voor Ability Patch. Gebruik ze op een geschikte Pokémon en controleer stat- of abilitywijziging. |
| Fokken | Haal het eerste ei op bij de Day Care op Route 34. Laat daarna opnieuw een ei ontstaan en haal het op bij de linkerbalie in het Center. Controleer ook het kortere uitbroeden en het gesprek bij een vol team. |
| Gevechtsinstellingen | Open **Options** en wijzig de keuzes met links en rechts. De instellingen gelden direct en worden meegenomen wanneer je opslaat. De aparte instelling **Battle pace** verkort bepaalde tekstpauzes en routineanimaties. **Type hints** toont de multiplier op de aanvalsknop, bijvoorbeeld ×0,5, ×1, ×2 of ×4. Een immuun doelwit toont **No effect**. Bij verschillende uitkomsten in een dubbelgevecht staat er **Varies**. Selecteer een aanval en druk op **START** voor uitleg onderaan het menu. |
| Battle Information | Tik boven **Fight** op **Battle Information** of druk op **Y**. Bovenaan staan de actieve tegenstanders elk op een eigen regel met hun type-iconen. Daaronder staan de zeven statwijzigingen van de geselecteerde Pokémon en het weer. Wissel met **links/rechts** of **Next mon** tussen actieve Pokémon. Tik op het gedragen item of druk op **A** voor de beschrijving. Met **B** of **Back** keer je terug zonder een beurt te gebruiken. |
| Vanginformatie | Vecht tegen een al gevangen wilde soort. Controleer de melding en bekijk de Quick Ball in de gevechtstas op beurt één en daarna. De omschrijving geeft aan of de situatiebonus actief is. |
| Vangstbeheer | Vang een gewone wilde Pokémon. Na de bijnaamvraag verschijnen **Summary**, **Send to Box** en **Put in team**. Probeer zowel vrije als volle teamplekken. Kies bij zes leden wie naar de box gaat en controleer beide Pokémon. Test Mail of Seal Capsule op het te vervangen teamlid. |

### 3. Pokédex en evoluties

Houd de combinatie ingedrukt terwijl je een soortentry opent. Blader in de gidsen met **L/R**. De gewone entry toont de bediening.

| Invoer | Weergave |
| --- | --- |
| SELECT | Evolutievoorwaarden, inclusief alternatieven voor ruilen |
| SELECT+X | Gedetailleerde vindplaatsen voor deze soort |
| SELECT+Y | Soortprofiel met stats, abilities en learnsetinformatie |
| SELECT+X+Y | Encountergids van de huidige route, met methode, levels en gevangen status |
| SELECT+START | Training met EV-opbrengst, level-up, TM/HM, egg moves en tutor-moves met locatie of vereisten |
| SELECT+L+R | Oorspronkelijke soortbeschrijving |

Controleer de gewone area-markers en de gedetailleerde gids met een soort die je net op die route hebt gevangen. Test een single-player ruilevolutie, bijvoorbeeld Kadabra met een Linking Cord. Gebruik voor item- of soortspecifieke alternatieven de evolutiegids.

### 4. Mega-journal en teams

- Open het log vanuit **Key Items**. Controleer het actieve tabblad, de groene Completed-lijst, paginering en de standaard alfabetische volgorde. Druk op **R** voor sorteren op naam, gebied of beloning. De blauwe balk toont het aandeel afgeronde quests en het percentage.
- Open met **A** een verborgen quest voor de locatiehint en een ontdekte of voltooide quest voor het doel, de beloning en het itemicoon. Met **B** keer je terug naar de lijst.
- Test één opdracht per type bij de eigen questgever. Ruil een Oran Berry voor Heracronite in Ilex Forest, vecht tegen de leerling met Mega Scizor bij Kurt thuis of open het Bellsprout-onderzoek in het ruilhuis van Violet City. De reddingsoefening tegen Mega Feraligatr begint in het zuidwestelijke huis van Cherrygrove. De 67 locaties staan in de [lijst van questgevers](../data/mega_quest_locations.tsv). Test ook weigeren, ontbreken van het vereiste en opnieuw openen na voltooiing.
- Er zijn 91 stenen verdeeld over Elms verhaalbeloning, 23 eenmalige vondsten en 67 sidequests. Het log telt 68 quests inclusief Elm. Voor de volledige locaties en opdrachten zie [vindplaatsen](../data/mega_stone_pickups.tsv) en [sidequests](../data/mega_stone_quests.tsv). De drie vroege vondsten staan op Sprout Tower 3F, langs Route 32 en in Union Cave B1F.
- Voor 25 sterkere Mega Stones staan er langere proeven in het logboek. Johto-proeven vragen vier tot acht Johto-badges. De geselecteerde postgameproeven openen na de Champion. Elk van deze gevechten heeft vier of vijf Pokémon en eindigt met de bijbehorende Mega. Bekijk het logboek voor de vereisten en test dezelfde opdracht vóór en na het behalen ervan.
- Onder **Milestone rewards** haal je na iedere vijf quests drie Rare Candies of drie Heart Scales op, afwisselend. Bij iedere tien komt daar één Shiny Ball bovenop. Bewaar een save bij 4 en 9 quests, voltooi er nog één, haal het pakket op en controleer dat opnieuw ophalen niets dubbel geeft.
- Test één boss en één gewone trainer zonder **L+A** tot minstens één aanval is gekozen. Er zijn 66 aangepaste bossvarianten en 40 gewone trainerteams met een Mega. William in het National Park heeft Mega Raichu, Union Cave B1F heeft Mega Kangaskhan en Wade gebruikt Mega Beedrill in een latere rematch. Rayquaza gebruikt Dragon Ascent voor Mega Evolution.

### 5. Champion en postgame

| Feature | Test en verwacht resultaat |
| --- | --- |
| Champion-ontgrendelingen | Gebruik een save waarop je de League echt hebt gewonnen. Controleer IV-bewerking, de Shiny Trial en de onderzoeksopties in de Ruins of Alph. Een via debug toegekende badge vervangt de Champion-overwinning niet. |
| Shiny Trial | Praat met de aparte NPC. Er zijn drie gevechten zonder automatisch herstel tussen de rondes. Eerst Morty of Jasmine, dan Koga of Karen en als laatste Lance of Blue, met hun rematchteams. Drie overwinningen geven één Shiny Ball. Je kunt de trial herhalen. |
| Shiny Ball | Test een geldige worp op een gewone wilde Pokémon. De vangst slaagt gegarandeerd en de gevangen Pokémon is shiny. Bekijk dit in Summary en na opslaan en herladen. |
| Statische legendaries | Controleer de aura bij aanvang van fase 1 en open met Y Battle Information. Alleen de legendary krijgt eenmalig +1 Attack, Defense, Sp. Atk, Sp. Def en Speed, vóór abilities zoals Intimidate. Accuracy en Evasion blijven gelijk. Fase 2 heeft geen startboost. Versla eerst fase 1, controleer dat je terugkeert naar het veld en sla op vóór je zelf fase 2 start. Test soft reset, vluchten en opnieuw uitdagen. Beide fasen gebruiken 31 IVs per stat en een soortspecifieke verdeling van 252/252/6 EVs. Fase 2 gebruikt de gewone shinykans van 1 op 512. De nieuwe grens geldt ook voor bestaande Pokémon, waardoor sommige alsnog shiny worden. |
| Ruins of Alph en Arceus | Na de Champion geeft de onderzoeker toegang tot Regirock, Regice en Registeel. De drie vangsten openen Regigigas. Arceus opent wanneer alle andere reguliere soorten in de uitgebreide nationale Pokédex gevangen zijn. Test de afwijzing met een ontbrekende soort vóór je een volledige save gebruikt. De beschikbaarheid van alle soorten in één normale playthrough is nog niet volledig geverifieerd. |

De statische proeven omvatten Articuno, Zapdos, Moltres, Mewtwo, Suicune, Lugia, Ho-Oh, Latias, Latios, Kyogre, Groudon, Rayquaza, de drie Regis, Regigigas en Arceus.

## Regresstests en bronbestanden

Controleer ook **Continue**, Center in/uit in Violet City, een gewone route na een warp, een verlaten menu en meerdere Pokédex- en questlogpagina's. Roze dialoogpijltjes mogen na het sluiten van een menu niet blijven hangen. Controleer bij een bug de commit, emulatorversie, locatie en handelingen en bewaar zo mogelijk een normale in-game save van vlak ervoor.

| Onderdeel | Bron |
| --- | --- |
| Wilde encounters en trainerteams | [Encounters.c](../data/Encounters.c), [Trainers.c](../data/Trainers.c) |
| Evolutievoorwaarden | [Evolutions.c](../data/Evolutions.c) |
| Mega-combinaties en quests | [mega_stones.inc](../include/mega_stones.inc), [build_mega_research.py](../scripts/build_mega_research.py), [questlogscript](../data/scr_seq/mega_quest_log.inc) |
| Gevechtsregressies | [Battle test README](../data/battle_tests/README.md). Bouw deze in een aparte clone met `make AUTO_TEST=Y -j3` en start op Linux met `SDL_VIDEODRIVER=dummy scripts/run_tests.sh -j 3`. |
| Resultaten per functie | [BonkHG regressiecontrole](BONKHG_QA.md) geeft per functie de uitgevoerde controles en de open testgevallen. |
| Eerdere build- en emulatorchecks | [QOL_PROGRESS.md](../QOL_PROGRESS.md) beschrijft de ontwikkelgeschiedenis, inclusief tijdelijke implementaties die later zijn vervangen. |


## Operation Aftershock

Na de Pokémon League start je dit Kanto-verhaal bij de agent in de lobby van Silph Co. in Saffron City. De agent stuurt je naar de Lavender Radio Station. Versla daar de infiltrant met Mega Houndoom en volg zijn aanwijzing naar de westelijke trap van Seafoam Islands B3F.

Giovanni vecht met zes Pokémon op level 76–80, waaronder Mega Kangaskhan en Heatran. Keer na je overwinning terug naar Silph Co. voor het Silph-pakket met 1 Shiny Ball, 1 Ability Patch, 5 Rare Candies en 3 Heart Scales. Een nederlaag laat je het gevecht opnieuw proberen. Als de tas vol is, kun je de resterende items later ophalen. Heb je de Ability Patch al in een oudere versie opgehaald, dan kun je de andere items alsnog krijgen.

Als een bestaande build bij de gevechtsintro blijft hangen, gebruik dan `make -W rom.nds -j3` om opnieuw te beginnen vanaf de schone basis-ROM.

## Vroege ruilen in Johto

| Locatie | Geef | Krijg | Waar je de gevraagde Pokémon vindt |
| --- | --- | --- | --- |
| Cherrygrove, huis ten zuidwesten van het Center | Sentret | Surskit | Route 29, overdag of in de ochtend |
| Violet City, noordwestelijk huis | Kricketot | Numel | Route 31, in de ochtend of overdag |
| Azalea Town, huis van Kurt | Sandshrew | Snubbull | Union Cave 1F |
| Goldenrod City, huis van de Friendship Checker | Drowzee | Swinub | Route 34 |

Elke ruil kan één keer. Je krijgt een basisevolutie op het level van de Pokémon die je inlevert, met gemiddelde IV’s, de gewone level-up-moves en zonder vastgehouden bonusitem.

In de routegids (SELECT+X+Y) blader je met L/R. Houd ook A ingedrukt bij het openen van de gewenste pagina om de soort te volgen. Sluit de Pokédex en gebruik de aangegeven methode op die route. De zoeker gebruikt uitsluitend soorten in de actuele encountertabel, inclusief tijdstip en hengel. Na de ontmoeting vervalt de selectie.

**Union Cave – de echostenen.** Zoek de slapende Onix in de oostelijke nis op B1F. Laat de drie stenen klinken in de volgorde van de inscriptie. Na winst of vangst krijg je één Metal Coat. Bij vluchten kun je terugkomen. Met een volle tas blijft de beloning beschikbaar.

## Ace Trainers op de routes

Op elk van de 47 genummerde routes in Johto en Kanto staat één Ace Trainer. Spreek de trainer aan om de prijs te horen en kies Yes om te vechten. Je kunt ook later terugkomen. De sterkste Pokémon draagt hetzelfde item dat je kunt winnen. Na verlies kun je het opnieuw proberen. Als je tas vol zit na winst, kun je de prijs later bij dezelfde trainer ophalen.

| Route | Tegenstander | Sterkste Pokémon | Prijs |
| --- | --- | --- | --- |
| 29 | Bea | Sentret, Lv. 5 | Oran Berry |
| 31 | Mira | Bellsprout, Lv. 9 | Miracle Seed |
| 38 | Hugh | Magneton, Lv. 29 | Magnet |
| 28 | Tor | Tyranitar, Lv. 70 | Stone Plate |

De volledige lijst met locaties, teams en prijzen staat in [route_aces.def](../data/route_aces.def).

**Routepaspoort.** Houd SELECT+START+X vast wanneer je een soortentry opent. Blader met L/R door de routes. Het paspoort toont per Ace Trainer of het gevecht beschikbaar is, de prijs klaarligt of je die al hebt opgehaald. Het leest dezelfde voortgang als het gesprek met de Ace Trainer, ook in bestaande saves.

**Veldwerk in Mt. Mortar en de Whirl Islands.** Spreek de veldonderzoekers bij de ingang aan. In Mt. Mortar volg je het trainingspad naar een houten bord op de bovenverdieping voor een Expert Belt. In de Whirl Islands lees je op B1F de waterstand op een bord af voor Mystic Water. Meld je bevinding bij dezelfde onderzoeker. Een volle tas stelt het ophalen van de beloning uit.

**Vangkansen en volgen.** Houd bij een Pokédex-beschrijving SELECT+X vast en blader met L/R. Het percentage geeft de basiskans op deze soort zodra je via de getoonde methode een ontmoeting krijgt. Radio, zwermen en andere bijzondere omstandigheden staan op aparte pagina's. Houd ook A vast wanneer je een pagina met `A: Track` op de genoemde route opent. De routezoeker controleert bij het spelen of de soort op dat moment via je gekozen methode beschikbaar is.

**Route Ace-revanches.** Na je eerste League-overwinning dagen Bea (Route 29), Hugh (Route 38) en Jules (Route 15) je opnieuw uit zodra je hun eerste prijs hebt opgehaald. Je ziet de revanche en de nieuwe prijs in het Routepaspoort. De teams bestaan uit zes Pokémon en bereiken respectievelijk level 56, 59 en 64.

**Reisdagboek.** Houd L ingedrukt wanneer je Pokégear kiest in het spelersmenu. Het dagboek bewaart aanwijzingen voor grotuitdagingen en brieven van de Route Aces. Kies een aanwijzing om die bij te lezen of bovenaan vast te zetten. De links naar Regional Event Quests en Mega Stone Research openen de bestaande logboeken.

**Excursies met Falkner en Morty.** Na de lokale Gym-overwinning kun je een bericht lezen bij de ingang van Sprout Tower of Burned Tower. Volg de aanwijzing naar het bord op de volgende verdieping en spreek de Gym Leader daar aan. In het optionele dubbelgevecht vecht hij aan jouw kant. Falkner geeft een Sharp Beak en Morty een Spell Tag. Als je tas vol zit, kun je terugkomen voor de prijs. Het reisdagboek houdt de volgende stap bij.

## Wilde Pokémon-sporen

Nieuwe aanwijzingen verschijnen in je reisdagboek zodra je de persoon langs de route aanspreekt. Lees de houten borden met **A**, volg de sporen en kies zelf of je de wilde ontmoeting start. Vang of versla de Pokémon om de beloning te krijgen. Na vluchten blijft de ontmoeting beschikbaar. Met een volle tas kun je de beloning later op de vindplaats ophalen.

| Route | Aanwijzing | Wilde ontmoeting | Beloning |
| --- | --- | --- | --- |
| 38 | Volg de afgepelde stengels naar het westen. Leg één Oran Berry neer om de Pokémon te lokken. | Farfetch’d, Lv. 28 | Leek |
| 45 | Lees vanaf Dark Cave de borden langs de brug naar het oosten. | Gligar, Lv. 40 | Razor Fang |
| 12 | Lees de vloedlijn bij de oostelijke steiger en volg de krassporen naar het zuiden. | Kingler, Lv. 55 | Shell Bell |
| Dark Cave, ingang bij Route 31 | Volg de krassen langs het droge pad naar het bord bij de westelijke rotswand. | Dunsparce, Lv. 8 | Smoke Ball |

De vier Pokémon uit deze speurtochten hebben hun verborgen Ability, een bonusaanval en drie gegarandeerde IV's van 31. De overige IV's, Nature en shiny-kans volgen de gewone wilde ontmoeting.

| Pokémon | Verborgen Ability | Bonusaanval | Gegarandeerde IV's van 31 |
| --- | --- | --- | --- |
| Farfetch’d | Defiant | Leaf Blade | HP, Attack, Speed |
| Gligar | Immunity | Night Slash | HP, Defense, Speed |
| Kingler | Sheer Force | Liquidation | HP, Attack, Defense |
| Dunsparce | Rattled | Headbutt | HP, Attack, Sp. Def |

**A Rift in Time.** Praat met de shiny Grovyle ten westen van het altaar in Ilex Forest. Celebi kan hem vanaf het altaar terugsturen naar Temporal Tower. Na zijn vertrek krijg je TM161 (Leaf Blade). Heb je die TM al, dan krijg je een PP Max. Bij een volle tas bewaart Celebi je beloning. De voortgang staat in het reisdagboek.

**Team Rocket-outfit.** Kies eerst Ethan of Lyra zoals gebruikelijk. Bij het begin van je avontuur kies je hun gewone kleding of hun Team Rocket-uniform. Je kunt later wisselen via **Change outfit** bij de rechterbalie in een Pokémon Center. Het uniform gebruikt de bestaande sprites voor lopen, healen en saven. Andere animaties, zoals fietsen, surfen en vissen, gebruiken de standaardkleding. De vermomming bij de Radio Tower staat los van deze kledingkeuze.

### Dark Ball

De Dark Ball garandeert een vangst waar vangen is toegestaan. Alle zes IV’s worden 31.
Het aantal badges bepaalt het nieuwe level, ook als het wilde level hoger was.
De soort behoudt zijn eigen groeicurve, aanvallen, EV’s, nature en shiny-status.
De tas gebruikt het Dusk Ball-icoon en de opgeslagen Pokémon gebruikt de Dusk Ball.

| Badges | Eerste gymgevecht | Ace | Level |
| --- | --- | --- | --- |
| 0 | Falkner | Pidgeot | 15 |
| 1 | Bugsy | Scyther | 21 |
| 2 | Whitney | Miltank | 25 |
| 3 | Morty | Gengar | 30 |
| 4 | Chuck | Poliwrath | 35 |
| 5 | Jasmine | Steelix | 40 |
| 6 | Pryce | Piloswine | 39 |
| 7 | Clair | Kingdra | 48 |
| 8 | Lt. Surge | Electivire | 58 |
| 9 | Janine | Drapion | 59 |
| 10 | Erika | Roserade | 60 |
| 11 | Sabrina | Alakazam | 61 |
| 12 | Brock | Rampardos | 62 |
| 13 | Misty | Starmie | 62 |
| 14 | Blaine | Magmortar | 65 |
| 15 | Blue | Pidgeot | 69 |
| 16 | Alle badges | — | 100 |

In Johto geldt de verhaalvolgorde, in Kanto de oplopende ace-levels.
De volgorde waarin je zelf de badges haalt heeft geen invloed.
Controleer na een build de teams en de verpakte items met `python scripts/check_dark_ball.py`.

### Undercoverzaken van Team Rocket

Spreek de agent op de route aan. Bij het aannemen kiest het spel willekeurig één
van twee verdachten. De aanwijzing, de vermomming en het team horen bij elkaar.
Na een nederlaag of een bezoek aan een andere route blijft dezelfde verdachte
actief. Keer na winst terug naar de agent. Per zaak krijg je één Pokémon met
een voorwerp en één Dark Ball.

| Route | Zaak | Hoogste level Grunt | Geredde Pokémon | Voorwerp |
| --- | --- | --- | --- | --- |
| 33 | Vals alarm bij Union Cave | 17 | Houndour Lv. 15 | Charcoal |
| 37 | Ontvoering tussen de Apricorn-bomen | 25 | Riolu Lv. 22 | Soothe Bell |
| 48 | Illegale veerdienst | 35 | Lapras Lv. 32 | Mystic Water |
| 6 | Gestolen havengenerator | 56 | Magnezone Lv. 53 | Magnet |
| 7 | Valse vleugels bij Celadon | 57 | Flygon Lv. 54 | Dragon Fang |

Test ook door de verkeerde verdachte te spreken, een gevecht te weigeren en
de beloning met zes teamleden op te halen. Maak een plek vrij en spreek de
agent opnieuw. Als alleen de bal niet past, blijft alleen die klaarstaan.
Na voltooiing geeft de agent bij een volgend gesprek geen tweede beloning.

### Evolution Ball

Na vier badges verkopen de reguliere Poké Marts de Evolution Ball voor ₽7.500.
De vangkans is gelijk aan die van een Ultra Ball. Het icoon en de opgeslagen bal
gebruiken de Nest Ball. De evolutie gebeurt direct bij een succesvolle vangst,
vóór je de Pokémon inspecteert of naar een box stuurt. Level, aanvallen en
shiny-status blijven behouden. Een gevangen Pidgey wordt bijvoorbeeld Pidgeot.
Ook de tussenstap wordt in de Pokédex geregistreerd.

Bij meerdere geldige evoluties bepaalt de persoonlijkheid de tak. Geslachtsregels
blijven gelden. Nincada wordt Ninjask, zonder een tweede Pokémon te maken.
Kan de Pokémon niet verder evolueren, dan worden maximaal drie IV’s op 31 gezet.
De hoogste basisstats krijgen voorrang en al perfecte IV’s worden overgeslagen.

Controleer de verpakte tabellen met `python scripts/check_evolution_ball.py`.
Test een vangst met twee evoluties, een Eevee en een Pokémon zonder evolutie.
Controleer in Summary ook de naam en de Ability en probeer de Dark Ball opnieuw.
