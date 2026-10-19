#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include <bb_epaper.h>
#include <Fonts/Roboto_Black_10.h>
#include <Fonts/Roboto_Black_16.h>
#include <Fonts/Roboto_Black_24.h>
#include <Fonts/Roboto_Black_32.h>
#include <esp_sleep.h>
#include <esp_sntp.h>
#include <esp_timer.h>
#include <sys/time.h>
#include <time.h>
#include "clock_text.h"
#include "ship_tracker.h"
#include "secrets.h"
#include "pelyr_ca.h"
#include "config_portal.h"
#include "port_names.h"
#include "eta_format.h"
#include "rc_clock.h"
#include "gloucester_clock.h"
#include "status_icons.h"

// VesselDisplay 0.3.10: Gloucester-klocka och Pelyr HTTPS.
BBEPAPER display;
static uint8_t* screenBuffer=nullptr;
RTC_DATA_ATTR RcClock rcClock;
RTC_DATA_ATTR time_t lastShownSlot=0;
static bool timerWake=false;
static volatile int64_t ntpUtcUs=0,ntpAwakeUs=0;
constexpr size_t MAX_RESPONSE_BYTES=32768;

struct Source {char id[8];char attribution[160];};
RTC_DATA_ATTR Ship ships[MAX_SHIPS]={};
RTC_DATA_ATTR Source sources[8]={};
RTC_DATA_ATTR bool trustedTime=false;
RTC_DATA_ATTR time_t plannedSlot=0;
RTC_DATA_ATTR uint64_t lastUpdateMono=0,savedMono=0;
RTC_DATA_ATTR int64_t sleepStartedClockUs=0;
RTC_DATA_ATTR time_t sourcesCheckedAt=0;
static_assert(sizeof(ships)+sizeof(sources)<7200,"RTC-tabellerna är för stora");

static uint64_t bootMono=0;
static uint32_t bootMillis=0;
static volatile bool receivedNtp=false;
static bool dataOk=false;
static bool wifiAvailable=false;
static bool overflow=false;
static int lastHttpStatus=0;

static uint64_t monoMs(){return bootMono+uint32_t(millis()-bootMillis);}
static int64_t clockUs(){timeval t;gettimeofday(&t,nullptr);return int64_t(t.tv_sec)*1000000LL+t.tv_usec;}
static void onTimeSync(timeval* t)
{
    // esp_timer startas tidigt vid boot och fortsätter under nätverksväntan.
    ntpAwakeUs=esp_timer_get_time();
    ntpUtcUs=int64_t(t->tv_sec)*1000000LL+t->tv_usec;
    __sync_synchronize();receivedNtp=true;
}

static void lowPowerPause(uint32_t ms)
{
    if(ms>1000){
        // Radion är redan avstängd när denna väntan används.
        if(ms>10000)ms=10000;
        esp_sleep_enable_timer_wakeup(uint64_t(ms)*1000ULL);
        esp_light_sleep_start();
    }else delay(ms>50?50:ms);
}

static time_t nextSlot(time_t after)
{
    return nextConfiguredSlot(config.numbers,after);
}

static void sleepFor(long long seconds)
{
    if(seconds<1)seconds=1;
    savedMono=monoMs();sleepStartedClockUs=clockUs();
    int64_t desired=int64_t(seconds)*1000000LL;
    rcClock.sleepStartUtcUs=sleepStartedClockUs;
    rcClock.expectedWakeUtcUs=sleepStartedClockUs+desired;
    rcClock.loadedTimerUs=correctedTimerUs(rcClock,desired);
    rcClock.sleepReferenceTrusted=trustedTime && receivedNtp;
    esp_sleep_enable_timer_wakeup(uint64_t(rcClock.loadedTimerUs));
    esp_deep_sleep_start();
}

