# Specifikation för VesselDisplay

Status: Uppdaterat utkast 19 oktober 2026, baserat på användarens beslut och genomförda prototyptester. Den nya Pelyr-versionens fullständiga funktion och återstående hårdvarukrav behöver verifieras.

## 1. Syfte och målgrupp

VesselDisplay ska visa tiden och information om fartyg på en batteridriven, fristående TRMNL (OG) i Kvarsebo. Displayen placeras vid ett fönster mot Bråviken. Informationen ska kunna läsas på avstånd utan att användaren behöver interagera med displayen.

## 2. Omfattning

All programvara ska köras på displayens inbyggda processor. Displayen ska själv hämta data och skapa innehållet. Ingen separat dator, lokal server eller anslutning till TRMNL:s molntjänst ska behövas.

Lösningen har två visningslägen: klockläge och fartygsläge. Den ska även ha lokal konfigurering om hårdvaran medger det. Programvaran uppdateras via USB, med sparade inställningar bevarade. Trådlös programvaruuppdatering ingår inte.

## 3. Visningslägen och fartygsbevakning

### 3.1 Val av läge

Klockläget är standard när inget fartyg är aktuellt för visning. Fartygsläget används när minst ett fartyg med tillgängliga AIS-data finns inom den konfigurerade radien och inte har passerat tidsgränsen för visning.

Fartyg vars namn är ”SVEA” ska normalt aldrig visas eller räknas bland ytterligare fartyg. Undantag: i den första, direkta presentationen efter uppstart med strömbrytaren eller annan omstart tillåts SVEA för felsökning. Övriga regler, inklusive radie, prioritering av de två närmaste och förbudet mot ankrade fartyg, gäller fortfarande. Undantaget upphör före nästa schemalagda uppdatering och aktiveras aldrig av normalt timeruppvaknande ur dvala. Hela namnet matchas utan hänsyn till stora/små bokstäver och omgivande mellanslag; ”SVEABORG” omfattas inte av undantaget.

Alla övriga AIS-fartyg inom radien omfattas, oavsett fartygstyp eller synlighet från fönstret, med undantag för fartyg vars senaste kända AIS-navigationsstatus är ”ankrat” (kod 1). Dessa ska aldrig visas och ska inte räknas bland ytterligare fartyg. Noll knop innebär inte i sig att ett fartyg är ankrat. Okänd navigationsstatus utesluter inte ett fartyg. När en ny status inte längre anger ankrat kan fartyget visas igen, om övriga villkor är uppfyllda. Vistelsetiden nollställs inte av statusbytet.

Ingen ytterligare geografisk avgränsning till Bråviken ska göras. Standardradien ändras till 4 km från positionen 58.638306, 16.630469, angiven av användaren. Radien avser en cirkel. Datakällans hämtningsrektangel får vara större för att fånga positioner efter utträde; den bestämmer inte vilka fartyg som visas. Det tidigare konfigurationsintervallet 5–10 km tas bort. Konfigurationssidan i version 0.3.0 tillåter 0,1–20 km; stora områden måste kontrolleras mot prototypens minnes- och svarsgränser.

### 3.2 Flera fartyg

Högst två fartyg visas med detaljer samtidigt. De två närmaste bland de fartyg som är aktuella för visning prioriteras. Det närmaste visas till vänster och det näst närmaste till höger. Detta gäller även när fler än två fartyg finns. Om fler återstår visas en liten notering längst ner med antalet utöver de två som visas, exempelvis ”3 ytterligare fartyg”. Fartyg som dolts på grund av tidsgränsen räknas inte med i noteringen.

### 3.3 Vistelsetid och sparat tillstånd

Ett fartyg ska sluta visas när dess sammanhängande vistelse i området överstiger en konfigurerbar tidsgräns, som är en timme som standard. Om inga andra fartyg återstår visas klockläget.

Om fartyget lämnar området och senare återkommer ska det visas igen, med vistelsetiden räknad från den nya ankomsten. Tiden räknas från när displayen först upptäcker fartyget i området.

Vistelsetiden räknas med faktisk förfluten tid, utan klockvisningens försprång. När NTP saknas används den interna klockan. En NTP-justering av kalenderklockan ska inte ändra redan uppmätt vistelsetid.

Senaste positioner och upptäcktstidpunkter ska behållas mellan uppvaknanden ur dvala men behöver inte överleva omstart. Ett fartyg ska inte döljas enbart för att AIS-positionen är gammal. Senast kända position används tills en ny position visar att det lämnat området eller visningstidsgränsen passerats. Vid misslyckad AIS-hämtning gäller felbeteendet i avsnitt 7.

## 4. Information och presentation

### 4.1 Gemensamt

