# Specifikation för VesselDisplay

Datum: 23 oktober 2026. Programversion: **0.3.11**.

## 1. Syfte och omfattning

VesselDisplay visar tiden och information om fartyg i närheten av Kvarsebo vid Bråviken. Enheten är en TRMNL OG med 800 × 480 pixlars e-pappersdisplay, placerad liggande. Informationen ska vara lätt att läsa utan interaktion. Läsbarhetsmålet är fyra meter för klockan och tre meter för fartygsinformationen.

Displayen hämtar data, väljer fartyg och ritar innehållet själv. Ingen separat dator, lokal server eller anslutning till TRMNL:s molntjänst behövs under drift. Internet via 2,4 GHz Wi-Fi krävs för NTP och Pelyr. Enheten används med USB-ström; batteridrift stöds av hårdvaran men batteritiden är inte uppmätt.

Det finns två normala visningslägen: klockläge och fartygsläge. Efter omstart finns ett tillfälligt skyddat konfigurationsnätverk. Programvaran installeras via USB; trådlös firmwareuppdatering ingår inte.

## 2. Fartygsbevakning

### Område och urval

Standardpositionen är **58.638306, 16.630469** och bevakningsradien **4 km**. Radien är en cirkel, beräknad lokalt från fartygens positioner. Det rektangulära hämtningsområdet är större än cirkeln för att kunna fånga rapporterat utträde. Ingen ytterligare avgränsning efter synlighet eller fartygstyp görs. AIS-identifierare som hör till sjömärken, flygplan eller nödsändare filtreras bort.

Ett fartyg med AIS-navigationsstatus **ankrat, kod 1**, visas eller räknas aldrig. Fart 0 knop innebär inte i sig att fartyget är ankrat. Okänd navigationsstatus utesluter inte ett fartyg.

Namnet **SVEA** filtreras normalt bort. Undantaget är den första presentationen efter omstart, då SVEA får visas för felsökning om övriga urvalsvillkor uppfylls. Undantaget gäller aldrig ett ankrat fartyg och upphör före nästa schemalagda presentation. Namnet matchas i sin helhet utan hänsyn till stora/små bokstäver och omgivande mellanslag. SVEABORG omfattas alltså inte av namnfiltreringen.

### Antal och vistelsetid

När inget fartyg är aktuellt visas klockläget. Ett fartyg får hela skärmbredden. Vid två eller fler visas de två närmaste, närmast till vänster och näst närmast till höger. Ytterligare fartyg anges med en liten notering uppe till höger, exempelvis ”3 ytterligare fartyg”. Filtrerade och tidsutgångna fartyg räknas inte.

Ett fartyg visas under högst den inställda sammanhängande vistelsetiden, normalt **60 minuter**. Tiden räknas från när displayen först upptäcker fartyget i området. En rapporterad position utanför cirkeln tar bort fartyget; vid återkomst börjar en ny vistelse. Frånvaro i ett API-svar tolkas inte ensam som ett geografiskt utträde. En gammal position utesluter inte i sig ett fartyg.

Positioner, uppgifter och upptäcktstider behålls i RTC-minne mellan dvalaperioder, men återställs vid omstart. Vistelsetiden räknas med förfluten tid, utan visningsförsprång; korrigering av kalenderklockan ska inte förlänga eller förkorta vistelsen. Ändrad position eller radie nollställer fartygsminnet.

## 3. Presentation

### Klockläge

Klockan visar svensk text i 12-timmarsformat på vit bakgrund, med inledande versal och **utan avslutande punkt**. Typsnittet är **Gloucester MT Extra Condensed Regular**, rasteriserat med kerning och fyra gråtoner: 0, 85, 170 och 255. Den fasta textstorleken är **242 pixlar**, oavsett uttryck.

Texten står på två rader. Två ord bryts efter första ordet. Tre eller fyra ord bryts efter andra ordet. Varje rad centreras efter sin synliga pixelbredd. Baslinjerna är **y=211** och **y=426**. Texten har minst **15 pixlars marginal** runt om; kortare rader får större sidomarginaler. Radpositioner och storlek ändras inte mellan uttrycken.