static bool connectWifi(uint32_t deadline)
{
    String ssid=config.wifiSsid,password=config.wifiPassword;
    Preferences settings;
    if(ssid.isEmpty() && settings.begin("wificaptive",true)){
        int index=settings.getInt("wifi_last_index",0);
        if(index<0 || index>=5)index=0;
        String prefix="wifi_"+String(index);
        ssid=settings.getString((prefix+"_ssid").c_str(),"");
        password=settings.getString((prefix+"_pswd").c_str(),"");
        if(ssid.isEmpty()){
            ssid=settings.getString("wifi_0_ssid","");
            password=settings.getString("wifi_0_pswd","");
        }
        settings.end();
    }
    if(ssid.isEmpty())return false;
    WiFi.persistent(false);WiFi.mode(WIFI_STA);
    WiFi.begin(ssid.c_str(),password.c_str());
    while(WiFi.status()!=WL_CONNECTED && millis()<deadline)delay(50);
    return WiFi.status()==WL_CONNECTED;
}

// HTTPClient avkodar chunked transfer. Begränsa minnet och tidsbudgeten.
class ResponseBuffer : public Stream {
public:
    String text;
    bool failed=false;
    uint32_t deadline;
    explicit ResponseBuffer(uint32_t d):deadline(d){}
    size_t write(uint8_t c) override {return write(&c,1);}
    size_t write(const uint8_t* data,size_t size) override {
        if(millis()>=deadline || text.length()+size>MAX_RESPONSE_BYTES){failed=true;return 0;}
        if(!text.concat(reinterpret_cast<const char*>(data),size)){failed=true;return 0;}
        return size;
    }
    int available() override{return 0;}
    int read() override{return -1;}
    int peek() override{return -1;}
    void flush() override{}
};

static bool requestJson(const String& path,uint32_t deadline,JsonDocument& document)
{
    if(millis()>=deadline)return false;
    WiFiClientSecure client;
    client.setCACert(PELYR_CA);
    uint32_t remaining=deadline-millis();
    uint32_t timeout=remaining<8000 ? remaining : 8000;
    if(timeout<100)return false;
    // WiFiClientSecure använder sekunder, HTTPClient millisekunder.
    client.setTimeout((timeout+999)/1000);
    client.setHandshakeTimeout((timeout+999)/1000);
    HTTPClient http;
    http.setConnectTimeout(timeout);
    http.setTimeout(timeout);
    if(!http.begin(client,"https://api.pelyr.com"+path))return false;
    http.addHeader("Authorization","Bearer "+config.apiKey);
    http.addHeader("Accept","application/json");
    lastHttpStatus=http.GET();
    if(lastHttpStatus!=200){http.end();return false;}
    int size=http.getSize();
    if(size>int(MAX_RESPONSE_BYTES)){http.end();return false;}
    ResponseBuffer body(deadline);
    if(size>0 && !body.text.reserve(size)){http.end();return false;}
    int copied=http.writeToStream(&body);
    http.end();
    if(copied<0 || body.failed || millis()>=deadline)return false;
    DeserializationError error=deserializeJson(document,body.text);
    return !error && !document.overflowed();
}

static void copyText(char* target,size_t capacity,const char* value)
{
    if(!value){target[0]=0;return;}
    String clean=value;clean.trim();
    size_t n=clean.length();if(n>=capacity)n=capacity-1;
    if(n<clean.length())while(n && (uint8_t(clean[n])&0xc0)==0x80)n--;
    memcpy(target,clean.c_str(),n);target[n]=0;
}

static void updateNumber(Ship& s,JsonVariantConst value,float& field,uint16_t flag,float maximum)
{
    s.fields&=~flag;
    if(!value.isNull() && (value.is<double>() || value.is<int>())){
        float v=value.as<float>();
        if(isfinite(v) && v>=0 && v<maximum){field=v;s.fields|=flag;}
    }
}