Displayen används liggande. Fartygsläget använder svart text på vit bakgrund. Klocklägets rastertypsnitt använder fyra gråtoner: svart, mörkgrått, ljusgrått och vitt. All text och bildtext ska vara stor och lättläst. Läsbarhet prioriteras framför att visa alla uppgifter.

Målet är att klockan ska kunna läsas på fyra meters avstånd och fartygsinformationen på tre meters avstånd. Detta ska utvärderas på den faktiska displayen, både med ett och två fartyg.

### 4.2 Klockläge

Tiden visas som svensk text i 12-timmarsformat, utan datum eller avslutande punkt. Från 0.3.9 ersätter rasteriserade bokstäver de 24 tidigare klockbilderna.

- Gloucester MT Extra Condensed Regular, samma typsnitt och tidsuttryck som på fartygssidan. Fast storlek 242 pixlar för alla uttryck, med typsnittets kerning och fyra gråtoner (0, 85, 170, 255).
- Alltid två horisontellt centrerade rader. Två ord: radbrytning efter första ordet. Tre eller fyra ord: radbrytning efter andra ordet. Exempel: ”Fem över” / ”halv tolv”.
- Fasta baslinjer y=211 och y=426 på 800×480 pixlar. Minst 15 pixlars marginal till textens synliga pixlar runt om, utan individuell skalning eller anpassning av radavstånd mellan uttrycken. För kortare rader är sidomarginalen större eftersom de centreras.
- Minuterna 00–20 använder aktuell timme; minuterna 25–55 nästa timme. Timmen visas i 12-timmarsform. Inledande versal, ingen slutpunkt.
- Det stora rastertypsnittet och dess kerningtabell ligger lokalt i src/clock_face.h; original-TTF publiceras inte. Ingen extern tjänst krävs för att rita texten. Sparade inställningar bevaras vid USB-uppdatering.
- Felindikatorer och startens tillfälliga konfigurationsband får överlagras separat. Marginalkravet avser klocktexten i vanlig visning. Fartygssidans mindre Gloucester-text behålls.

| Tidpunkt | Text |
| --- | --- |
| 01:00 eller 13:00 | Klockan är ett |
| 06:35 eller 18:35 | Fem över halv sju |
| 08:25 eller 20:25 | Fem i halv nio |
| 03:15 eller 15:15 | Kvart över tre |
| 12:05 eller 00:05 | Fem över tolv |
| 12:15 eller 00:15 | Kvart över tolv |

Tidpunkten som visas bestäms av uppdateringsschemat och försprånget i avsnitt 5.

### 4.3 Fartygsläge

Ingen karta visas. Ett ensamt fartyg använder hela bredden med större text. Två fartyg visas sida vid sida i två kolumner.

Följande uppgifter önskas när de finns tillgängliga och får plats:

| Uppgift | Betydelse och format | Prioriterad vid utrymmesbrist |
| --- | --- | --- |
| Namn | Fartygets namn | Ja |
| Storlek | Längd i meter och dödvikt, DWT, i ton | Ja |
| Fart och kurs | Fart i knop och kurs i grader, exempelvis 085° | Ja |
| Avgångshamn | Hamnen fartyget senast lämnade | Ja |
| Destinationshamn | Hamnen fartyget är på väg till | Ja |
| Registreringsland | Flaggstat | Nej |
| Fartygstyp | Exempelvis tankfartyg eller bulkfartyg | Nej |
| Last | Faktisk last om tillgänglig | Nej |
| Avgångstid och datum | När fartyget lämnade avgångshamnen | Nej |
| Beräknad ankomsttid och datum | För destinationshamnen | Nej |

Saknade, ogiltiga eller otillgängliga uppgifter utelämnas helt, inklusive rubrik och reserverat radutrymme. Ingen informationsrad ska visa ”Okänd”. Om namnet saknas används ”MMSI” följt av fartygets identifieringsnummer som rubrik. Återstående informationsrader placeras efter varandra med tydligt radavstånd. Fartygsnamnet är större än informationstexten; informationstext och typsnitt måste stödja å, ä och ö utan överlappande rader. Ett fartyg använder större namntext än tvåkolumnsläget. Sekundära uppgifter som inte får plats utelämnas; inga växlande informationssidor används.

Längd och bredd får visas i meter när de finns. Djupgående ska inte visas. Fartygstyp översätts till svenska när den kan identifieras. Noll knop är en giltig uppgift. DWT, avgångshamn och faktisk last ska inte gissas eller ersättas med andra mått. ETA visas utan årtal, i svensk lokal tid, när AIS-datumet och mottagningstiden kan tolkas. Den är rapporterad, inte garanterad aktuell.

Rubriker och beskrivande text ska vara svenska. Fartygsnamn och hamnnamn behålls som i datakällan. Namn som inte får plats på en rad kapas i slutet och avslutas med ”…”, utan radbrytning eller minskad textstorlek.

