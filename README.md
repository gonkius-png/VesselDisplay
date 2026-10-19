# VesselDisplay 0.3.9 – uppstart och lokal konfigurering

TRMNL OG (2-bit), Arduino och PlatformIO på Windows. Klockläget ritas med Gloucester-text i två rader. Ingen extern dator behövs under drift.

## Uppdatera från 0.3.8

1. Säkerhetskopiera ditt fungerande projekt.
2. Ersätt **src/main.cpp** och **src/clock_text.h**. Lägg till **src/clock_face.h**.
3. Behåll övriga filer, särskilt **include/secrets.h**, **include/config_password.h**, **src/gloucester_clock.h**, **src/status_icons.h**, **platformio.ini** och **vessel_partitions.csv**. Dina äldre klockbilder får ligga kvar men används inte av denna version. Vid uppdatering från äldre version: kopiera även övriga aktuella src-filer från paketet.
4. Spara och bygg med Ctrl+Alt+B. Vid SUCCESS: starta med BOOT nedtryckt, ladda upp med Ctrl+Alt+U och starta sedan utan BOOT.

Paketet innehåller fullständig projektkälla, äldre klockbildsdata för återställning och det offentliga Pelyr-certifikatet. API-nyckel, nätverkslösenord och originalfonten GLECB.TTF ingår inte. För ett nytt projekt behövs dina lokala secrets.h och config_password.h. Inga nya bibliotek behövs. Befintliga sparade inställningar bevaras utan flashradering.

### Nytt i 0.3.9

- Konfigurationsnätverkets aktuella namn, lösenord och http://192.168.4.1 visas på startbilden medan konfigurationsfönstret är öppet. Ett långt lösenord delas utan borttagna tecken eller ellips. Uppgifterna försvinner vid nästa ordinarie bild. Hemnätverkets lösenord och Pelyr-nyckeln visas aldrig. Ändrat konfigurationslösenord visas vid nästa omstart, när det nya nätverket startas.
- Klockläget använder Gloucester MT Extra Condensed Regular, samma typsnitt och tidsuttryck som fartygssidan. Alla uttryck har fast 242-pixlars textstorlek, kerning, fyra gråtoner och ingen punkt. Två ord bryts efter första ordet; tre/fyra ord efter andra. Raderna centreras var för sig. Baslinjerna är fasta, y=201 och y=426, med minst 15 pixlars marginal till synlig text i vanlig klockvisning. Startens konfigurationsband och felindikatorer är separata överlägg.
- Fartygssidans mindre, centrerade Gloucester-klocka och övrig AIS-, tids- och dvalalogik behålls.

Datortest med ritbiblioteket har kontrollerat alla 144 uttryck, 15-pixlarsmarginalerna, fartygssidans textbredder och lösenord med 63 tecken. Förhandsvisningar finns i previews. Fullständigt ESP32-bygge och hårdvaruprov återstår; PlatformIO kunde inte installera plattformen i denna miljö.

## Konfigurera från dator eller telefon

Vid varje uppstart från strömbrytaren hämtas tid och fartyg. En första presentation visas direkt efter hämtningen, med SVEA tillåten. Om SVEA är ankrad visas hon fortfarande aldrig. Vid fler fartyg används det vanliga urvalet: de två närmaste.

Därefter visas nätverket **VesselDisplay** (om du inte ändrat namnet). Anslut med lösenordet som visas på displayen. Första lösenordet hämtas från config_password.h; ett senare sparat lösenord används vid nästa omstart. Nätverket har inget internet; välj att stanna ansluten om Windows eller telefonen frågar. Öppna **http://192.168.4.1/** i webbläsaren. Om sidan inte öppnas automatiskt skriver du adressen själv. Använd http, inte https.

Sidan visar klockslaget då nätverket stängs. Spara före den tiden. Nätverket stängs även om någon är ansluten, även om inget har sparats och även efter att du sparat. Sparandet förlänger inte tiden. Displayens första bild ligger kvar medan sidan är öppen.

Vid nästa ordinarie uppdatering stängs nätverket, nya inställningar läses och ett nytt Pelyr-anrop görs. SVEA filtreras då bort. Hämtningen och själva e-pappersuppdateringen tar en kort stund efter nätverkets stängning. Ändrat namn eller lösenord för konfigurationsnätverket börjar användas vid nästa uppstart; den nuvarande anslutningen påverkas inte av sparandet.

Uppvaknanden ur dvala öppnar inte sidan och tillåter inte SVEA. Starta om med strömbrytaren om du vill konfigurera igen. Om NTP saknas vid uppstart finns sidan ändå i högst fem minuter; därefter återupptas vanlig drift. Saknat eller ogiltigt lokalt lösenord ger inget öppet reservnät, utan en instruktion på startbilden.

