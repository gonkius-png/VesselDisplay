# VesselDisplay: klockbilder med fyra gråtoner

24 prototyper: 12 överdelar och 12 timmar. Överdelarna är 800 × 200 px och placeras på y=0. Timmarna är 800 × 280 px och placeras på y=200. Tillsammans fyller de skärmens 800 × 480 px.

Överdelen börjar med versal. Underbilden innehåller timmen med gemener och en avslutande punkt. Exempel: ”Fem över halv” + ”sju.”. På hel timme blir det ”Klockan är” + ”ett.”. Punkten ingår i prototyperna för att bevara tidigare beslutad meningsform.

## Bildformat

- `bmp/`: standard-BMP, okomprimerat, **4 bitar per pixel med en palett med exakt fyra gråtoner**. Det är inte 2-bitars BMP. Windows standard-BMP definierar inte ett 2-bitarsläge.
- `png/`: indexerad PNG med **2 bitar per pixel**, samma fyra gråtoner och exakt samma pixlar som BMP-filerna.
- Nivåerna i Photoshop är RGB 0/0/0, 85/85/85, 170/170/170 och 255/255/255. Skärmens verkliga gråtoner behöver bedömas på hårdvaran.
- `oversikt.png`: kontaktkarta med alla 24 bilder. `examples/`: färdiga kombinationer.

Texterna är centrerade och använder DejaVu Sans; timmarna är feta. Kanterna använder fyra nivåer för mjukare bokstavsformer. Det finns inga slumpmässiga rastermönster. Du kan ersätta all grafik med egna former och typsnitt.

## Filnamn och val av bilder

| Visad minut | Överdel | Text | Timme |
| --- | --- | --- | --- |
| 00 | top_00 | Klockan är | aktuell |
| 05 | top_05 | Fem över | aktuell |
| 10 | top_10 | Tio över | aktuell |
| 15 | top_15 | Kvart över | aktuell |
| 20 | top_20 | Tjugo över | aktuell |
| 25 | top_25 | Fem i halv | nästa |
| 30 | top_30 | Halv | nästa |
| 35 | top_35 | Fem över halv | nästa |
| 40 | top_40 | Tjugo i | nästa |
| 45 | top_45 | Kvart i | nästa |
| 50 | top_50 | Tio i | nästa |
| 55 | top_55 | Fem i | nästa |

`hour_01` till `hour_12` innehåller ett., två., tre., fyra., fem., sex., sju., åtta., nio., tio., elva., tolv.

## Ersätta bilderna i Photoshop

1. Öppna en PNG- eller BMP-prototyp. Spara ditt arbetsoriginal som PSD på datorn.
2. Behåll exakt pixelstorlek, vit bakgrund och ingen transparens.
3. Rita med de fyra nivåerna. Om Photoshop kräver RGB för redigering, använd RGB och exportera sedan BMP. Om BMP-exporten blir 8 eller 24 bitar är det också tillåtet: vårt konverteringsverktyg gör om pixlarna till fyra nivåer.
4. Ersätt filen med samma namn i `bmp/`. Det är dessa filer verktyget läser. PNG-mappen är för visning och redigeringsunderlag; ändringar där används inte automatiskt.
5. Öppna Terminal i paketets huvudmapp. Kör:

```powershell
py -m pip install pillow
py tools/convert_images.py
```

Verktyget kontrollerar måtten, omvandlar till fyra gråtoner och skapar `src/clock_assets.h`. Ändra inte den genererade filen för hand. Över- och underbilderna packas till 2 bitar per pixel och komprimeras enkelt. Bilderna följer med programvaran till displayen via USB; ingen server eller separat bildhämtning behövs.

## Anpassning av det befintliga klockprogrammet

Gör först en kopia av det fungerande projektet.

1. Kopiera paketets `src/clock_text.h` och `src/clock_assets.h` till projektets `src`. Detta ersätter den tidigare bokstavsritningen. Anropet `drawSwedishClock(display, shownTime)` är oförändrat.
2. I `main.cpp`, byt skärmbufferten till:

```cpp
static uint8_t screenBuffer[800 * 480 / 4];
```

3. I `initDisplay()`, byt paneltypen till:

```cpp
display.setPanelType(EP75_800x480_4GRAY);
```

Behåll `initIO(...)` och `setBuffer(...)`.

4. För status- och feltexter i `main.cpp`, byt `BBEP_WHITE` till `BBEP_GRAY3` och `BBEP_BLACK` till `BBEP_GRAY0`. Ta bort kvarvarande kontrollrader som överlagrar klockbilderna. Bilderna själva fyller hela skärmen.
5. Bygg och kontrollera minnesrapporten. Ladda sedan upp via USB som tidigare.

Programmet har en skärmbuffert på 96 000 byte för fyra gråtoner. Alla 24 bilder ligger komprimerade i flashminnet. Bara de två valda bilderna ritas vid en uppdatering. Ingen text skapas eller typograferas i klockläget; texten finns redan i bildpixlarna. Fartygslägets klockrad kan fortfarande använda vanlig text.

## Verifiering och begränsningar

Bilddimensioner, fyra exakta pixelnivåer, BMP-header, 2-bitars PNG-header och identiska BMP/PNG-pixlar har kontrollerats. Konverteringsverktyget verifierar varje komprimerad bild genom avkodning. Bildval och rasterritning kontrolleras separat på datorn. ESP32-bygge och visning av fyra gråtoner på din display återstår. Panelprofil, kontrast, uppdateringstid och batteritid ska bedömas på den faktiska displayen.

Referenser: [Microsoft BMP-header](https://learn.microsoft.com/en-us/windows/win32/api/wingdi/ns-wingdi-bitmapinfoheader), [TRMNL:s panelprofiler](https://github.com/usetrmnl/trmnl-firmware/blob/main/src/display.cpp), [bb_epaper gråskaleexempel](https://github.com/bitbank2/bb_epaper/blob/main/examples/gray_test/gray_test.ino).