Avgångs- och ankomsttider visas i svensk lokal tid med datum och numerisk tid i 24-timmarsformat, exempelvis ”12 oktober 14:30”. Avståndet till displayen ska inte visas.

Tiden visas i svensk klartext på en rad längst ner, med samma försprång som i klockläget. Tidsraden använder Gloucester MT Extra Condensed Regular, rasteriserat vid 148 pixlars em i fyra gråtoner. Storleken är densamma för alla tidsuttryck och för ett/två fartyg. Tillgänglig bredd är 760 pixlar. Texten centreras horisontellt med minst 20 pixlars kantmarginal. Ingen punkt avslutar fartygssidans klocktext. Noteringen om ytterligare fartyg ska inte krocka med tidsraden.

Klockraden och källangivelsen har egna utrymmen längst ner. Källangivelsen hämtas från datakällans aktuella källregister och visas för alla källor som ingår i de visade uppgifterna. Textens bredd och höjd ska vara hälften av version 0.2.0 (Roboto Black 10 skalat 1:2 med fyra gråtoner). Texten högerställs allra längst ner till höger, utan marginal mot högerkant eller nederkant. Den får brytas på flera rader men inte kapas så att attribution saknas. Den källangivelse som erhölls i användarens Pelyr-test var ”AIS data from Pelyr (pelyr.com), Pelyr Data Licence 1.2”.

## 5. Uppdateringsschema

Utanför nattiderna är intervallet fast fem minuter och kan inte ändras. Nattens start- och sluttid samt nattintervallet är konfigurerbara. Standard är 22:00–07:00 svensk lokal tid med 15 minuters intervall. Nattintervallet gäller båda visningslägena och får inte vara kortare än fem minuter.

Skärmen ska uppdateras före den schemalagda tidpunkt vars tid visas. Försprånget är konfigurerbart och är en minut som standard. Exempel:

- Dag: uppdateringen 12:04 visar redan ”Fem över tolv.”
- Natt: med 15 minuters intervall visar uppdateringen 00:14 redan ”Kvart över tolv.”

Samma försprång används i fartygslägets tidsrad. Det påverkar inte faktisk NTP-tid, fartygens vistelsetid eller deras avgångs- och ankomsttider.

Displayen ska vakna vid det inställda försprånget, normalt en minut före tidsfrasen. Den hämtar NTP och AIS och uppdaterar skärmen direkt när allt är klart, varefter djup dvala börjar. Ingen ytterligare 70-sekundersmarginal eller väntan till exakt bildtid används. Normal schemakadens är fem minuter eller nattintervallet, men faktisk tid mellan bilder kan variera med väckningsfel och nätverkslatens. Den tidigare absoluta femminutersspärren ersätts av detta direkta uppdateringsbeteende.

Upptäckt av fartyg får dröja till nästa uppdatering, normalt upp till fem minuter och under natten upp till det konfigurerade nattintervallet.

## 6. Tidbas, dvala och batteri

### 6.1 Tid och kalibrering

Displayen ska normalt vara i dvala och väckas med den inbyggda RC-klockan. Vid varje uppvaknande ska aktuell tid kontrolleras via NTP. Standardserver är `pool.ntp.org` och servern ska vara konfigurerbar.

NTP kontrolleras vid varje timeruppvaknande och rättar aktuell tid. RC-timerns korrigering räknas om vid första giltiga timeruppvaknandet efter uppstart och därefter normalt var fjärde timme. Intervallet är justerbart 1–24 timmar på konfigurationssidan. Kalibreringen jämför förväntad väckning med väckningstid uppskattad från NTP-svaret minus förfluten esp_timer-tid sedan boot. Timerfaktorn beräknas som programmerad tid dividerat med verklig uppmätt sovtid och multipliceras med nästa önskade intervall. Acceptabel väckningsprecision efter kalibrering är ±10 sekunder från den planerade uppvakningstidpunkten.

Kalibreringen ska behållas mellan dvalaperioder men behöver inte sparas beständigt över omstart eller urladdat batteri.

Alla svenska tider följer `Europe/Stockholm` med automatisk växling mellan sommar- och vintertid.

### 6.2 Energiförbrukning

Strömförbrukningen ska hållas så låg som möjligt. Målet är så lång batteritid som möjligt; en månads drift på en laddning är acceptabelt. Batteritiden måste verifieras på faktisk hårdvara.

Den sammanlagda tidsgränsen för anslutning och datahämtning vid ett uppvaknande ska vara konfigurerbar med 60 sekunder som standard. När gränsen nås avbryts försöket, relevanta reservbeteenden tillämpas och displayen återgår till dvala efter eventuell skärmuppdatering.

## 7. Fel och statusindikering