## Inställningarna

- Position: latitud −85 till 85, longitud −180 till 180. Standard 58.638306, 16.630469.
- Radie: 0,1–20 km, standard 4 km. Stort område kan ge fler fartyg än prototypens svar-/minnesgränser klarar.
- Visningstidsgräns: 5–1440 minuter, standard 60.
- Nattens start och slut: standard 22:00–07:00. Start och slut får inte vara samma tid. Även ett nattfönster som inte passerar midnatt stöds.
- Nattintervall: 5, 10, 15, 20, 30 eller 60 minuter. Standard 15. Dagintervallet är fast fem minuter.
- Försprång: 0–120 sekunder, standard 60. Tidszon är svensk tid med automatisk sommar- och vintertid.
- Hämtningstid: 10–60 sekunder, standard 60. Blockerande nätverksanrop kan fortfarande överskrida budgeten; måste mätas på hårdvaran.
- NTP-server: standard pool.ntp.org.
- Wi-Fi-namn och lösenord, Pelyr-nyckel samt konfigurationsnätverkets namn och lösenord.

Tomma lösenords-/nyckelfält behåller sparade värden. För öppet hemnätverk används den uttryckliga kryssrutan. Tomt Wi-Fi-namn använder tidigare TRMNL-uppgifter från wificaptive. Ny Pelyr-nyckel ersätter den tidigare; annars används din befintliga secrets.h tills en nyckel sparats på sidan. Hemligheter återges inte i formuläret.

Inställningarna skrivs som en sammanhängande post i NVS-namnrymden vesseldisplay. Befintliga TRMNL-inställningar ändras inte. Vid ändrad position eller radie startas fartygens upptäcktstider om eftersom området ändrats. Sparade parametrar överlever vanlig USB-installation; full flashradering tar bort dem. Fabriksåterställningsknapp är ännu inte implementerad.

## Klockans typsnitt

src/clock_face.h innehåller det stora rastertypsnittet för klockläget, src/gloucester_clock.h det mindre för fartygssidan. Ingen typsnittsfil eller bild hämtas under drift. Tidigare clock_assets.h och konverteringsverktyget finns kvar som äldre material och används inte av den nya klockan. För att återskapa stora fontfilen från din lokala GLECB.TTF: installera Pillow och kör `py tools/generate_clock_face.py GLECB.TTF src`. Originalfonten ska inte läggas i GitHub eller i releasepaket.

## Verifiering och kvarvarande arbete

Datortester har verifierat fartygsurval, tillfälligt SVEA-undantag, ankringsfilter, giltiga parametrar, dag/nattschema, fryst sluttid och femminutersreserv vid saknad NTP. Formuläret har testats med simulerade Wi-Fi-/webb-/NVS-anrop: fältvalidering, tokenkontroll, HTML-escaping, hemligheter som inte visas, sparande och avstängning av radion. Mocktestet verifierar inte verklig radio, flashlagring eller ArduinoJson.

Fullständigt ESP32-bygge och prov på displayen återstår i ditt Windows-projekt. Kontrollera att nätverket kommer upp, sidan går att nå, sparade värden finns kvar efter omstart, nätverket stängs och SVEA döljs vid nästa bild. Testa därefter återgång till normal dvala. Den extra startbilden och första schemauppdateringen får ligga mindre än fem minuter från varandra. Vanlig drift följer tidsfrasernas femminuters-/nattschema; faktisk bildtid varierar med väckningsfel och hämtningstid. Ingen väntespärr håller enheten vaken till exakt bildtid.

Batterimätning, batterivarning och full fabriksåterställning ingår inte i denna version. Minnesgränserna är fortsatt 32 fartyg, åtta källidentifierare och 32 kB per HTTP-svar. Trunkerat svar, full tabell och saknad attribution ger klockläge med felikon. Källangivelsen behålls i halv storlek längst ner till höger.

## Korrigering i 0.3.4

Skärmminnet reserveras före nätverkshämtning för att minska risken för fragmentering. En omedelbar startbild visar versionsnummer innan Wi-Fi/TLS används. Misslyckad skärmallokering avbryter inte längre startens konfigurationsförsök. USB-logg skriver ledigt heapminne före och efter hämtning. Denna ändring adresserar en möjlig orsak till utebliven start i 0.3.0; orsaken är ännu inte bekräftad på hårdvaran.

## Apppartition i 0.3.4

