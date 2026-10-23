# VesselDisplay

**Version 0.3.11 · TRMNL OG · 800 × 480 pixlar · fyra gråtoner**

VesselDisplay visar svensk klocktext och information om de närmaste fartygen i Bråviken. Allt körs på displayens ESP32-C3. Den hämtar tid via NTP och fartygsuppgifter via Pelyr, utan separat server eller TRMNL:s molntjänst.

Klockan använder Gloucester i två centrerade rader. Fartyg inom den inställda radien visas med namn, tillgängliga mått, fart/kurs, destinationshamn och ETA. Ankrade fartyg filtreras bort. SVEA tillåts bara i första presentationen efter omstart, för funktionskontroll.

- [Specifikation](SPECIFIKATION.md)
- [Källkodspaket 0.3.11](https://github.com/gonkius-png/VesselDisplay/blob/main/firmware/VesselDisplay-Pelyr-0.3.11.zip)
- [Förhandsvisningar](previews/README.md)

## Installera i VS Code på Windows

Vid uppdatering av ett fungerande projekt: ersätt `src/main.cpp` och lägg till `src/destination_format.h`. Behåll övriga filer och dina lokala hemligheter. Destinationer som `SENRK>SEGVX` och `SE NRK > SE GVX` visas som `SEGVX - Gävle, Sweden`.

1. Installera VS Code och tillägget **PlatformIO IDE**.
2. Ladda ner ZIP-paketet med länken ovan och packa upp det. Öppna projektmappen som innehåller `platformio.ini` via **File → Open Folder**. Bekräfta **Trust** för projektmappen.
3. Lägg tillbaka dina lokala `include/secrets.h` och `include/config_password.h`. De ingår inte i GitHub eller ZIP-paketet. Använd mallen nedan om de behöver skapas.
4. Bygg med **Ctrl+Alt+B**. Vänta på **SUCCESS**.
5. Anslut displayen med **BOOT nedtryckt** för att få USB-uppladdningsporten. Ladda upp med **Ctrl+Alt+U**. På den använda Windows-datorn har porten varit COM4; portnumret kan skilja sig på andra datorer.
6. Starta displayen utan BOOT nedtryckt. Låt den hämta tid och fartyg och öppna konfigurationsnätverket.

Vid arbete i ett befintligt projekt: säkerhetskopiera det först och kopiera aktuella `src/`, `tools/`, `platformio.ini` och `vessel_partitions.csv`. Behåll dina lokala hemlighetsfiler och skriv inte över dem. En vanlig uppladdning utan full flashradering bevarar inställningarna i NVS. Ingen uppladdning av separat filsystem krävs.

`include/secrets.h` innehåller Pelyr-nyckeln:

```cpp
#pragma once
#define PELYR_API_KEY "DIN-PELYR-NYCKEL"
```

Kopiera `include/config_password.example.h` till `include/config_password.h` och byt malltexten mot ett eget lösenord med 8–63 utskrivbara ASCII-tecken. Detta är lösenordet för enhetens tillfälliga konfigurationsnätverk. Publicera inte dessa två lokala filer.

## Konfigurera enheten

Vid omstart visas en första presentation och ett skyddat Wi-Fi-nätverk öppnas, normalt **VesselDisplay**. Nätverksnamn, lösenord och **http://192.168.4.1/** visas högst upp på displayen. Anslut telefonen eller datorn till nätverket och öppna adressen i webbläsaren. Nätverket har inget internet; välj att stanna ansluten om operativsystemet frågar.

På sidan kan du ändra hemnätverk, Pelyr-nyckel, position, radie, visningstidsgräns, nattider, nattintervall, försprång, NTP-server, RC-kalibreringsintervall och konfigurationsnätverkets namn/lösenord. Gränser och standardvärden finns i specifikationen. Tomma hemlighetsfält behåller sparade värden. Hemnätverkets lösenord och API-nyckeln visas inte på displayen eller i formuläret.

Spara före sluttiden som sidan anger. Nätverket stänger vid nästa planerade uppdatering även om en klient är ansluten eller du har sparat. Utan tillförlitlig tid är fönstret högst fem minuter. Därefter hämtas nya data och normal drift med deep sleep fortsätter. Startbildens nätverksband försvinner och SVEA filtreras bort. Timeruppvaknande öppnar inte sidan; starta om om du vill konfigurera igen.

Ändrat namn/lösenord för konfigurationsnätverket används vid nästa omstart. Om inget eget hemnätverk har angetts kan befintliga TRMNL-nätverksuppgifter användas. En helt tom enhet behöver konfigureras med hemnätverk på sidan.

## Normal drift

Standardradien är **4 km** runt **58.638306, 16.630469**. Högst två fartyg visas med detaljer, närmast till vänster. Ett fartyg döljs efter normalt 60 minuters sammanhängande vistelse.

Dagintervallet är fem minuter; natten 22:00–07:00 använder normalt 15 minuter. Displayen vaknar normalt en minut före tidsfrasen, kontrollerar NTP, hämtar AIS, uppdaterar direkt och går i djup dvala. RC-timerkorrektionen räknas normalt om var fjärde timme. Ingen väntan till exakt bildtid görs.

| Symbol | Betydelse |
| --- | --- |
| WIFI med överstrukna vågor | Senaste Wi-Fi-anslutningen misslyckades. |
| AIS med varningstriangel | Fartygsdata eller nödvändig källangivelse kunde inte visas. |
| TID med klockvarning | NTP-synkronisering saknas. |

Status kontrolleras igen vid nästa uppdatering. Enheten används med USB-ström. Firmware innehåller inte batterimätning, batterivarning, laddningsstyrning eller fabriksåterställning.

## Projektets filer

| Plats | Innehåll |
| --- | --- |
| `src/` | Firmware, rastertypsnitt och lokalt hamnregister. |
| `include/` | Offentligt Pelyr-CA-certifikat och lösenordsmall; lokala hemligheter läggs här. |
| `platformio.ini`, `vessel_partitions.csv` | Bibliotek, kortinställningar och flashlayout. |
| `data/` | Hamnregistrets CSV-underlag, källa och licens. |
| `tools/generate_clock_face.py` | Generering av klocklägets stora rastertypsnitt. |
| `fonts/gloucester/` | Verktyg och anvisning för fartygssidans mindre rastertypsnitt. |
| `tests/` | Datortester för urval, inställningar, tid, ETA och konfigurationsformulär. |
| `previews/` | Aktuella klockexempel och statusindikatorer. |
| `firmware/` | Installationspaket för lokalt bygge. |

Originalfonten `GLECB.TTF` ingår inte. De färdiga rastertypsnitten räcker för att bygga och köra programmet. För att generera om dem krävs din lokala fontfil, Python och Pillow. Läs [typsnittsanvisningen](fonts/gloucester/README.md).

Datortester ersätter inte prov på enheten. Verklig trafik, nätverksbudget, minnesmarginal, väckningsprecision och energiförbrukning behöver följas under drift. Aktuella funktionskrav och begränsningar står i specifikationen.