| Situation | Beteende |
| --- | --- |
| Internetanslutning eller AIS-hämtning misslyckas | Visa klockläget med en liten anslutningsfelsymbol. Försök igen vid varje schemalagd uppdatering. |
| NTP misslyckas men tidigare tid finns | Fortsätt med RC-klockans uppskattade tid och senaste korrigeringen. Visa en liten symbol i ett hörn för utebliven tidssynkronisering. |
| NTP misslyckas efter omstart och tillförlitlig tid saknas | Visa en text som förklarar att displayen inte vet vad klockan är, i stället för ett klockslag. Använd femminutersintervallet tills lokal tid är känd. |
| AIS fungerar men tillförlitlig tid saknas | Visa fartygsinformation; ersätt tidsraden med text om okänd tid. Vistelsetiden räknas med den interna klockan. |
| Batterinivån är under 10 procent | Visa en liten batterivarningssymbol. |

Batterivarningen och NTP-symbolen ska kunna visas i båda visningslägena. Alla statusindikatorer ritas helt innanför skärmkanterna, med marginal till ram och innehåll. Nätverks-/datafel markeras med en liten överkryssad anslutningssymbol; utebliven NTP-synkronisering markeras med en liten klockvarning. De tidigare avklippta texterna ”AIS!” och ”NTP?” används inte. Felindikatorer tas bort när respektive funktion fungerar igen. Efter återställd AIS-hämtning väljs läge utifrån aktuella fartyg.

## 8. Datakällor

Pelyr OPEN-AIS HTTPS API används som primär datakälla. Displayen hämtar en sammanställd ögonblicksbild med senaste mottagna positioner och lagrade statiska fartygsuppgifter, i stället för att lyssna på en AIS-ström under varje uppvaknande. AISStream användes i tidigare prototyper och ingår inte som automatisk reservkälla i nästa version.

Områdesanropet `GET /v1/vessels?bbox=...` används och cirkelradie samt navigationsstatus kontrolleras lokalt. Användarens API-nyckel har HTTPS-åtkomst och anges lokalt; den ska inte publiceras på GitHub. HTTPS-serverns certifikat verifieras med en betrodd CA och tillförlitlig tid.

Fartygsnamn, längd, bredd, fart, kurs, fartygstyp, destination och djupgående används när de finns. Uppgifter som saknas utelämnas enligt avsnitt 4. Statiska uppgifter kan fortfarande saknas innan tjänsten har mottagit dem. DWT, faktisk last, avgångshamn och avgångstid kräver eventuella kompletterande källor; tillgängligheten är inte garanterad. Endast kostnadsfria tjänster får användas.

Källornas `license`-identifierare kopplas till `GET /v1/sources`. Källregistret får mellanlagras lokalt mellan dvalaperioder och uppdateras minst dagligen samt när en ny identifierare behöver slås upp. Fartygsdata som kräver attribution ska inte visas utan tillhörande källangivelse. Tjänstens användningsvillkor och aktuella källlicenser ska följas.

Användaren har verifierat API-täckning i området: SVEA återfanns 2,34 km från displayen med nio informationsfält och status 0. Datoranropet tog 0,25 sekunder. Detta är ett dataprov, inte en garanti för täckning, displayens hämtningstid eller batteritid. Tjänsten är för närvarande kostnadsfri; detta kan ändras.

## 9. Lokal konfigurering

Vid varje uppstart med strömbrytaren eller annan omstart hämtas tid och data, och en första presentation visas direkt med SVEA tillåten enligt 3.1. Därefter skapas ett tillfälligt eget Wi-Fi-nätverk (SoftAP) med en lokal konfigurationssida. Detta ska ske även om SVEA saknas eller internetanslutningen misslyckas. Timeruppvaknanden ur dvala ska inte aktivera nätverket.

Nätverket ska vara lösenordsskyddat. Första lösenordet anges lokalt i include/config_password.h och får aldrig publiceras. 8–63 utskrivbara ASCII-tecken krävs. Ingen oskyddad reservanslutning får öppnas vid saknat eller ogiltigt lösenord. Standardnamnet är VesselDisplay och sidan nås på http://192.168.4.1/. Nätverksnamn, det aktuella konfigurationslösenordet i klartext och webbadressen ska visas högst upp i startpresentationen och försvinna vid nästa bild. Långa lösenord radbryts utan att något tecken utelämnas. Hemnätverkets lösenord och API-nyckeln visas inte.

Alla justerbara användarparametrar ska finnas på sidan:

