# VesselDisplay 0.2.1 – Pelyr

Nästa prototyp för TRMNL OG (2-bit). Klockbilder och provat schema behålls. Fartygsdata hämtas som ett färdigt HTTPS-svar från Pelyr; strömlyssning på AISStream används inte.

## Installera i ditt fungerande Windows-projekt

1. Gör en kopia av hela projektmappen.
2. Kopiera paketets `src/main.cpp` och `src/ship_tracker.h` till projektets `src` och ersätt de gamla filerna. Kopiera också `platformio.ini` till projektets huvudmapp.
3. Behåll dina `src/clock_text.h`, `src/clock_assets.h`, `include/secrets.h` och `include/pelyr_ca.h`.
4. Kontrollera att secrets.h innehåller variabeln `PELYR_API_KEY` och att pelyr_ca.h innehåller `PELYR_CA`. Skicka inte nyckeln till chatten eller GitHub.
5. Välj Arkiv → Spara alla och bygg med Ctrl+Alt+B. Skicka eventuella felrader om det inte blir SUCCESS.
6. Vid SUCCESS: sätt displayen i installationsläge med BOOT, ladda upp med Ctrl+Alt+U och starta sedan utan BOOT. Första bilden kan dröja till nästa schemalagda uppdatering.

Python-skripten i tools är frivilliga hjälpverktyg och körs inte på displayen. Om du vill byta klockbilder följer du instruktionerna under ”Egna PNG-bilder” nedan.

## Beslut som införts

- Exakt cirkelradie 4 km runt 58.638306, 16.630469. En bredare hämtningsrektangel används enbart för att också kunna se fartyg som lämnat cirkeln.
- Högst två fartyg: närmast till vänster, näst närmast till höger. Övriga visningsbara fartyg räknas längst ner.
- AIS-navigationsstatus 1, ankrat, utesluts helt och räknas inte. Fart 0 knop är däremot en giltig uppgift och innebär inte i sig ankrat. Okänd navigationsstatus utesluter inte ett fartyg. Senast känd status behålls tills en ny giltig status kommer.
- En timmes sammanhängande vistelse, med ny vistelse efter ett observerat utträde och återkomst. Lägesbyte till/från ankrat nollställer inte vistelsen.
- Fartyg bevaras mellan dvalaperioder; frånvaro i ett API-svar behandlas inte som bevis på utträde.
- Saknade uppgifter och deras rubriker utelämnas. Saknat fartygsnamn ersätts med MMSI-numret. Nollvärden för fart och kurs bevaras.
- Mindre informationstext med svenska tecken och 42 pixlars radavstånd. Namnet är större, särskilt med ett fartyg. Långa namn och destinationer kapas med ellips utan att krympa typsnittet.
- Längd, bredd, fart, kurs och destination visas när de finns. Fartygstyp och djupgående får egna rader när de får plats. DWT, faktisk last, avgångshamn och avgångstid visas inte eftersom denna källa inte har gett oss dessa uppgifter. ETA utelämnas i denna version eftersom tillförlitligt årtal/aktualitet inte har fastställts.
- Klockrad, extra-fartygsnotering och full källangivelse har separata utrymmen. Alla källor i visade data anges. Källregistret cachas mellan dvalaperioder, uppdateras dagligen och hämtas vid nya källidentifierare.
- Små rasterikoner innanför kanterna: överkryssad anslutning till vänster för data-/nätverksfel, klockvarning till höger för utebliven ny NTP-synkronisering. Ingen avklippt AIS!/NTP?-text.
- Fyrgråtonsskärmen behåller 96 kB buffert, buffert före panelval och uttrycklig skrivning av båda bildplanen. Bufferten allokeras först efter HTTP-hämtningen för att ge mer minnesutrymme åt TLS/JSON.

## Schema och tidsbudget

Dagintervallet är fem minuter, natten 22–07 använder femton minuter. En minuts försprång behålls. Väckning planeras 70 sekunder före skärmuppdateringen. Wi-Fi, NTP och Pelyr delar en 60-sekundersbudget. Hämtningen avslutas så snart snapshots och nödvändiga källangivelser är klara; programmet behöver inte hålla nätverket igång i en minut. Radion stängs av och processorn använder lätt dvala under längre väntan till skärmuppdateringen.

TLS/HTTP har separata begränsade timeouter. Den hårda övre tidsgränsen måste fortfarande mätas på hårdvaran eftersom underliggande nätverksanrop kan blockera. RC-kalibrering och batterioptimering återstår. Vistelsetid och minsta fem minuter mellan uppdateringar använder en egen tidsräknare som läser RC-tid före NTP-korrigering och millis() under uppvaknandet.

## Egna PNG-bilder

Verktyget `tools/convert_clock_png.py` läser de 24 PNG-bilderna direkt. Filnamn:

- `top_00.png`, `top_05.png`, …, `top_55.png`: exakt 800 × 200 px.
- `hour_01.png` … `hour_12.png`: exakt 800 × 280 px. Timbilden inkluderar avslutande punkt.

Skapa mappen `clock-images/png` i ditt Windows-projekt och lägg bilderna där. Kopiera Python-verktyget till projektets tools-mapp. Kör från projektets huvudmapp:

```powershell
py -m pip install pillow
py tools/convert_clock_png.py
```

Det skapar `src/clock_assets.h`, med fyra nivåer och samma komprimeringsformat som det befintliga bildprogrammet. Befintlig fil säkerhetskopieras med tidsstämpel. Bilderna behöver inte ha exakt två bitars PNG-lagring: RGB/gråskala fungerar också. Transparens läggs mot vit bakgrund. Alla bilder måste ha rätt mått. Bygg och ladda upp som vanligt efter konvertering.

## Verifiering och begränsningar

Fartygsurvalet har datortestats för radie, ankrade fartyg, noll fart, de två närmaste i rätt ordning, tidsgräns, utträde/återkomst, ogiltiga positioner och full tabell. Layouten har ritats på datorn med bb_epaper och dess faktiska Roboto-typsnitt för ett/två fartyg, svenska tecken, långa namn, avsaknad av information och en/två rader attribution. Minneskontroll används i layouttestet. Förhandsvisningar finns i previews.

Det fullständiga ESP32-bygget och hårdvarutestet sker på din Windows-dator. HTTP-hämtning från displayen, slutlig läsbarhet på tre meter, batteritid och långtidsdrift är inte ännu verifierade för version 0.2.1. Datorns 0,25-sekundersprov är inte en garanti för samma tid på displayen.

Prototypgränser: 32 sparade fartyg, åtta källidentifierare och högst 32 kB för ett HTTP-svar. Trunkerat svar, full fartygstabell, för stort HTTP-svar eller källangivelse som inte kan visas fullständigt leder till klockläge med felikon; inget ofullständigt urval presenteras som komplett. Fartygsminne som fylls av långvarigt förlorade positioner behöver en senare lösning. Källa med saknad attribution visas inte.

Lokal konfigurering, batterivarning, RC-kalibrering och kompletterande fartygsregister är fortfarande kvar på arbetslistan. Vid kallstart utan tillförlitlig tid avbryts HTTPS-hämtningen tills NTP fungerar. Programmet uppfyller alltså ännu inte hela den slutliga specifikationen.

## Ändringar i 0.2.1

SVEA utesluts från visning och antal. Pelyrs kompletta källangivelse skalas till halva bredden och höjden jämfört med 0.2.0 och högerställs utan marginal mot nederkant och högerkant. Behåll befintliga clock_text.h, clock_assets.h, secrets.h och pelyr_ca.h.