static bool applySnapshot(JsonVariantConst root)
{
    if(!root["vessels"].is<JsonArrayConst>() || root["truncated"].as<bool>())return false;
    uint64_t now=monoMs();
    // Frigör observerade utträden före insättning av nya fartyg.
    for(JsonObjectConst v:root["vessels"].as<JsonArrayConst>()){
        JsonObjectConst p=v["position"];
        if(p["lat"].isNull() || p["lon"].isNull())continue;
        double lat=p["lat"].as<double>(),lon=p["lon"].as<double>();
        if(isfinite(lat) && isfinite(lon) && lat>=-90 && lat<=90 && lon>=-180 && lon<=180
           && shipDistance(lat,lon)>RADIUS_KM){
            int i=findShip(ships,v["mmsi"].as<uint32_t>());
            if(i>=0)ships[i]=Ship{};
        }
    }
    for(JsonObjectConst v:root["vessels"].as<JsonArrayConst>()){
        JsonObjectConst p=v["position"];
        if(p["lat"].isNull() || p["lon"].isNull())continue;
        int i=updateShipPosition(ships,v["mmsi"].as<uint32_t>(),p["lat"].as<double>(),p["lon"].as<double>(),now);
        if(i==-2){overflow=true;return false;}
        if(i<0)continue;
        Ship& s=ships[i];
        if(!p["nav_status"].isNull()){
            int status=p["nav_status"].as<int>();
            if(status>=0 && status<=15)s.navStatus=status;
        }
        updateNumber(s,p["sog"],s.speed,HAS_SPEED,102.3f);
        updateNumber(s,p["cog"],s.course,HAS_COURSE,360.0f);
        copyText(s.positionLicense,sizeof(s.positionLicense),p["license"] | "");
        JsonObjectConst st=v["static"];
        if(!st.isNull()){
            copyText(s.name,sizeof(s.name),st["name"] | "");
            copyText(s.destination,sizeof(s.destination),st["dest"] | "");
            updateNumber(s,st["length"],s.length,HAS_LENGTH,2000);
            updateNumber(s,st["beam"],s.beam,HAS_BEAM,300);
            s.fields&=~HAS_DRAUGHT;
            copyText(s.eta,sizeof(s.eta),st["eta"] | "");
            s.staticEpoch=parseReception(st["ts"] | "");
            if(s.length==0)s.fields&=~HAS_LENGTH;
            if(s.beam==0)s.fields&=~HAS_BEAM;
            if(s.draught==0)s.fields&=~HAS_DRAUGHT;
            s.fields&=~HAS_TYPE;
            if(!st["type"].isNull()){
                int type=st["type"].as<int>();
                if(type>0 && type<=99){s.type=type;s.fields|=HAS_TYPE;}
            }
            copyText(s.staticLicense,sizeof(s.staticLicense),st["license"] | "");
        }
    }
    // En utebliven post betyder inte säkert utträde; behåll senast kända position.
    return true;
}

static const char* attribution(const char* id)
{
    if(!id || !*id)return nullptr;
    for(const Source& s:sources)if(!strcmp(s.id,id))return s.attribution;
    return nullptr;
}

static bool loadSources(uint32_t deadline)
{
    JsonDocument doc;
    if(!requestJson("/v1/sources",deadline,doc) || !doc["sources"].is<JsonArray>())return false;
    // Spara bara källor som faktiskt behövs för våra fartyg.
    for(const Ship& ship:ships){
        if(!ship.mmsi)continue;
        const char* ids[]={ship.positionLicense,ship.staticLicense};
        for(const char* id:ids){
            if(!*id)continue;
            for(JsonObjectConst entry:doc["sources"].as<JsonArrayConst>()){
                const char* entryId=entry["id"] | "";
                if(strcmp(entryId,id))continue;
                int slot=-1;
                for(int i=0;i<8;i++)if(!strcmp(sources[i].id,id)){slot=i;break;}
                if(slot<0)for(int i=0;i<8;i++)if(!sources[i].id[0]){slot=i;break;}
                if(slot<0)return false;
                const char* text=entry["attribution"] | "";
                if(strlen(text)>=sizeof(sources[slot].attribution))return false;
                copyText(sources[slot].id,sizeof(sources[slot].id),id);
                copyText(sources[slot].attribution,sizeof(sources[slot].attribution),text);
                break;
            }
        }
    }
    sourcesCheckedAt=time(nullptr);
    return true;
}

static bool selectedSourcesKnown()
{
    int selected[2];int count=selectShips(ships,monoMs(),selected,allowSvea);
    for(int n=0;n<2 && n<count;n++){
        const Ship& s=ships[selected[n]];
        if(!attribution(s.positionLicense))return false;
        bool staticShown=s.name[0] || s.destination[0] || s.eta[0] || (s.fields&(HAS_LENGTH|HAS_BEAM|HAS_DRAUGHT|HAS_TYPE));
        if(staticShown && !attribution(s.staticLicense))return false;
    }
    return true;
}