| Tid | Text, med radbrytning markerad med / |
| --- | --- |
| 13:00 | Klockan är / ett |
| 13:05 | Fem över / ett |
| 13:15 | Kvart över / ett |
| 13:25 | Fem i / halv två |
| 13:30 | Halv / två |
| 11:35 | Fem över / halv tolv |
| 13:45 | Kvart i / två |

Minuterna 00–20 använder aktuell timme; 25–55 använder nästa timme. De tolv femminutersuttrycken kombineras med tolv timord till 144 uttryck. Rastertypsnitt och kerningtabell finns lokalt i `src/clock_face.h`. Ingen bildhämtning eller original-TTF behövs under drift. Felindikatorer och startens konfigurationsband är separata överlägg.

### Fartygsläge

Svart text på vit bakgrund. Namnet är större än informationsraderna; ett ensamt fartyg har större namn än i tvåkolumnsläget. Saknat namn ersätts med ”MMSI” och identifieringsnumret. Långa namn avslutas med ellips. Svenska bokstäver ska visas korrekt.

Informationsdelen har högst fem rader, med baslinjerna 136, 176, 216, 256 och 296. Uppgifter visas i följande ordning när de finns och ryms:

1. Längd och bredd i meter på samma rad, med mindre text vid behov.
2. Fart och kurs på samma rad utan rubriker, exempelvis **11.6 knop - 097°**. Om bara den ena finns visas den ensam. Noll knop är giltigt.
3. Destinationshamn utan ”Till:”. En känd UN/LOCODE kompletteras med hamnnamn och engelskt landnamn, exempelvis **SENRK - Norrköping, Sweden** eller **DEKEL - Kiel, Germany**. Norrköping visas som alla andra hamnar. En färdväg med exakt två registrerade hamnkoder åtskilda av `>` tolkas som avgång och destination; den högra koden visas med sitt hamnnamn. Exempel: `SENRK>SEGVX` och `SE NRK > SE GVX` ger **SEGVX - Gävle, Sweden**. Små bokstäver och mellanslag accepteras. Andra format, okända koder och övrig fritext behålls utan gissningar. Hamnen får högst två rader; för lång andra rad avslutas med ellips.
4. Giltig ETA, exempelvis **ETA: 16 oktober 14:30**, utan årtal och i svensk lokal tid.
5. Fartygstyp på svenska när plats återstår. ETA prioriteras före fartygstyp.

Saknade eller ogiltiga uppgifter utelämnas med rubrik och radutrymme. Ingen rad visar ”Okänd”. Djupgående, avstånd till displayen, DWT, faktisk last, avgångshamn och avgångstid visas inte. Inga växlande informationssidor eller kartor används.

AIS-ETA saknar årtal. Programmet väljer internt det giltiga datum i mottagningsåret eller dess grannår som ligger närmast den statiska uppgiftens UTC-mottagningstid. Ogiltig ETA eller mottagningstid utelämnas. En passerad giltig ETA kan visas; den är rapporterad information och ingen garanti om aktuell ankomst.

### Klockrad och källangivelse på fartygssidan

Klocktexten visas på en rad över hela skärmbredden, centrerad efter synlig textbredd, med samma tidsuttryck och försprång som klockläget. Gloucester används med fast **148 pixlars** storlek, kerning, fyra gråtoner och ingen slutpunkt. Baslinjen är **y=430**, textbandet y=316–453 och den tillgängliga bredden 760 pixlar. Typsnittet ligger i `src/gloucester_clock.h`.

Källangivelsen placeras allra längst ner till höger, utan marginal mot högerkant eller nederkant. Texten ritas med Roboto Black 10 och skalas till halva bredden och höjden med fyra gråtoner. Alla nödvändiga källangivelser ska finnas med, utan bortklippt text. Om källangivelsen saknas eller inte kan visas används klockläge med datafelindikering.

## 4. Uppdatering och tid

### Schema

Dagintervallet är fast **fem minuter**. Nattens standardtid är **22:00–07:00**, med **15 minuters** intervall i båda visningslägena. Nattgränserna och nattintervallet är justerbara.