| Inställning | Standard eller begränsning |
| --- | --- |
| Wi-Fi-anslutning | Tidigare TRMNL-nätverk används tills eget nätverk anges; lösenord eller uttryckligt öppet nätverk |
| Pelyr API-nyckel | Användarens befintliga nyckel tills en ny sparas |
| Geografisk position | 58.638306, 16.630469; latitud −85 till 85, longitud −180 till 180 |
| Bevakningsradie | 4 km; sidan tillåter 0,1–20 km |
| Visningstidsgräns för fartyg | 60 minuter; sidan tillåter 5–1440 minuter |
| Nattens start och slut | 22:00–07:00; tiderna måste skilja sig |
| Nattintervall | 15 minuter; 5, 10, 15, 20, 30 eller 60 minuter |
| Försprång för skärmuppdatering | 60 sekunder; sidan tillåter 0–120 sekunder |
| NTP-server | pool.ntp.org |
| RC-kalibreringsintervall | Fyra timmar; 1–24 timmar |
| Tidsgräns för anslutning och datahämtning | 60 sekunder; sidan tillåter 10–60 sekunder |
| Konfigurationsnätverkets namn och lösenord | VesselDisplay och lokalt valt lösenord |

Dagintervallet är fast fem minuter och tidszonen är svensk tid. Dessa är inte ändringsbara användarparametrar. Klockans rastertypsnitt ändras via lokal generering, ombyggnad och USB-installation.

Sidan validerar alla fält före sparande. Inställningarna sparas beständigt tillsammans i separat NVS-namnrymd och överlever omstart, urladdat batteri och vanlig USB-installation utan flashradering. Tidigare TRMNL-inställningar ändras inte. Tomma hemlighetsfält behåller tidigare värden och hemligheter återges aldrig på sidan. Vid ändrad position eller radie nollställs fartygsminnet för det nya området.

Konfigurationsfönstrets sluttid bestäms av nästa schemalagda displayuppdatering inklusive det redan gällande försprånget. Tiden fryses innan sidan öppnas. Nätverket stängs då även om en klient är ansluten och oavsett om inställningar har sparats. Sparandet förlänger inte fönstret och stänger inte nätverket i förtid. Displayens första bild ligger kvar under konfigureringen. Vid saknad tillförlitlig tid stängs nätverket senast efter fem minuter.

Vid stängning läses sparade ändringar, data hämtas och en ny presentation visas utan SVEA-undantag. Därefter återgår enheten till vanlig självständig drift och dvala. Nätverks- och e-pappersarbete innebär att bilden kan visas en kort stund efter själva stängningen. Ändrat namn/lösenord för konfigurationsnätverket börjar användas vid nästa uppstart. Nya schemaändringar används för följande uppdateringar; de påverkar inte det redan öppnade fönstrets sluttid.

En direkt extra startpresentation och dess första schemalagda uppdatering får ligga mindre än fem minuter från varandra. I normal drift gäller från 0.3.5 direkt uppdatering efter hämtning enligt tidsfrasernas schema, utan väntespärr. Aktivering via extra knapp och fabriksåterställning återstår att implementera; de ingår inte i version 0.3.0.

## 10. Acceptanskriterier

Kriterierna nedan beskriver den fullständiga lösningens verifiering. Delar av klockan, USB-installation, Wi-Fi, NTP, dvala, fyrgråtonsbilder och datakällor har provats under utvecklingen. Alla kriterier är ännu inte verifierade för den kombinerade Pelyr-versionen.