Den uppladdade 0.3.1-binären är 1 348 288 byte, större än standardpartitionens 1 310 720 byte. Byggets storleksrad räknade mindre än den kompletta binären. 0.3.4 använder vessel_partitions.csv med en 2 MiB factory-app på samma startadress 0x10000. NVS ligger kvar på 0x9000 med storlek 0x5000. Wi-Fi och sparade parametrar ska därmed behållas utan flashradering. OTA-uppdatering ingår inte. Kopiera både platformio.ini och vessel_partitions.csv till projektets huvudmapp. Gör PlatformIO Clean, bygg och ladda upp. Fullständigt prov på displayen återstår.

## Ändringar i 0.3.4

Skärmbufferten behålls genom start, konfigurering och första ordinarie uppdatering i stället för att frigöras och återallokeras efter webbserverns nätverksarbete. Detta adresserar en möjlig orsak till kvarliggande startbild; hårdvarutest återstår. Klockraden använder samma typsnittsstorlek som namnet: Roboto Black 32 vid ett fartyg och 24 vid två. Noteringen om extra fartyg flyttas till övre högra delen för att ge den större tidsraden eget utrymme.

## AIS-presentation i 0.3.4

Djupgåendet visas inte. Fart och kurs kombineras utan rubriker, exempelvis `11.6 knop - 097°`. Saknas en uppgift visas bara den andra.

Destinationshamnen saknar prefixet Till och visas även när den är Norrköping: `SENRK - Norrköping, Sweden` eller `DEKEL - Kiel, Germany`. Ett lokalt register innehåller 17 520 hamnposter från UNECE UN/LOCODE 2024-2, via datasets/un-locode, ODC PDDL 1.0. Registerkällan och CSV-underlaget finns i data. Koder matchas utan hänsyn till stora/små bokstäver och mellanslag. Fritext och okända koder behålls utan gissat hamnnamn. Flera hamnkoder i ett fritextfält tolkas inte som en säker destination. Hamntexten får högst två rader; en alltför lång andra rad avslutas med ellips.

ETA visas när både datum/tid och statiska uppgiftens UTC-mottagningstid är giltiga: `ETA: 16 oktober 14:30`, utan årtal, i svensk lokal tid. AIS saknar årtal. Internt väljs den giltiga kalenderdag i mottagningsåret eller närmast angränsande år som ligger närmast mottagningstiden. Detta är en tolkning, inte ett årtal som API:t uppgett. En passerad men giltig ETA kan visas; den är fartygets rapporterade uppgift, inte en garanti för aktuell ankomst. Saknad eller ogiltig ETA utelämnas. Ingen avgångshamn gissas.

Från 0.3.5 kopieras endast main.cpp och den nya gloucester_clock.h. Behåll dina befintliga klockbilder och hemlighetsfiler. För återställning innehåller paketet samtliga tio src-filer. Behåll den större partitionstabellen från 0.3.2. Ett ändrat fartygsminne rensas genom vanlig omstart efter uppladdning.

Datortester av datum, tidszon, hamnuppslag och layout med riktiga bb_epaper-typsnitt är godkända. Verklig trafik och återgivning på displayen ska kontrolleras efter installation.

## Tid och RC-kalibrering i 0.3.5

NTP begärs vid varje timeruppvaknande innan AIS hämtas. Displayen väcks vid det angivna försprånget, normalt en minut före tidsfrasen, och uppdateras direkt när hämtningen är klar. Därefter går den i djup dvala. Den extra förberedelsemarginalen på 70 sekunder och väntan i lätt dvala efter normal hämtning har tagits bort. Exempel: väckning omkring 14:44, färdig hämtning 14:44:02, bilden visar 14:45.

RC-timerns korrigering räknas om vid första giltiga timeruppvaknandet efter uppstart och sedan när minst kalibreringsintervallet har gått. Standard fyra timmar; konfigureringen tillåter 1–24 timmar. Gamla sparade inställningar som saknar parametern får standardvärdet utan att andra värden förloras. NTP rättar aktuell tid även mellan kalibreringstillfällena.

Före djup dvala sparas UTC-start, förväntad väckning och det faktiskt programmerade timerintervallet. NTP-callbackens UTC-tid minskas med esp_timer-tiden sedan boot för att uppskatta faktisk väckningstid. Nätverksväntan räknas därför inte som RC-drift. esp_timer börjar tidigt i appstarten; bootloaderns korta starttid kan ge en liten systematisk avvikelse som behöver verifieras på hårdvaran.

Ny timerfaktor är programmerat intervall / uppmätt faktisk sovtid. Exempel: en 240-sekunderstimer som tar 245 verkliga sekunder ger faktor 240/245; nästa önskade sovtid multipliceras med denna faktor. Faktorn sparas i RTC-minne mellan dvalaperioder och återställs vid omstart.