Försprånget är normalt **60 sekunder**. Enheten vaknar vid försprånget, hämtar NTP och AIS, uppdaterar displayen så snart hämtningen är klar och går därefter i djup dvala. Den väntar inte vaken på exakt visningstid. Exempel: väckning omkring 12:04 och färdig hämtning några sekunder senare ger texten ”Fem över tolv”. Faktisk bildtid varierar med väckningsfel och nätverkslatens.

Försprånget ändrar inte NTP-tiden, vistelsetider eller ETA. Samma tidsfras ska inte schemaläggas igen efter en tidig uppdatering. Vid en kraftigt försenad väckning används aktuell tidsfras. Den extra startbilden och första schemauppdateringen kan ligga tätare än det ordinarie intervallet. Fartyg upptäcks vid nästa hämtning; nattintervallet kan därför fördröja upptäckt.

### NTP och RC-kalibrering

NTP begärs vid varje väckning. Standardservern är `pool.ntp.org`. Svensk lokal tid används med automatisk sommar- och vintertid, enligt tidszonsregeln `CET-1CEST,M3.5.0,M10.5.0/3`.

RC-timerns korrektion beräknas vid det första giltiga timeruppvaknandet och sedan normalt var **fjärde timme**. Kalibreringsintervallet är justerbart. Före dvala sparas UTC-start, förväntad väckning och programmerat timerintervall. Faktisk väckning uppskattas från NTP-svarets UTC-tid minus `esp_timer`-tiden sedan appstart, så att nätverksväntan inte räknas som klockdrift.

Timerfaktorn är programmerad sovtid dividerad med uppmätt faktisk sovtid. Nästa önskade sovtid multipliceras med faktorn. Kalibreringen kräver lyckad NTP före och efter dvalan, minst 30 sekunders mätning och en faktor inom 0,8–1,2. Vid ogiltigt prov behålls faktorn och ett förfallet kalibreringsförsök görs om vid nästa väckning. RTC-minnet behåller faktorn genom dvala; omstart återställer den. Målet är ±10 sekunders väckningsprecision efter kalibrering; detta behöver mätas på hårdvaran.

## 5. Datakällor och felhantering

### Pelyr och hamnregister

Pelyr OPEN-AIS HTTPS API är fartygskällan. `GET /v1/vessels?bbox=...` ger en ögonblicksbild med mottagna positioner och lagrade statiska uppgifter. Någon kontinuerlig AIS-ström eller automatisk reservleverantör används inte.

API-nyckeln skickas som Bearer-token. HTTPS-certifikatet verifieras med den lokala CA-filen och tillförlitlig tid. Källidentifierare kopplas till `GET /v1/sources`. Källregistret behålls genom dvala och uppdateras vid behov av nya identifierare eller när den dagliga kontrollen är förfallen. Nödvändig attribution visas för både positions- och statiska uppgifter. Aktuella licenser ska följas, exempelvis ”AIS data from Pelyr (pelyr.com), Pelyr Data Licence 1.2”.

Hamnregistret innehåller 17 520 hamnposter från UNECE UN/LOCODE 2024-2 via datasets/un-locode, under ODC PDDL 1.0. Källa, licens och CSV-underlag finns i `data/`; firmwaretabellen finns i `src/port_names.h`. Uppgifter som tjänsten inte levererar ska inte härledas utan stöd.

### Status och reservbeteende

| Situation | Presentation och återförsök |
| --- | --- |
| Wi-Fi-anslutningen misslyckas | Klockläge om tid finns. WIFI med överstrukna vågor i vänster hörn. Nytt försök vid nästa uppdatering. |
| Wi-Fi och betrodd tid finns men fartygsdata eller källangivelse inte kan visas | Klockläge med AIS och varningstriangel i vänster hörn. Nytt försök vid nästa uppdatering. |
| NTP misslyckas men betrodd tid finns kvar | Intern uppskattad tid och senaste timerkorrektion används. TID med klockvarning i höger hörn. |
| Tillförlitlig tid saknas efter omstart | Text om att displayen inte vet klockslaget. Nya försök med femminutersreserv. HTTPS-hämtning av fartyg kräver betrodd tid. |