static bool fetchPelyr(uint32_t deadline)
{
    {
        JsonDocument doc;
        // Bredare hämtningsområde fångar också positioner efter ett utträde.
        // Bara fartyg inom den exakta 4-km-cirkeln kan visas.
        double lat=config.numbers.latitude,lon=config.numbers.longitude;
        double margin=(config.numbers.radiusKm+6.0)/111.0;
        double lonMargin=margin/cos(lat*3.14159265358979323846/180.0);
        // Antimeridianen: bredare rektangel, exakt cirkelfilter avgör visningen.
        double west=lon-lonMargin,east=lon+lonMargin;
        if(west<-180 || east>180){west=-180;east=180;}
        String path="/v1/vessels?bbox="+String(west,6)+","+String(lat-margin,6)+","+
            String(east,6)+","+String(lat+margin,6)+"&max=64";
        if(!requestJson(path,deadline,doc) || !applySnapshot(doc.as<JsonVariantConst>()))return false;
    }
    bool refresh=!sourcesCheckedAt || time(nullptr)-sourcesCheckedAt>=86400;
    if((refresh || !selectedSourcesKnown()) && !loadSources(deadline))return false;
    return selectedSourcesKnown();
}

// Begränsa textlängden före bibliotekets fasta UTF-8-mätbuffert.
static String boundedText(const String& input)
{
    String result;
    int characters=0;
    for(unsigned i=0;i<input.length() && characters<70;){
        uint8_t c=input[i];unsigned bytes=c<128 ? 1 : c<224 ? 2 : c<240 ? 3 : 4;
        if(i+bytes>input.length())break;
        if(c<32){i+=bytes;continue;}
        if(bytes==4)result+='?';
        else for(unsigned j=0;j<bytes;j++)result+=input[i+j];
        i+=bytes;characters++;
    }
    return result;
}

static void removeLastCharacter(String& text)
{
    if(!text.length())return;
    int cut=text.length()-1;
    while(cut>0 && (uint8_t(text[cut])&0xc0)==0x80)cut--;
    text.remove(cut);
}

static int textWidth(const String& text)
{
    BB_RECT box={};display.getStringBox(text.c_str(),&box);return box.w;
}

static String clipped(const String& source,int width)
{
    String text=boundedText(source);
    if(textWidth(text)<=width)return text;
    while(text.length()){
        removeLastCharacter(text);
        if(textWidth(text+"…")<=width)return text+"…";
    }
    return "…";
}

static void line(const String& text,int x,int baseline,int width,const uint8_t* font=Roboto_Black_16)
{
    display.setFont(font);display.setTextColor(BBEP_GRAY0,BBEP_GRAY3);
    display.setCursor(x,baseline);display.print(clipped(text,width));
}

// Only the temporary configuration network password is displayed, never home Wi-Fi/API secrets.
static void drawConfigurationHint(const String& name,const String& password,bool valid)
{
    display.fillRect(0,0,800,46,BBEP_GRAY3);
    if(!valid){line("Konfiguration: lägg in lösenord i config_password.h.",12,20,776,Roboto_Black_10);return;}
    line("Wi-Fi: "+name+"   http://192.168.4.1",12,13,776,Roboto_Black_10);
    display.setFont(Roboto_Black_10);display.setTextColor(BBEP_GRAY0,BBEP_GRAY3);
    display.setCursor(12,28);display.print("Lösenord:");
    // Wrap even the widest 63-character password without ellipsis or lost characters.
    int start=0,baseline=28;
    while(start<int(password.length())){
        int end=start;
        while(end<int(password.length()) && textWidth(password.substring(start,end+1))<=680)end++;
        if(end==start)end++;
        display.setCursor(108,baseline);display.print(password.substring(start,end));
        start=end;baseline+=15;
    }
}

static String timePhrase(const tm& t)
{
    return swedishTimePhrase(t);
}

static String shipType(uint8_t type)
{
    if(type>=60 && type<=69)return "Passagerarfartyg";
    if(type>=70 && type<=79)return "Lastfartyg";
    if(type>=80 && type<=89)return "Tankfartyg";
    if(type>=90)return "Övrigt fartyg";
    switch(type){case 30:return "Fiskefartyg";case 31:case 32:case 52:return "Bogserfartyg";
        case 36:return "Segelfartyg";case 37:return "Fritidsfartyg";case 50:return "Lotsfartyg";
        case 51:return "Sjöräddningsfartyg";default:return "AIS-typ "+String(type);}
}

