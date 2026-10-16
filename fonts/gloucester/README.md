# Gloucester för VesselDisplays klockrad

Rastertypsnitt från användarens Gloucester MT Extra Condensed Regular, GLECB.TTF. Originalfilen ingår inte och publiceras inte. Avsett för användarens privata VesselDisplay-projekt.

- Fast rasterstorlek: 148 pixlar (em), samma storlek för alla klockuttryck.
- 28 tecken för de svenska klockuttrycken, inklusive å, ä och ö. Fyra gråtoner, kerning och RLE-komprimerade teckenbilder.
- Längsta verkliga fras: Fem över halv elva, 756 pixlar.
- Fem över halv tolv: 742 pixlar. Tillgänglig bredd 760 av displayens 800 pixlar, med 20 pixlars vänstermarginal. Kortare fraser behåller samma storlek och är vänsterställda.
- Ingen avslutande punkt på fartygssidans klockrad. Huvudklockans färdiga bilder ändras inte.
- Alla fraser tillsammans kräver en höjd på 138 pixlar, inklusive underhäng i t.ex. tjugo/sju. Vid baslinje 432 upptas y=318–455. Fartygsinformationen måste därför avslutas ovanför detta band.
- Rasterdata 25 086 byte, plus teckenmått och kerning. Ingen heapallokering behövs för ritningen.

## Filer

gloucester_clock.h innehåller teckenbilder och drawGloucesterClock(BBEPAPER&, const char*, x, baseline). Standard x=20, baslinje=432. gloucesterClockWidth(const char*) mäter synliga textpixlar. Rensa textbandet med vit bakgrund före ritning. Snittet stöder enbart klockuttryckens tecken; det är inte ett fullständigt allmänt texttypsnitt.

Gloucester-klocktext.png visar tre exempel i faktisk pixelstorlek. Fem-over-halv-tolv.png visar bara en klockrad. measurements.json innehåller alla 144 bredder.

Detta paket ändrar inte befintlig firmware och innehåller ingen ny main.cpp. Layoutjustering och införande i fartygssidan görs i nästa programversion. Befintliga fartygstypsnitt och klockbilder lämnas som de är.

## Återskapa med din lokala fontfil

Installera Pillow med py -m pip install pillow. Kör sedan:

    py generate_gloucester.py "C:\din-mapp\GLECB.TTF" output

Typsnittsfilen kopieras inte till resultatmappen. Generatorn använder din lokala licensierade fontfil; behåll originalet lokalt.

## Kontroll

Alla 144 uttryck ryms inom 760 pixlar. RLE-kodning har återavkodats och kontrollerats. C++-ritaren har provats med minneskontroll och jämförts pixel för pixel mot PNG-exemplet. Prov på själva e-pappersdisplayen återstår.