Symbolerna upptar 24 × 24 pixlar, ligger inom skärmytan och visas utanför startens konfigurationspresentation. WIFI och TID kan visas samtidigt. AIS markeras inte enbart för att NTP saknas och datahämtningen därför inte kunde börja. Indikatorer försvinner när respektive funktion fungerar igen.

Den konfigurerade hämtningstiden omfattar Wi-Fi, NTP och datahämtning; standard är 60 sekunder. Blockerande nätverksanrop kan överskrida budgeten och måste kontrolleras på hårdvaran. Minnesgränserna är 32 fartyg, åtta källidentifierare och 32 kB per HTTP-svar. Trunkering, full fartygstabell och saknad attribution hanteras som datafel.

## 6. Lokal konfigurering

Efter omstart visas en startbild, tid och data hämtas och första presentationen görs med SVEA tillåten enligt urvalsreglerna. Därefter öppnas ett tillfälligt Wi-Fi-nätverk, **SoftAP**, med en lokal webbsida. Nätverket ska kunna öppnas även när SVEA saknas eller internet inte fungerar. Vanligt timeruppvaknande öppnar inte konfigureringen.

Standardnamnet är **VesselDisplay**, adressen **http://192.168.4.1/**. Nätverket är lösenordsskyddat. Första lösenordet anges lokalt i `include/config_password.h`; ett sparat lösenord får företräde. Lösenordet ska bestå av 8–63 utskrivbara ASCII-tecken och får inte vara mallens platshållare. Saknat eller ogiltigt lösenord ger ingen oskyddad reservanslutning.

Startpresentationen visar nätverksnamn, webbadress och konfigurationsnätverkets aktuella lösenord i klartext. Långa lösenord radbryts utan att tecken tappas. Hemnätverkets lösenord och API-nyckeln visas aldrig. Uppgifterna försvinner vid nästa ordinarie bild. Namnet på fartyget får extra utrymme under nätverksbandet enbart i startpresentationen.

| Inställning | Standard och tillåtna värden |
| --- | --- |
| Hemnätverk | Sparade nätverksuppgifter; tomt nätverksnamn använder tillgängliga TRMNL-uppgifter i NVS. Öppet nätverk kräver uttryckligt val. |
| Pelyr API-nyckel | Lokal nyckel tills en ny sparas. |
| Position | 58.638306, 16.630469. Latitud −85 till 85, longitud −180 till 180. |
| Radie | 4 km; 0,1–20 km. |
| Visningstidsgräns | 60 minuter; 5–1440 minuter. |
| Nattens start/slut | 22:00–07:00; tiderna ska skilja sig. |
| Nattintervall | 15 minuter; 5, 10, 15, 20, 30 eller 60 minuter. |
| Försprång | 60 sekunder; 0–120 sekunder. |
| NTP-server | pool.ntp.org. |
| RC-kalibreringsintervall | 4 timmar; 1–24 timmar. |
| Hämtningstid | 60 sekunder; 10–60 sekunder. |
| Konfigurationsnätverk | Namn VesselDisplay, 1–32 byte; lokalt valt giltigt lösenord. |

Dagintervallet och tidszonen är fasta. Alla användarparametrar valideras före sparande. Inställningarna lagras tillsammans i NVS-namnrymden `vesseldisplay` och överlever omstart och vanlig USB-installation utan flashradering. Tomma hemlighetsfält behåller värdena; dessa återges inte i webbformuläret. TRMNL:s lagrade nätverksuppgifter ändras inte.

Konfigurationsfönstrets sluttid fryses före öppnandet till nästa schemauppdatering med gällande försprång. Nätverket stängs då även med ansluten klient och oavsett sparande. Sparande förlänger eller förkortar inte fönstret. Utan tillförlitlig tid stängs det efter högst fem minuter. Startbilden ligger kvar under konfigureringen.

Vid stängning läses inställningarna, nya data hämtas och presentationen uppdateras utan SVEA-undantaget. Därefter används normal dvala. Ändrat namn eller lösenord för konfigurationsnätverket används vid nästa omstart. Schemaändringar förlänger inte det redan öppna fönstret.