static String destinationText(const char* raw)
{
    String original=raw;original.trim();String code;
    for(unsigned i=0;i<original.length();i++){
        char c=original[i];if(c==' ')continue;
        if(c>='a' && c<='z')c-=32;code+=c;
    }
    // Fritext behålls; inga hamnar eller resor gissas från flera koder.
    const PortEntry* port=code.length()==5?findPort(code.c_str()):nullptr;
    if(!port)return original;
    const char* name=reinterpret_cast<const char*>(PORT_NAMES+port->offset);
    return code+" - "+String(name)+", "+PORT_COUNTRIES[port->country];
}

// Fem informationsrader ovanför Gloucester-bandet (y=316..453).
constexpr int SHIP_INFO_FIRST=136,SHIP_INFO_STEP=40,SHIP_INFO_LAST=296;
static void informationLine(const String& text,int x,int y,int width)
{
    display.setFont(Roboto_Black_16);
    // Komplett ETA/storlek prioriteras framför klippning på smal kolumn.
    const uint8_t* font=textWidth(boundedText(text))<=width?Roboto_Black_16:Roboto_Black_10;
    line(text,x,y,width,font);
}

static void destinationLines(const String& text,int x,int& y,int width)
{
    display.setFont(Roboto_Black_16);
    if(textWidth(boundedText(text))<=width){line(text,x,y,width);y+=SHIP_INFO_STEP;return;}
    String part;int consumed=0;
    while(consumed<int(text.length())){
        int space=text.indexOf(' ',consumed);
        int end=space<0?text.length():space;
        String candidate=text.substring(0,end);
        if(candidate.length()>70 || textWidth(candidate)>width)break;
        part=candidate;consumed=space<0?end:space+1;
    }
    if(!part.length()){line(text,x,y,width);y+=SHIP_INFO_STEP;return;}
    line(part,x,y,width);y+=SHIP_INFO_STEP;
    String remaining=text.substring(consumed);remaining.trim();
    if(remaining.length() && y<=SHIP_INFO_LAST){line(remaining,x,y,width);y+=SHIP_INFO_STEP;}
}

static void drawShip(const Ship& s,int x,int width,bool single,int nameBaseline=88)
{
    line(s.name[0]?String(s.name):"MMSI "+String(s.mmsi),x,nameBaseline,width,single?Roboto_Black_32:Roboto_Black_24);
    int y=SHIP_INFO_FIRST;
    String size;
    if(s.fields&HAS_LENGTH)size="Längd: "+String(s.length,0)+" m";
    if(s.fields&HAS_BEAM){if(size.length())size+="  ";size+="Bredd: "+String(s.beam,0)+" m";}
    if(size.length()){informationLine(size,x,y,width);y+=SHIP_INFO_STEP;}
    String movement;
    if(s.fields&HAS_SPEED)movement=String(s.speed,1)+" knop";
    if(s.fields&HAS_COURSE){
        char course[16];snprintf(course,sizeof(course),"%03d°",int(lround(s.course))%360);
        if(movement.length())movement+=" - ";movement+=course;
    }
    if(movement.length()){informationLine(movement,x,y,width);y+=SHIP_INFO_STEP;}
    if(s.destination[0])destinationLines(destinationText(s.destination),x,y,width);
    char eta[64];
    if(y<=SHIP_INFO_LAST && formatEta(s.eta,s.staticEpoch,eta,sizeof(eta))){informationLine(eta,x,y,width);y+=SHIP_INFO_STEP;}
    if((s.fields&HAS_TYPE) && y<=SHIP_INFO_LAST)line(shipType(s.type),x,y,width);
}

static String sourceText(const int* selected,int count)
{
    const char* texts[4]={};int used=0;String result;
    for(int n=0;n<count && n<2;n++){
        const Ship& s=ships[selected[n]];
        const char* ids[]={s.positionLicense,s.staticLicense};
        for(const char* id:ids){
            const char* text=attribution(id);
            if(!text || !*text)continue;
            bool duplicate=false;for(int i=0;i<used;i++)if(!strcmp(texts[i],text))duplicate=true;
            if(duplicate)continue;
            texts[used++]=text;
            if(result.length())result+=" | ";result+=text;
        }
    }
    return result;
}

