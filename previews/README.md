# Version 0.3.9, datortestade förhandsvisningar

800×480 pixlar, ritade med firmware-rastertypsnitten och bb_epaper. startup-example.png visar ett påhittat lösenord, inte en enhets riktiga uppgifter. Hela fartygssidan visas inte i denna förenklade startförhandsvisning. Fartygsnamnet flyttas i firmware åtta pixlar nedåt enbart under startbilden för extra plats under nätverksbandet.

Alla 144 klockuttryck har kontrollerats mot 15-pixlarsmarginalen. Klocklägets font är 242 pixlar med fasta baslinjer 201/426. Lösenordsradbrytningen har kontrollerats upp till 63 tecken, även breda tecken. ESP32-bygget kunde inte utföras: PlatformIO misslyckades med plattformsinstallationen (HTTPClientError). Bygg och prova på enheten i VS Code.