Kalibrering kräver lyckad NTP både före föregående dvala och vid aktuell väckning. Mätningar kortare än 30 sekunder eller faktorer utanför 0,8–1,2 avvisas. Vid saknad NTP/ogiltigt prov behålls föregående faktor och förfallen kalibrering provas igen vid följande väckningar. Aktuell tid kan vid NTP-fel fortsätta med intern klocka och varningssymbol.

Funktionen försöker inte vänta ut en för tidig väckning efter hämtningen. En alltför sen väckning som missat hela tidsfrasintervallet använder aktuell tidsfras. Samma tidsfras schemaläggs inte igen efter en tidig väckning. Konfigurationsfönstret efter omstart stänger fortfarande vid sin frysta klockgräns; ändrat kalibreringsintervall förlänger det inte.

Datorprov är godkända för långsam/snabb timer, borttagen nätverksväntan, 1-/4-timmarsintervall, ogiltiga mätningar, återförsök och formulärsparande. Fullständigt ESP32-bygge samt väckningsprecision och energibesparing på displayen återstår. USB-loggen skriver väckningsfel, ny faktor vid kalibrering och nästa timerintervall. Inga nycklar eller lösenord loggas.

## Synkronisering från VS Code, 16 oktober 2026

GitHub har kompletterats med filerna som saknades från användarens backup261016.zip: aktuella komprimerade klockbilder och ritkod, offentliga CA-certifikat samt PlatformIOs standard-README-filer. Programkoden, platformio.ini och partitionstabellen var byte för byte identiska med 0.3.5. Ingen ny programversion skapas. Hemliga nycklar/lösenord ingår inte och ligger fortsatt lokalt. Klockbildernas 24 RLE-dataströmmar har kontrollerats mot 800×200 respektive 800×280 pixlar. Original-PNG ingick inte i säkerhetskopian. Äldre versions-ZIP-filer lämnas oförändrade.


## Gloucester i version 0.3.6

Fartygssidans tidsrad använder Gloucester MT Extra Condensed Regular som ett lokalt rastertypsnitt med fyra gråtoner. Samma storlek (148 pixlars em) används för ett/två fartyg och för alla uttryck. Fem över halv tolv är 742 pixlar brett; den bredaste frasen Fem över halv elva är 756 pixlar. Texten centreras horisontellt efter sin synliga bredd, med minst 20 pixlars kantmarginal. Ingen avslutande punkt visas på fartygssidan. Huvudklockans bilder ändras inte.

Klockbandet upptar y=316–453, ovanför den oförkortade källangivelsen längst ner till höger. Informationsdelen har högst fem rader med 40 pixlars baslinjeavstånd. Längd/bredd hålls på samma rad med mindre typsnitt vid behov. Fart/kurs och hamn följer därefter; hamn kan använda två rader. Giltig ETA prioriteras före fartygstyp. Saknade uppgifter lämnar inga tomrader. En för lång ETA får mindre typsnitt för att inte klippas.

Alla 144 tidsuttryck och layouten för ett/två fartyg har datortestats med riktiga bb_epaper-typsnitt och minneskontroll. Tät information med lång hamn, kompletta mått och ETA har kontrollerats mot det reserverade klockbandet. En/två rader källangivelse har också kontrollerats. Fullständigt ESP32-bygge, faktisk läsbarhet och hårdvaruprov återstår i Windows-projektet. Förhandsvisningar finns i previews.


## Ändring i 0.3.7

Klocktexten på fartygssidan centreras horisontellt efter den faktiska bredden på synliga textpixlar: x=(800-bredd)/2. Typsnittsstorlek och baslinje behålls. Båda kanterna skiljer högst en pixel när bredden är udda. Alla 144 uttryck har kontrollerats. Huvudklockans färdiga bilder ändras inte. Fullständigt ESP32-bygge och kontroll på displayen återstår.

## Tydligare status i 0.3.8

Symbolerna har kvar sin 24×24-pixlarsyta men har nu egna rasteretiketter. WIFI med överstrukna radiovågor betyder att senaste Wi-Fi-anslutningen misslyckades. AIS med varningstriangel betyder att nätverket fungerade men att fartygsdata inte kunde visas, exempelvis API-, certifikat- eller källangivelsefel. TID med klocka och utropstecken betyder utebliven NTP-synkronisering. När Wi-Fi saknas kan både WIFI och TID visas. AIS visas inte enbart för att klockan saknar betrodd tid och hämtningen därför inte kunde göras. Symbolerna visas som tidigare utanför startens konfigurationspresentation och tas bort när respektive funktion fungerar. Se previews/statussymboler.png (verklig storlek samt förstoring). Pixelgränser är datortestade; kontroll på displayen återstår.
