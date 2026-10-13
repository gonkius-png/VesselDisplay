# Specifikation för VesselDisplay

Status: Utkast baserat på användarens beslut. Tekniska förutsättningar återstår att verifiera.

## 1. Syfte och målgrupp

VesselDisplay ska visa tiden och information om fartyg på en batteridriven, fristående TRMNL (OG) i Kvarsebo. Displayen placeras vid ett fönster mot Bråviken. Informationen ska kunna läsas på avstånd utan att användaren behöver interagera med displayen.

## 2. Omfattning

All programvara ska köras på displayens inbyggda processor. Displayen ska själv hämta data och skapa innehållet. Ingen separat dator, lokal server eller anslutning till TRMNL:s molntjänst ska behövas.

Lösningen har två visningslägen: klockläge och fartygsläge. Den ska även ha lokal konfigurering om hårdvaran medger det. Programvaran uppdateras via USB, med sparade inställningar bevarade. Trådlös programvaruuppdatering ingår inte.

## 3. Visningslägen och fartygsbevakning

### 3.1 Val av läge

Klockläget är standard när inget fartyg är aktuellt för visning. Fartygsläget används när minst ett fartyg med tillgängliga AIS-data finns inom den konfigurerade radien och inte har passerat tidsgränsen för visning.

Alla AIS-fartyg inom radien omfattas, oavsett fartygstyp eller synlighet från fönstret. Ingen ytterligare geografisk avgränsning till Bråviken ska göras. Standardradien är 10 km och ska kunna ändras mellan 5 och 10 km.

### 3.2 Flera fartyg

Högst två fartyg visas med detaljer samtidigt. De två närmaste bland de fartyg som är aktuella för visning prioriteras. Om fler återstår visas en liten notering längst ner med antalet utöver de två som visas, exempelvis ”3 ytterligare fartyg”. Fartyg som dolts på grund av tidsgränsen räknas inte med i noteringen.

### 3.3 Vistelsetid och sparat tillstånd

Ett fartyg ska sluta visas när dess sammanhängande vistelse i området överstiger en konfigurerbar tidsgräns, som är en timme som standard. Om inga andra fartyg återstår visas klockläget.

Om fartyget lämnar området och senare återkommer ska det visas igen, med vistelsetiden räknad från den nya ankomsten. Tiden räknas från när displayen först upptäcker fartyget i området.

Vistelsetiden räknas med faktisk förfluten tid, utan klockvisningens försprång. När NTP saknas används den interna klockan. En NTP-justering av kalenderklockan ska inte ändra redan uppmätt vistelsetid.

Senaste positioner och upptäcktstidpunkter ska behållas mellan uppvaknanden ur dvala men behöver inte överleva omstart. Ett fartyg ska inte döljas enbart för att AIS-positionen är gammal. Senast kända position används tills en ny position visar att det lämnat området eller visningstidsgränsen passerats. Vid misslyckad AIS-hämtning gäller felbeteendet i avsnitt 7.

## 4. Information och presentation

### 4.1 Gemensamt

Displayen används liggande. Fartygsläget använder svart text på vit bakgrund. Klocklägets bilder får använda fyra gråtoner: svart, mörkgrått, ljusgrått och vitt. All text och bildtext ska vara stor och lättläst. Läsbarhet prioriteras framför att visa alla uppgifter.

Målet är att klockan ska kunna läsas på fyra meters avstånd och fartygsinformationen på tre meters avstånd. Detta ska utvärderas på den faktiska displayen, både med ett och två fartyg.

### 4.2 Klockläge

Tiden visas grafiskt som svensk text i 12-timmarsformat, utan datum. Klockläget byggs av två färdiga rasterbilder; programmet ritar inte bokstäver eller väljer typsnitt för klocktexten.