// Källangivelsen får brytas, men inte kapas eller ersättas med en ellips.
static bool attributionLines(const String& text,String* lines)
{
    display.setFont(Roboto_Black_10);
    String remaining=text;remaining.trim();
    for(int row=0;row<2;row++){
        String part;int consumed=0;
        while(consumed<int(remaining.length())){
            int space=remaining.indexOf(' ',consumed);
            int end=space<0 ? remaining.length() : space;
            String candidate=remaining.substring(0,end);
            if(candidate.length()>70 || textWidth(candidate)>1596)break;
            part=candidate;consumed=space<0?end:space+1;
        }
        if(!part.length() && remaining.length())return false;
        lines[row]=part;
        remaining=remaining.substring(consumed);remaining.trim();
        if(!remaining.length()){if(row==0)lines[1]="";return true;}
    }
    return remaining.length()==0;
}

// Rita först originaltypsnittet i en liten arbetsyta och skala exakt 1:2.
// Beskär till verkliga textpixlar så att höger- och nederkant saknar marginal.
static bool drawAttribution(const String* lines)
{
    constexpr int W=1600,H=64,STRIDE=W/8;
    uint8_t* pixels=(uint8_t*)malloc(STRIDE*H);
    if(!pixels)return false;
    BBEPAPER canvas;
    canvas.createVirtual(W,H,0);canvas.setBuffer(pixels);
    canvas.setFont(Roboto_Black_10);canvas.setTextColor(BBEP_BLACK,BBEP_WHITE);
    int bottom=480;
    for(int row=1;row>=0;row--){
        if(!lines[row].length())continue;
        canvas.fillScreen(BBEP_WHITE);canvas.setCursor(2,32);canvas.print(lines[row]);
        int left=W,right=-1,top=H,last=-1;
        for(int y=0;y<H;y++)for(int x=0;x<W;x++){
            if(!(pixels[y*STRIDE+x/8]&(0x80>>(x%8)))){
                if(x<left)left=x;if(x>right)right=x;
                if(y<top)top=y;if(y>last)last=y;
            }
        }
        if(right<left)continue;
        int width=(right-left+2)/2,height=(last-top+2)/2;
        if(width>800 || bottom-height<430){free(pixels);return false;}
        for(int y=0;y<height;y++)for(int x=0;x<width;x++){
            int black=0;
            for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++){
                int sx=left+x*2+dx,sy=top+y*2+dy;
                if(sx<=right && sy<=last && !(pixels[sy*STRIDE+sx/8]&(0x80>>(sx%8))))black++;
            }
            display.drawPixel(800-width+x,bottom-height+y,3-(black*3+2)/4);
        }
        bottom-=height+2;
    }
    free(pixels);return true;
}

static bool initDisplay()
{
    if(!screenBuffer)screenBuffer=static_cast<uint8_t*>(malloc(800*480/4));
    if(!screenBuffer){Serial.println("Skärmminne saknas.");return false;}
    display.setBuffer(screenBuffer);
    display.setPanelType(EP75_800x480_4GRAY);
    display.initIO(5,10,4,6,8,7,8000000);return true;
}

static void collectData()
{
    receivedNtp=false;
    uint32_t deadline=millis()+uint32_t(config.numbers.fetchSeconds)*1000;
    bool wifiOk=connectWifi(deadline);wifiAvailable=wifiOk;
    if(wifiOk){
        sntp_set_time_sync_notification_cb(onTimeSync);
        configTzTime("CET-1CEST,M3.5.0,M10.5.0/3",config.ntpHost.c_str());
        uint32_t ntpDeadline=millis()+10000;if(ntpDeadline>deadline)ntpDeadline=deadline;
        while(!receivedNtp && millis()<ntpDeadline)delay(50);
    }
    // Frys NTP-provet: ingen senare bakgrundssynk får ändra kalibreringsmätningen.
    sntp_stop();
    if(receivedNtp){
        __sync_synchronize();trustedTime=true;
        if(timerWake){
            int64_t stamp=ntpUtcUs,awake=ntpAwakeUs;
            Serial.printf("Väckningsfel: %.3f s\n",double(stamp-awake-rcClock.expectedWakeUtcUs)/1000000.0);
            if(calibrateRc(rcClock,stamp,awake,config.numbers.calibrationHours))
                Serial.printf("RC kalibrerad: faktor %.8f\n",rcClock.factor);
        }
    }
    dataOk=wifiOk && trustedTime && fetchPelyr(deadline);
    WiFi.mode(WIFI_OFF);
}