## 7. Hårdvara, bygge och energihantering

- MCU: ESP32-C3, RISC-V. PlatformIO-kort `esp32-c3-devkitc-02`, Arduino/C++.
- Plattform `espressif32@6.12.0`; bibliotek `bb_epaper@2.1.11` och `ArduinoJson@7.4.2`.
- E-papper: bb_epaper med 800 × 480-profil för fyra gråtoner. Skärmbufferten är 96 000 byte. Båda bitplanen skrivs och full uppdatering görs. Partiell uppdatering används inte.
- SPI: DC 5, reset 10, busy 4, CS 6, MOSI 8 och SCLK 7, med 8 MHz klocka.
- Flashlayout: 4 MiB total adressrymd, 2 MiB factory-apppartition med start 0x10000. NVS ligger på 0x9000 med storlek 0x5000. Partitionstabellen finns i `vessel_partitions.csv`.
- Displayen försätts i sitt viloläge efter uppdatering. Wi-Fi stängs av efter hämtning och ESP32 använder timerstyrd deep sleep mellan normala uppdateringar.
- USB-ström och batteriladdning sköts av hårdvaran. Firmware mäter inte batterinivå, upptäcker inte USB-matning och styr inte laddningen.

Originalfonten och lokala lösenords-/nyckelfiler publiceras inte. Färdiga rastertypsnitt, källkod, bygginställningar, tester och nödvändiga dataunderlag ska finnas i projektet. Versionspaketet är ett källkodspaket för lokalt bygge, inte en färdig kompilerad binär.

## 8. Verifiering och kvarvarande begränsningar

Datortester täcker fartygsurval, SVEA-undantag, ankringsfilter, inställningar, dag/nattschema, RC-matematik, ETA, hamnnamn och portalens formulär med simulerade radio-/webb-/NVS-anrop. Samtliga 144 klockuttryck har kontrollerats med ritbiblioteket mot bredd, fasta rader och marginaler. Lösenordsradbrytning har kontrollerats med upp till 63 tecken. Simulerade tester ersätter inte hårdvaruprov.

Vid installation och fortsatt drift ska följande kontrolleras:

| Kontroll | Förväntat resultat |
| --- | --- |
| Bygge och USB-installation | Plattformen bygger projektet; lokala hemligheter och sparade inställningar behålls utan flashradering. |
| Klocka | Alla 144 uttryck har rätt timme, radbrytning, 242-pixlarsstorlek och minst 15 pixlars marginal. |
| Fartyg | Noll, ett och flera fartyg ger rätt läge och närmaste urval. Ankrade och tidsutgångna fartyg räknas inte. |
| SVEA | Tillåts bara i första presentationen efter omstart, med ankringsfiltret kvar. |
| Presentation | Svenska bokstäver, fart/kurs, hamn, ETA och attribution är läsbara utan överlapp. Saknade uppgifter lämnar inga tomrader. |
| Konfigurering | Skyddat nätverk och synligt lösenord; sparande och omstart fungerar. Fönstret stänger vid fryst sluttid även med ansluten klient. Bandet försvinner vid nästa bild. |
| Fel och återhämtning | Wi-Fi-, AIS- och NTP-fel får rätt symbol och återförsök. Okänd tid visas som text. |
| Schema och precision | Dag/natt, försprång, sommar-/vintertid och RC-kalibrering följer inställningarna. Väckningsprecision mäts. |
| Längre drift | Trafik, gammal position, minnesgränser, nätverksbudget och återgång till dvala kontrolleras under verkliga förhållanden. |

Aktuell läsbarhet har godkänts av användaren. Trafikprov med fler passerande fartyg, energimätning och väckningsprecision behöver fortsatt verifiering. Batteritid är ett mätmål, inte en garanti; en månads batteridrift är acceptabel som målsättning. Batterivarning, batterimätning, fabriksåterställning och separat knappaktivering av konfigureringen är inte implementerade. Inga utfästelser om displayens livslängd eller partiella uppdateringar ingår.