| ID | Kontroll | Förväntat resultat |
| --- | --- | --- |
| A01 | Kör på TRMNL (OG) utan separat server och utan tillverkarens molntjänst. | Displayen hämtar data och skapar innehåll själv. |
| A02 | Tillför AIS-positioner innanför och utanför vald radie. | Endast fartyg inom 4 km är aktuella för visning; synlighet och fartygstyp påverkar inte urvalet. Navigationsstatus ankrat filtreras enligt A24. |
| A03 | Tillför noll, ett, två och fem visningsbara fartyg. | Klockläge vid noll; ett fartyg på hela bredden; två närmaste sida vid sida, närmast till vänster och näst närmast till höger; fem ger noteringen ”3 ytterligare fartyg”. |
| A04 | Låt ett fartyg passera visningstidsgränsen, lämna området och återkomma. | Fartyget döljs efter gränsen och visas igen med ny vistelsetid vid återkomst. |
| A05 | Låt AIS-positionen bli gammal utan att hämtningen misslyckas. | Fartyget behålls tills ny position visar utträde eller visningstidsgränsen passerats. |
| A06 | Kontrollera fartygsuppgifter med komplett respektive saknad data. | Enheter och format följer avsnitt 4; saknade uppgifter och deras rubriker utelämnas, och övriga rader flyttas ihop. Saknat namn ersätts med MMSI. |
| A07 | Visa långa namn och fler uppgifter än layouten rymmer. | Namn kapas med ”…”; sekundära uppgifter utelämnas utan växlande sidor eller mindre namntext. |
| A08 | Kontrollera klockuttrycken i avsnitt 4 och standardförsprånget dag och natt. | 12:04 visar ”Fem över tolv.”; 00:14 under nattintervallet visar ”Kvart över tolv.” Samma regel gäller fartygslägets tidsrad. |
| A09 | Kontrollera uppdateringslogg, även när hämtning blir klar tidigt och vid byte mellan dag och natt. | Skärmen uppdateras aldrig oftare än var femte minut; dagintervallet är fast och nattintervallet följer inställningarna. |
| A10 | Mät uppvaknanden efter RC-kalibrering och kontrollera varje lyckad NTP-hämtning. | Väckningen ligger inom ±10 sekunder och varje lyckad hämtning uppdaterar kalibreringen. |
| A11 | Bryt NTP efter lyckad synkronisering och testa även kallstart utan NTP. | RC-reservtid och symbol används i första fallet; text om okänd tid och femminutersintervall i andra. AIS-bevakning fortsätter när den fungerar. |
| A12 | Justera NTP-tiden medan ett fartyg bevakas. | Vistelsetiden påverkas inte av kalenderklockans justering eller visningens försprång. |
| A13 | Bryt internet eller AIS-hämtning och återställ anslutningen. | Klockläge med felsymbol; nytt försök varje uppdatering; symbolen försvinner när hämtning fungerar. |
| A14 | Överskrid tidsgränsen för anslutning och datahämtning. | Försöket avbryts, reservbeteendet används och displayen återgår till dvala. Standardgränsen är 60 sekunder för Wi-Fi, NTP och datahämtning tillsammans. |
| A15 | Kontrollera sommar- och vintertid samt fartygens tidsformat. | Europe/Stockholm används; fartygstider visas med datum och numeriskt 24-timmarsformat. |
| A16 | Sänk batterinivån under 10 procent i båda lägena. | Batterivarningssymbol visas. |
| A17 | Konfigurera, starta om och uppdatera programvaran via USB. | Inställningarna behålls; RC-kalibrering och fartygstillstånd behöver inte överleva omstart. |
| A18 | Testa omstart och timeruppvaknande, sparande samt passerad schematid med ansluten klient. | Omstart visar extrabild och öppnar skyddad konfigurering. Timeruppvaknande gör inte det. Nätverket stängs vid fryst schematid oavsett klient/sparande; utan NTP gäller högst fem minuter. Sparade ändringar finns kvar. |
| A19 | Läs displayen på fyra respektive tre meters avstånd. | Klockan och fartygsinformationen bedöms mot läsbarhetsmålen, även med två fartyg och tidsrad. |
| A20 | Mät batteritid vid dokumenterade driftförhållanden. | Minst en månads drift på en laddning är acceptabelt; längre batteritid eftersträvas. |
| A21 | Visa samtliga 144 kombinationer av femminutersuttryck och timme. | Rätt överbild och timbild väljs, inklusive byte till nästa timme från minut 25 och runt tolv; inledande versal och avslutande punkt finns i bildtexten. |
| A22 | Visa klocktext i fyra gråtoner. | Alla 144 uttryck använder 242 pixlar, två fasta rader och minst 15 pixlars marginal. Gråtoner och läsbarhet kontrolleras på faktisk hårdvara. |
| A23 | Bygg och installera rastertypsnittsklockan via USB. | Texten ersätter bilderna och sparade inställningar finns kvar; texten kräver ingen extern tjänst under drift. |
| A24 | Tillför ankrat fartyg (status 1), fartyg med 0 knop och status 0 samt fartyg med okänd status. | Ankrat fartyg visas och räknas aldrig; 0 knop eller okänd status utesluter inte i sig ett fartyg. Byte bort från ankrat följer övriga urvalsregler. |
| A25 | Hämta Pelyr-snapshot och källregister. | Uppgifter hämtas utan strömlyssning, sparade uppgifter används enligt avsnitt 3, och alla tillämpliga källangivelser visas. |
| A26 | Visa ett och två fartyg med å, ä, ö, långa namn, många eller få uppgifter samt samtliga felindikatorer. | Inga rader överlappar, namn kapas med ellips, okända rader saknas, footer har eget utrymme och statusindikatorer ligger helt innanför skärmen. |

| A27 | Tillför SVEA, svea med omgivande mellanslag, och SVEABORG. | SVEA tillåts bara i första presentationen efter omstart, aldrig om ankrad; från nästa schemauppdatering visas eller räknas SVEA inte. SVEABORG omfattas av vanliga urvalsregler. |
| A28 | Visa källangivelsen. | Texten är skalad 1:2 jämfört med 0.2.0, komplett och placerad utan marginal längst ner till höger. |

| A29 | Byt parametrar på den skyddade sidan; lämna hemlighetsfält tomma, försök ogiltiga värden och starta om. | Giltiga värden sparas; hemligheter behålls och visas inte. Ogiltiga värden sparas inte. Nya inställningar överlever omstart. |

## 11. Öppna frågor och teknisk verifiering