- Överbilden är 800 × 200 pixlar och placeras vid x=0, y=0. Den innehåller hela tidsuttrycket förutom timmen, exempelvis ”Fem över halv” eller ”Klockan är”.
- Underbilden är 800 × 280 pixlar och placeras vid x=0, y=200. Den innehåller enbart timordet samt avslutande punkt, exempelvis ”sju.”.
- Tillsammans fyller bilderna 800 × 480 pixlar. Ingen skalning eller beskärning sker på displayen.
- 24 bilder används: 12 överbilder för minuterna 00, 05, 10, 15, 20, 25, 30, 35, 40, 45, 50 och 55, samt 12 timbilder för ett till tolv.
- Överbilderna innehåller i denna ordning: ”Klockan är”, ”Fem över”, ”Tio över”, ”Kvart över”, ”Tjugo över”, ”Fem i halv”, ”Halv”, ”Fem över halv”, ”Tjugo i”, ”Kvart i”, ”Tio i”, ”Fem i”.
- Minuterna 00–20 använder aktuell timme; minuterna 25–55 använder nästa timme. Timmen visas i 12-timmarsform.
- Meningen börjar med versal och slutar med punkt. Bildtexten görs stor och centreras inom respektive bild; radindelning bestäms i bildoriginalet.
- Användaren skapar bildoriginal i Photoshop. Fyra gråtoner ska kunna användas. För utbyte används standard-BMP med 4 bitar per pixel och fyra palettfärger, eller indexerad PNG med 2 bitar per pixel. Vanlig standard-BMP har inte ett 2-bitarsläge. Prototypnivåerna är RGB 0, 85, 170 och 255; skärmens faktiska återgivning ska verifieras.
- Bilderna omvandlas på datorn till komprimerade data med 2 bitar per pixel och inkluderas i programvaran. Byte av bilder sker genom konvertering, ombyggnad och USB-installation. Ingen separat server eller bildhämtning under drift behövs. Sparade inställningar ska bevaras som vid andra USB-uppdateringar.
- Fel- och batterisymboler får överlagras på klockbilden enligt avsnitt 7. Bildmetoden gäller klockläget; fartygslägets mindre tidsrad får fortsätta att ritas som vanlig text.

| Tidpunkt | Text |
| --- | --- |
| 01:00 eller 13:00 | Klockan är ett. |
| 06:35 eller 18:35 | Fem över halv sju. |
| 08:25 eller 20:25 | Fem i halv nio. |
| 03:15 eller 15:15 | Kvart över tre. |
| 12:05 eller 00:05 | Fem över tolv. |
| 12:15 eller 00:15 | Kvart över tolv. |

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

Saknade uppgifter visas som ”Okänd”. Sekundära uppgifter som inte får plats utelämnas; inga växlande informationssidor används. Listan är inte uttömmande, men ytterligare uppgifter är ännu inte specificerade.

Rubriker och beskrivande text ska vara svenska. Fartygsnamn och hamnnamn behålls som i datakällan. Namn som inte får plats på en rad kapas i slutet och avslutas med ”…”, utan radbrytning eller minskad textstorlek.

Avgångs- och ankomsttider visas i svensk lokal tid med datum och numerisk tid i 24-timmarsformat, exempelvis ”12 oktober 14:30”. Avståndet till displayen ska inte visas.

Tiden visas i svensk klartext på en rad längst ner, med samma försprång som i klockläget. Texten är mindre än i klockläget men ska fortfarande vara läsbar på avsett avstånd. Noteringen om ytterligare fartyg ska inte krocka med tidsraden.

## 5. Uppdateringsschema

Utanför nattiderna är intervallet fast fem minuter och kan inte ändras. Nattens start- och sluttid samt nattintervallet är konfigurerbara. Standard är 22:00–07:00 svensk lokal tid med 15 minuters intervall. Nattintervallet gäller båda visningslägena och får inte vara kortare än fem minuter.

Skärmen ska uppdateras före den schemalagda tidpunkt vars tid visas. Försprånget är konfigurerbart och är en minut som standard. Exempel:

- Dag: uppdateringen 12:04 visar redan ”Fem över tolv.”
- Natt: med 15 minuters intervall visar uppdateringen 00:14 redan ”Kvart över tolv.”

Samma försprång används i fartygslägets tidsrad. Det påverkar inte faktisk NTP-tid, fartygens vistelsetid eller deras avgångs- och ankomsttider.

Displayen ska vakna strax före den planerade skärmuppdateringen för att hinna synkronisera tid och hämta data. Om förberedelserna blir klara tidigare får innehållet visas direkt. Det ska dock alltid vara minst fem minuter mellan skärmuppdateringar.

Upptäckt av fartyg får dröja till nästa uppdatering, normalt upp till fem minuter och under natten upp till det konfigurerade nattintervallet.

## 6. Tidbas, dvala och batteri

### 6.1 Tid och kalibrering

Displayen ska normalt vara i dvala och väckas med den inbyggda RC-klockan. Vid varje uppvaknande ska aktuell tid kontrolleras via NTP. Standardserver är `pool.ntp.org` och servern ska vara konfigurerbar.

Varje lyckad NTP-kontroll ska användas för att mäta RC-klockans tidsfel och kalibrera nästa dvalaintervall. Korrigeringen ska anpassas vid varje uppvaknande. Acceptabel väckningsprecision efter kalibrering är ±10 sekunder från den planerade uppvakningstidpunkten.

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