static void renderPresentation(time_t shownSlot,bool startup)
{
    if(!initDisplay()){
        // Öppna fortfarande konfiguration efter ett misslyckat skärmförsök.
        return;
    }
    tm shown={};if(trustedTime)localtime_r(&shownSlot,&shown);
    int selected[2];int count=dataOk?selectShips(ships,monoMs(),selected,allowSvea):0;
    String footer[2];
    if(count && !attributionLines(sourceText(selected,count),footer)){count=0;dataOk=false;}
    if(count){
        display.fillScreen(BBEP_GRAY3);
        if(count==1)drawShip(ships[selected[0]],24,752,true,startup?96:88);
        else{
            drawShip(ships[selected[0]],20,364,false,startup?96:88);
            drawShip(ships[selected[1]],416,364,false,startup?96:88);
            display.drawLine(400,38,400,306,BBEP_GRAY0);
        }
        if(count>2)line(String(count-2)+" ytterligare fartyg",416,23,330,Roboto_Black_10);
        if(trustedTime){
            String phrase=timePhrase(shown);
            int x=(800-gloucesterClockWidth(phrase.c_str()))/2;
            drawGloucesterClock(display,phrase.c_str(),x,430);
        }
        else line("Displayen vet inte vad klockan är.",20,410,756);
        if(!drawAttribution(footer)){
            dataOk=false;
            if(trustedTime)drawSwedishClock(display,shown);
            else{display.fillScreen(BBEP_GRAY3);line("Displayen vet inte vad klockan är.",30,240,740);}
        }
    }else if(trustedTime)drawSwedishClock(display,shown);
    else{display.fillScreen(BBEP_GRAY3);line("Displayen vet inte vad klockan är.",30,240,740);}
    if(!startup && !wifiAvailable)drawStatusIcon(display,12,12,STATUS_WIFI);
    else if(!startup && trustedTime && !dataOk)drawStatusIcon(display,12,12,STATUS_AIS);
    if(!startup && !receivedNtp)drawStatusIcon(display,766,12,STATUS_TIME);
    if(startup){
        drawConfigurationHint(config.apName,config.apPassword,validApPassword(config.apPassword));
    }
    lastUpdateMono=monoMs();if(trustedTime)lastShownSlot=shownSlot;
    display.writePlane(PLANE_BOTH);display.refresh(REFRESH_FULL,true);display.sleep(DEEP_SLEEP);
    // Behåll bufferten genom portal och nästa bild; deep sleep återställer heapen.
}

static void scheduleSleep()
{
    if(!trustedTime){plannedSlot=0;sleepFor(300);}
    time_t now=time(nullptr);
    time_t after=now+config.numbers.advanceSeconds;
    if(lastShownSlot>after)after=lastShownSlot; // upprepa inte samma slot efter tidig väckning
    plannedSlot=nextSlot(after);
    int64_t start=clockUs();
    int64_t target=(int64_t(plannedSlot)-config.numbers.advanceSeconds)*1000000LL;
    int64_t desired=target-start;if(desired<1000000)desired=1000000;
    savedMono=monoMs();sleepStartedClockUs=start;
    rcClock.sleepStartUtcUs=start;rcClock.expectedWakeUtcUs=start+desired;
    rcClock.loadedTimerUs=correctedTimerUs(rcClock,desired);
    rcClock.sleepReferenceTrusted=receivedNtp;
    Serial.printf("Dvala: verkligt mål %.3f s, timer %.3f s, faktor %.8f\n",
        double(desired)/1000000.0,double(rcClock.loadedTimerUs)/1000000.0,rcClock.factor);
    esp_sleep_enable_timer_wakeup(uint64_t(rcClock.loadedTimerUs));
    esp_deep_sleep_start();
}