- Positionen är nu angiven av användaren. Verifiera radie och avståndsberäkning mot denna position och faktisk trafik.
- Verifiera TRMNL (OG):s processor, minne, displaydrivrutin, RC-tidbas, dvala, beständiga lagring, knappar och möjlighet till egen firmware via USB.
- Verifiera att lokal Wi-Fi-konfigurering och aktivering via knapp är möjliga på hårdvaran.
- Verifiera Pelyrs HTTPS-hämtning, CA-verifiering, minnesåtgång, källangivelse och tidsbudget på displayen. Tolka inte frånvaro i en snapshot som ett bevis på geografiskt utträde. Hantering av gammal position och begränsat lokalt fartygsminne måste verifieras över längre drift.
- Identifiera eventuella kostnadsfria kompletterande källor, särskilt för DWT, faktisk last, avgångshamn och avgångstid. Tillgängligheten är inte garanterad.
- Fastställ tillåtna värden för försprång, nattintervall, visningstidsgräns och hämtningstidsgräns. Försprång och tidig visning måste kunna förenas med minst fem minuter mellan skärmuppdateringar och byten mellan dag och natt.
- Fastställ hur mycket tidigare displayen behöver vakna för nätverksanslutning och datahämtning samt hur RC-kalibreringen mäts i praktiken.
- Verifiera att prioriterade fartygsuppgifter och tidsraden ryms med läsbar text, särskilt med två fartyg. Detaljerad prioritering om inte ens dessa uppgifter ryms är ännu inte beslutad.
- Fastställ testförhållanden för batteritid och läsbarhet och verifiera målen på faktisk hårdvara.

### Bildbaserat klockläge: återstående verifiering

- Verifiera rätt fyrgråtonsprofil på användarens TRMNL OG (2-bit), kontrast, uppdateringstid, minnesmarginal och batteriförbrukning. Datorverifierade bildfiler och bildkod ersätter inte hårdvarutest.


Version 0.3.0 har datortestats för urval, inställningsgränser, schema och portalens formulär med simulerade radio-/webb-/NVS-anrop. Fullständigt ESP32-bygge, verklig NVS-lagring, anslutning och portalens avstängning måste fortfarande verifieras på användarens display. Batterimätning och sommartidsprov är uppskjutna enligt användarens önskemål.

Version 0.3.1 visar en kort startbild före första hämtningen, reserverar skärmminnet före TLS och öppnar fortfarande konfigurering efter misslyckad skärmallokering. Rapporterad utebliven start i 0.3.0 utreds; minnesorsaken är en hypotes som behöver verifieras på displayen.

Version 0.3.2 använder en 2 MiB factory-app i stället för standardens 1,25 MiB OTA-app, eftersom den verkliga uppladdade binären överskred den gamla partitionen. NVS-adress och storlek behålls. USB-installation används fortsatt; OTA ingår inte. Bootproblemet ska verifieras efter uppdatering av partitionstabellen.

Version 0.3.3 behåller skärmbufferten genom konfigureringen så att den inte behöver återallokeras efter nätverkets stängning. Noteringen om ytterligare fartyg visas uppe till höger för att ge den större klockraden utrymme. Kvarliggande startbild i 0.3.2 behöver verifieras efter ändringen; återallokering är en misstänkt orsak, inte en bekräftad diagnos.

### Beslut för AIS-presentation, version 0.3.4

- Djupgående tas bort från presentationen.
- Fart och kurs visas på samma rad utan rubriker: 11.6 knop - 097°. Saknad uppgift utelämnas.
- Destinationshamn visas utan Till-prefix; Norrköping ska också visas. Ingen avgångshamn visas eller härleds eftersom Pelyr inte erbjuder ett sådant fält.
- UN/LOCODE-koder kompletteras från lokalt hamnregister med namn och engelskt landnamn: SENRK - Norrköping, Sweden; DEKEL - Kiel, Germany. Okänd kod/fritext behålls. Hamntext får två rader med ellips på för lång andra rad.
- ETA prioriteras före fartygstyp och visas exempelvis ETA: 16 oktober 14:30, utan årtal, i svensk lokal tid. AIS-fältet är månad/dag/tid i UTC. Året väljs internt genom närmaste giltiga datum relativt statiska postens mottagningstid, bland mottagningsåret och dess grannår. Saknad/ogiltig ETA eller mottagningstid utelämnas; passerad giltig rapporterad ETA kan visas.
- Källangivelse för statiska uppgifter krävs även om enbart ETA visas.

Dessa presentationsbeslut ersätter äldre önskemål om avgångshamn och djupgående i avsnitt 4 och 8. Hamnregister: UNECE UN/LOCODE 2024-2 via datasets/un-locode, ODC PDDL 1.0. 17 520 hamnposter. Datortester för ETA, årsskifte, UTC/lokal datumgräns, vinter-/sommartid, saknade/ogiltiga värden, Norrköping/Kiel och layout är godkända. Hårdvarutest återstår.

