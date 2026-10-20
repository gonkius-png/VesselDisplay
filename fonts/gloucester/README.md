# Gloucester-rastertypsnitt

Gloucester MT Extra Condensed Regular används för båda klockpresentationerna. Färdiga fyrgråtonstypsnitt och kerningtabeller finns i `src/` och räcker för att bygga programmet:

| Presentation | Fil | Storlek |
| --- | --- | --- |
| Klockläge, två rader | `src/clock_face.h` | 242 pixlar |
| Fartygssidans centrerade tidsrad | `src/gloucester_clock.h` | 148 pixlar |

Originalfilen `GLECB.TTF` ingår inte. Generering kräver tillgång till den egna fontfilen, Python och Pillow. Kör från projektets huvudmapp:

```powershell
py -m pip install pillow
py tools/generate_clock_face.py C:\sokvag\GLECB.TTF work\clock-font
py fonts/gloucester/generate_gloucester.py C:\sokvag\GLECB.TTF work\ship-font
```

Verktygen skapar respektive fontheader och, för fartygssidans verktyg, mätdata och fontprov. Kontrollera resultatet innan motsvarande header kopieras till `src/`. Originalfonten kopieras inte in i utdata. Verktygen ändrar inte klockans placering; den styrs av firmware.

Typsnittet innehåller tecknen som behövs för de 144 svenska klockuttrycken, inklusive å, ä och ö. Kerning hämtas från fonten. Ingen slutpunkt används. Hela fontfilen distribueras inte och någon fontfil behövs inte på enheten.