void setup()
{
    Serial.begin(115200);
    Serial.println("VesselDisplay 0.3.10 startar");
    bootMillis=millis();int64_t rawClock=clockUs();
    bool timedWake=esp_sleep_get_wakeup_cause()==ESP_SLEEP_WAKEUP_TIMER;timerWake=timedWake;
    if(!timedWake){
        trustedTime=false;plannedSlot=0;lastUpdateMono=0;savedMono=0;sleepStartedClockUs=0;sourcesCheckedAt=0;
        memset(ships,0,sizeof(ships));memset(sources,0,sizeof(sources));
        rcClock=RcClock{};lastShownSlot=0;
    }
    int64_t slept=timedWake && sleepStartedClockUs ? rawClock-sleepStartedClockUs : 0;
    if(slept<0)slept=0;bootMono=savedMono+uint64_t(slept/1000);
    loadConfiguration();
    setenv("TZ","CET-1CEST,M3.5.0,M10.5.0/3",1);tzset();
    if(!timedWake){
        // Extra startpresentation: SVEA tillåts bara här, aldrig ankrade fartyg.
        // Reservera den stora sammanhängande bufferten före TLS/Wi-Fi.
        if(initDisplay()){
            display.fillScreen(BBEP_GRAY3);
            line("VesselDisplay 0.3.10",30,180,740,Roboto_Black_24);
            line("Startar och hämtar tid och fartyg …",30,240,740);
            display.writePlane(PLANE_BOTH);
            display.refresh(REFRESH_FULL,true);display.sleep(DEEP_SLEEP);
        }
        Serial.printf("Före hämtning: ledigt minne %u byte\n",ESP.getFreeHeap());
        allowSvea=true;collectData();
        Serial.printf("Efter hämtning: ledigt minne %u byte\n",ESP.getFreeHeap());
        time_t shownSlot=trustedTime?currentConfiguredSlot(config.numbers,time(nullptr)+config.numbers.advanceSeconds):0;
        renderPresentation(shownSlot,true);
        allowSvea=false;
        // Tiden för stängning fryses före formuläret. Sparande förlänger den inte.
        plannedSlot=trustedTime?nextSlot(time(nullptr)+config.numbers.advanceSeconds):0;
        time_t closeAt=plannedSlot?plannedSlot-config.numbers.advanceSeconds:0;
        NumericSettings old=config.numbers;
        runConfigurationPortal(closeAt,closeAt?uint32_t((closeAt-time(nullptr))*1000):300000);
        loadConfiguration();
        if(old.latitude!=config.numbers.latitude || old.longitude!=config.numbers.longitude || old.radiusKm!=config.numbers.radiusKm)
            memset(ships,0,sizeof(ships));
        // Även med saknat lösenord väntar nästa bild till den frysta klockgränsen.
        if(closeAt)while(time(nullptr)<closeAt)lowPowerPause(1000);
        else if(!validApPassword(config.apPassword))sleepFor(300);
        if(!screenBuffer)screenBuffer=static_cast<uint8_t*>(malloc(800*480/4));
        collectData();
        if(!plannedSlot && trustedTime)plannedSlot=currentConfiguredSlot(config.numbers,time(nullptr)+config.numbers.advanceSeconds);
        // Första schemauppdateringen är undantagen femminutersspärren efter extrabilden.
        renderPresentation(plannedSlot,false);
        scheduleSleep();
    }
    allowSvea=false;
    // NTP och AIS vid varje timeruppvaknande, även om väckningen är tidig/sen.
    if(!screenBuffer)screenBuffer=static_cast<uint8_t*>(malloc(800*480/4));
    collectData();
    if(trustedTime){
        time_t now=time(nullptr);
        // Mycket sen väckning: visa aktuell tidsfras i stället för en gammal slot.
        if(!plannedSlot || now>=nextSlot(plannedSlot))
            plannedSlot=currentConfiguredSlot(config.numbers,now+config.numbers.advanceSeconds);
    }
    renderPresentation(plannedSlot,false); // ingen väntan till exakt skärmtid
    scheduleSleep();
}

void loop(){}