Version 0.3.5 inför RC-timerkalibrering och direkt uppdatering efter hämtning. Kalibreringen kräver betrodd NTP-tid både före dvala och vid aktuell väckning. Ogiltigt eller uteblivet prov behåller korrigeringen och förfallen kalibrering provas igen. Sovtider under 30 sekunder och faktorer utanför 0,8–1,2 används inte för ny kalibrering. esp_timer börjar i tidig appstart; bootloaderns korta uppstartstid kan påverka mätningen något och ska verifieras på hårdvaran. Faktor och senaste kalibrering behålls i RTC-minne men återställs vid omstart. Datorprov för kalibreringsmatematiken, schemavalideringen och portalsparandet är godkända; fullständigt ESP32-bygge, ±10-sekundersmålet och energibesparingen återstår att verifiera på displayen.


### Release 0.3.6 – Gloucester på fartygssidan

Användarens GLECB.TTF (Gloucester MT Extra Condensed Regular) har rasteriserats för klockuttrycken med 28 tecken, fyra gråtoner och kerning. Originalfilen publiceras inte. Fem över halv tolv upptar 742 pixlar; den bredaste frasen Fem över halv elva upptar 756 pixlar. Alla 144 kombinationer ryms inom 760 pixlar, utan att kortare fraser får annan storlek. Fartygssidans tidsrad saknar avslutande punkt. Huvudklockans färdiga bilder behåller sin befintliga form och punkt.

Klockbandet reserverar y=316–453. Fartygsinformation har högst fem rader ovanför bandet, baslinjer 136, 176, 216, 256 och 296. Längd/bredd hålls på en rad, med mindre typsnitt om det behövs. Hamn får högst två rader. ETA visas när giltig och prioriteras före fartygstyp; sekundär information som inte får plats utelämnas. Källangivelsen är fortfarande komplett, i halv storlek, utan marginal nederst till höger. Kolumnavdelaren slutar ovanför klockbandet.

Detta ersätter tidigare krav på att fartygssidans klocktext ska vara lika stor som fartygsnamnet. Ingen ändring görs i NTP, RC-kalibrering, portal eller fartygsurval. Datortester med riktiga typsnitt och minneskontroll är godkända; fullständigt ESP32-bygge och kontroll på displayen återstår. Uppdatering från 0.3.5 kräver endast main.cpp och den nya gloucester_clock.h.


### Release 0.3.7 – centrerad klockrad

Klocktexten på fartygssidan ska centreras horisontellt på hela skärmen, efter synlig pixelbredd. Detta ersätter tidigare vänsterställning och fasta 20-pixlarsmarginal. Samma Gloucester-storlek och baslinje 430 behålls för alla uttryck och för ett/två fartyg. Vid udda bredd får marginalerna skilja en pixel. Huvudklockans färdiga bilder påverkas inte.

### Release 0.3.8 – begripliga statusindikatorer

Oförändrad yta 24×24 pixlar. Vänster hörn: WIFI och överstrukna radiovågor vid misslyckad Wi-Fi-anslutning; AIS och varningstriangel vid misslyckad fartygshämtning/presentation trots anslutning och betrodd tid. Höger hörn: TID och klockvarning vid utebliven NTP-synkronisering. Om flera funktioner fallerar kan båda hörnen markeras. AIS markeras inte när NTP är det enda kända felet och fartygshämtning inte kunde påbörjas. Små rasterbokstäver ersätter beroende av fontens baslinje. Tidigare gemensamma nätverkssymbol ersätts av dessa särskilda tillstånd. Inga ändringar i klockbilder, kalibrering eller uppdateringsschema.


### Release 0.3.9 – textklocka och synligt konfigurationslösenord

Avsnitt 4.2 ersätter tidigare bildkrav. Klockläget renderar två rader Gloucester med 242-pixlars storlek, 15-pixlars minsta marginal och fasta baslinjer 201/426. Alla 144 uttryck och lösenordsradbrytning upp till 63 tecken har datortestats med ritbiblioteket. Startbildens nätverksband visar konfigurationslösenordet tills nästa ordinarie bild. Endast detta tillfälliga nätverks lösenord visas. Fullständigt ESP32-bygge, fysisk läsbarhet och kontroll av att bandet försvinner vid övergången återstår. Äldre releaseavsnitt nedan/ovan beskriver respektive historiska version, inte det nya bildfria klockläget.


### Release 0.3.10 – översta klockraden sänks 10 pixlar

Godkänd förhandsvisning införs i klockläget: första baslinjen ändras från 201 till 211. Andra baslinjen är oförändrad, 426. Samma 242-pixlarsstorlek, kerning, centrering, radbrytning och minst 15 pixlars kantmarginal behålls. Ingen annan funktion ändras. Versionsmärkning och dokumentation uppdateras. Alla 144 uttryck har datortestats; ESP32-bygge och hårdvaruprov återstår.
