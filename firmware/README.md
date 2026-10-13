# VesselDisplay: klocka och AIS, första kombinerade versionen

## Installera i ditt befintliga Windows-projekt

1. Behåll en säkerhetskopia av det fungerande projektet.
2. Kopiera paketets `src/main.cpp` och `src/ship_tracker.h` till projektets `src`. Ersätt `main.cpp`.
3. Behåll dina befintliga `clock_text.h`, `clock_assets.h`, `include/secrets.h`, `include/aisstream_ca.h` och `platformio.ini`.
4. Välj Arkiv → Spara alla i VS Code och bygg med Ctrl+Alt+B. Detta bygger bara koden.
5. Vid SUCCESS: sätt displayen i installationsläge med BOOT och ladda upp med Ctrl+Alt+U. Starta sedan utan BOOT.

Nycklar och Wi-Fi-lösenord finns inte i paketet. Programmet använder det tidigare sparade Wi-Fi-nätverket och de lokala nyckel- och certifikatfilerna. Nuvarande beroenden är bb_epaper, WebSockets 2.7.3 och ArduinoJson 7.4.2.

## Vad denna version gör

- Behåller bildklockan och uppdateringsschemat. Uppdateringen startar en minut före det visade klockslaget, med minst fem minuter mellan uppdateringsstarter. Natt 22–07 använder 15-minutersintervall.
- Vaknar 70 sekunder före planerad uppdatering. Wi-Fi, NTP och AIS delar en tidsbudget på 60 sekunder. NTP får högst tio sekunder efter Wi-Fi; återstående tid används för AIS. TLS- och socketbibliotekets blockerande anrop kan göra att gränsen överskrids något; den exakta övre gränsen är inte verifierad på hårdvaran.
- Använder positionen 58.638306, 16.630469 och en cirkel med radien 10 km. AIS-filterrektangeln är något större än cirkeln för att också ta emot utträdespositioner nära kanten.
- Sparar högst 32 fartyg i RTC-minnet mellan dvalaperioder. Två närmaste visas; extra visningsbara fartyg räknas längst ner. Om alla 32 minnesplatser är upptagna kan fler fartyg inte läggas till. Detta är en uttrycklig prototypgräns att utvärdera.
- Döljer ett fartyg när vistelsen överstiger en timme. Nya positionsrapporter inom området nollställer inte vistelsen. Rapport om utträde frigör platsen; återkomst börjar en ny vistelse. Ett fartyg med gammal position behålls enligt specifikationen.
- Räknar vistelse och minsta tid mellan skärmuppdateringar med en separat tidsräknare. Den använder RC-klockans tid under dvala, läst före NTP-synkronisering, och millis() när processorn är vaken. NTP-justeringar ändrar inte redan uppmätt vistelse.
- Visar namn, längd, fart, kurs och destination när de faktiskt har mottagits. DWT och avgångshamn visas som Okänd. De sekundära uppgifterna utelämnas i denna första layout.
- Visar klockläge med AIS! vid anslutnings-, prenumerations- eller tolkningsfel. En bekräftad prenumeration utan nya AIS-rapporter behandlas som en fungerande hämtning och sparade fartyg får användas. NTP? anger att tidigare tid används utan en ny NTP-synkronisering.
- Kopplar skärmbufferten före gråskaleprofilen och skriver uttryckligen båda bildplanen, vilket bevarar korrigeringen av bruset.

Första uppdateringen kan dröja upp till nästa schemalagda tidpunkt. På den plats där färjan SVEA finns väntas den visas när nästa position har tagits emot. Ett uppvaknande utan färsk position kan ändå vara normalt.

## Verifiering och återstående arbete

Fartygsurvalet har datortestats för noll/flera fartyg, närmaste två, tidsgränsen, bibehållen vistelse vid nya rapporter, utträde/återkomst, ogiltiga positioner och full tabell. RTC-tabellen upptar cirka 4,9 kB på datorn. Gråskale- och AIS-anslutningen bygger på användarens genomförda hårdvarutester, men den kombinerade ESP32-versionen har inte byggts eller körts här. Ctrl+Alt+B på Windows är därför nästa nödvändiga kontroll.

Layouten för fartyg är en första prototyp: läsbarhet på tre meter och typsnittens hantering av alla fartygs- och hamnnamn återstår att prova. RC-kalibrering, batterivarning, batterimätning, lokal konfigurering och kompletterande datakällor återstår. Om tillförlitlig tid saknas efter kallstart avbryts TLS/AIS-försöket tills NTP fungerar; AIS vid helt okänd tid är alltså ännu inte implementerat.

Godkänt AIS-test innebär inte att samtliga fartyg i området upptäcks under varje 60-sekundersfönster. Testa mot faktisk trafik och mät batteriförbrukningen innan hämtningstiden bedöms som färdig.