Batterivarningen och NTP-symbolen ska kunna visas i båda visningslägena. Felindikatorer tas bort när respektive funktion fungerar igen. Efter återställd AIS-hämtning väljs läge utifrån aktuella fartyg.

## 8. Datakällor

AIS-data ska hämtas från [AISStream](https://aisstream.io). Andra källor får komplettera uppgifterna om det är möjligt, men endast kostnadsfria datakällor får användas.

Vilka uppgifter AISStream tillhandahåller och vilka kompletterande källor som behövs återstår att verifiera. Uppgifter som inte kan hämtas ska hanteras som saknade enligt avsnitt 4.

## 9. Lokal konfigurering

Om hårdvaran medger det ska displayen skapa ett eget Wi-Fi-nätverk med en lokal konfigurationswebbsida. Sidan ska inte kräva lösenord. Vid första uppstarten, när sparade Wi-Fi-inställningar saknas, ska konfigurationsläget starta automatiskt. Om möjligt ska det även kunna aktiveras genom att hålla in en knapp på displayen.

| Inställning | Standard eller begränsning |
| --- | --- |
| Wi-Fi-anslutning | Anges av användaren |
| API-nycklar | Anges av användaren |
| Geografisk position | Kvarsebo; koordinater återstår att verifiera |
| Bevakningsradie | 10 km; tillåtet intervall 5–10 km |
| Visningstidsgräns för fartyg | En timme |
| Nattens start och slut | 22:00–07:00, svensk lokal tid |
| Nattintervall | 15 minuter; minst fem minuter |
| Försprång för skärmuppdatering | En minut |
| NTP-server | pool.ntp.org |
| Tidsgräns för anslutning och datahämtning | 60 sekunder |

Alla dessa inställningar ska sparas beständigt och finnas kvar efter omstart, urladdat batteri och programvaruuppdatering via USB.

Konfigurationsläget och dess Wi-Fi-nätverk ska stängas av när inställningarna sparats eller efter fem minuters inaktivitet.

Sidan ska erbjuda återställning till standardvärden och radering av Wi-Fi-uppgifter och API-nycklar. Återställningen ska kräva en extra bekräftelse.

## 10. Acceptanskriterier

Kriterierna nedan beskriver framtida verifiering; inga implementerings- eller hårdvarutester har ännu genomförts.

| ID | Kontroll | Förväntat resultat |
| --- | --- | --- |
| A01 | Kör på TRMNL (OG) utan separat server och utan tillverkarens molntjänst. | Displayen hämtar data och skapar innehåll själv. |
| A02 | Tillför AIS-positioner innanför och utanför vald radie. | Endast fartyg inom radien är aktuella för visning; synlighet och fartygstyp påverkar inte urvalet. |
| A03 | Tillför noll, ett, två och fem visningsbara fartyg. | Klockläge vid noll; ett fartyg på hela bredden; två närmaste sida vid sida; fem ger noteringen ”3 ytterligare fartyg”. |
| A04 | Låt ett fartyg passera visningstidsgränsen, lämna området och återkomma. | Fartyget döljs efter gränsen och visas igen med ny vistelsetid vid återkomst. |
| A05 | Låt AIS-positionen bli gammal utan att hämtningen misslyckas. | Fartyget behålls tills ny position visar utträde eller visningstidsgränsen passerats. |
| A06 | Kontrollera fartygsuppgifter med komplett respektive saknad data. | Enheter och format följer avsnitt 4; saknade uppgifter visas som ”Okänd”. |
| A07 | Visa långa namn och fler uppgifter än layouten rymmer. | Namn kapas med ”…”; sekundära uppgifter utelämnas utan växlande sidor eller mindre namntext. |
| A08 | Kontrollera klockuttrycken i avsnitt 4 och standardförsprånget dag och natt. | 12:04 visar ”Fem över tolv.”; 00:14 under nattintervallet visar ”Kvart över tolv.” Samma regel gäller fartygslägets tidsrad. |
| A09 | Kontrollera uppdateringslogg, även när hämtning blir klar tidigt och vid byte mellan dag och natt. | Skärmen uppdateras aldrig oftare än var femte minut; dagintervallet är fast och nattintervallet följer inställningarna. |
| A10 | Mät uppvaknanden efter RC-kalibrering och kontrollera varje lyckad NTP-hämtning. | Väckningen ligger inom ±10 sekunder och varje lyckad hämtning uppdaterar kalibreringen. |
| A11 | Bryt NTP efter lyckad synkronisering och testa även kallstart utan NTP. | RC-reservtid och symbol används i första fallet; text om okänd tid och femminutersintervall i andra. AIS-bevakning fortsätter när den fungerar. |
| A12 | Justera NTP-tiden medan ett fartyg bevakas. | Vistelsetiden påverkas inte av kalenderklockans justering eller visningens försprång. |
| A13 | Bryt internet eller AIS-hämtning och återställ anslutningen. | Klockläge med felsymbol; nytt försök varje uppdatering; symbolen försvinner när hämtning fungerar. |
| A14 | Överskrid tidsgränsen för anslutning och datahämtning. | Försöket avbryts, reservbeteendet används och displayen återgår till dvala. Standardgränsen är 60 sekunder. |
| A15 | Kontrollera sommar- och vintertid samt fartygens tidsformat. | Europe/Stockholm används; fartygstider visas med datum och numeriskt 24-timmarsformat. |
| A16 | Sänk batterinivån under 10 procent i båda lägena. | Batterivarningssymbol visas. |
| A17 | Konfigurera, starta om och uppdatera programvaran via USB. | Inställningarna behålls; RC-kalibrering och fartygstillstånd behöver inte överleva omstart. |
| A18 | Testa första uppstart, sparande, inaktivitet och återställning i konfigurationsläget. | Första uppstart öppnar konfigurering; nätverket stängs efter sparande eller fem minuters inaktivitet; återställning kräver bekräftelse och raderar anslutningsuppgifter. |
| A19 | Läs displayen på fyra respektive tre meters avstånd. | Klockan och fartygsinformationen bedöms mot läsbarhetsmålen, även med två fartyg och tidsrad. |
| A20 | Mät batteritid vid dokumenterade driftförhållanden. | Minst en månads drift på en laddning är acceptabelt; längre batteritid eftersträvas. |
| A21 | Visa samtliga 144 kombinationer av femminutersuttryck och timme. | Rätt överbild och timbild väljs, inklusive byte till nästa timme från minut 25 och runt tolv; inledande versal och avslutande punkt finns i bildtexten. |
| A22 | Visa bilder med fyra gråtoner. | Överbilden är 800 × 200 och underbilden 800 × 280; bilderna fyller skärmen utan skalning eller beskärning, och gråtonerna bedöms på faktisk hårdvara. |
| A23 | Ersätt en bild, konvertera, bygg om och installera via USB. | Den nya bilden visas och sparade inställningar finns kvar; bilderna kräver ingen extern tjänst under drift. |

## 11. Öppna frågor och teknisk verifiering

- Verifiera en ungefärlig standardposition för Kvarsebo från en kartkälla. Uppslaget till Wikipedia har hittills nekats; inga koordinater har gissats. Den exakta placeringen kan därefter anges via konfigureringen.
- Verifiera TRMNL (OG):s processor, minne, displaydrivrutin, RC-tidbas, dvala, beständiga lagring, knappar och möjlighet till egen firmware via USB.
- Verifiera att lokal Wi-Fi-konfigurering och aktivering via knapp är möjliga på hårdvaran.
- Verifiera AISStreams anslutningsmodell och vilka positioner och fartygsuppgifter som kan erhållas under korta uppvaknanden. Hur fartygsdata hålls tillräckligt kompletta under dvala måste utredas utan separat server.
- Identifiera eventuella kostnadsfria kompletterande källor, särskilt för DWT, faktisk last, avgångshamn och avgångstid. Tillgängligheten är inte garanterad.
- Fastställ tillåtna värden för försprång, nattintervall, visningstidsgräns och hämtningstidsgräns. Försprång och tidig visning måste kunna förenas med minst fem minuter mellan skärmuppdateringar och byten mellan dag och natt.
- Fastställ hur mycket tidigare displayen behöver vakna för nätverksanslutning och datahämtning samt hur RC-kalibreringen mäts i praktiken.
- Verifiera att prioriterade fartygsuppgifter och tidsraden ryms med läsbar text, särskilt med två fartyg. Detaljerad prioritering om inte ens dessa uppgifter ryms är ännu inte beslutad.
- Fastställ testförhållanden för batteritid och läsbarhet och verifiera målen på faktisk hårdvara.

### Bildbaserat klockläge: återstående verifiering

- Verifiera rätt fyrgråtonsprofil på användarens TRMNL OG (2-bit), kontrast, uppdateringstid, minnesmarginal och batteriförbrukning. Datorverifierade bildfiler och bildkod ersätter inte hårdvarutest.
