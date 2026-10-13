#include <Arduino.h>
#include <WiFi.h>
#include <Preferences.h>
#include <WebSocketsClient.h>
#include <ArduinoJson.h>
#include <bb_epaper.h>
#include <Fonts/Roboto_Black_32.h>
#include <esp_sleep.h>
#include <esp_sntp.h>
#include <sys/time.h>
#include <time.h>
#include "clock_text.h"
#include "ship_tracker.h"
#include "secrets.h"
#include "aisstream_ca.h"

BBEPAPER display;
WebSocketsClient ais;
static uint8_t screenBuffer[800 * 480 / 4];
constexpr int ADVANCE_SECONDS = 60;
constexpr int PREPARATION_SECONDS = 70;
constexpr uint32_t FETCH_MS = 60000;

RTC_DATA_ATTR bool trustedTime = false;
RTC_DATA_ATTR time_t plannedSlot = 0;
RTC_DATA_ATTR uint64_t lastUpdateMono = 0;
RTC_DATA_ATTR uint64_t savedMono = 0;
RTC_DATA_ATTR int64_t sleepStartedClockUs = 0;
RTC_DATA_ATTR Ship ships[MAX_SHIPS] = {};

static uint64_t bootMono = 0;
static uint32_t bootMillis = 0;
static volatile bool receivedNtp = false;
static bool confirmed = false;
static bool aisError = false;
static bool gotAis = false;
static bool parseError = false;

static int64_t clockUs()
{
    timeval t; gettimeofday(&t, nullptr);
    return int64_t(t.tv_sec)*1000000LL + t.tv_usec;
}

// Denna tid ändras inte av NTP. Under dvala uppskattas den med RC-klockan.
static uint64_t monoMs() { return bootMono + uint32_t(millis()-bootMillis); }
static void onTimeSync(timeval*) { receivedNtp = true; }

static time_t nextSlot(time_t after)
{
    time_t candidate = (after/60 + 1)*60;
    for (int i=0; i<1440; i++, candidate+=60) {
        tm local={}; localtime_r(&candidate,&local);
        int interval = local.tm_hour>=22 || local.tm_hour<7 ? 15 : 5;
        if (local.tm_min % interval == 0) return candidate;
    }
    return candidate;
}

static void sleepFor(long long seconds)
{
    if (seconds < 1) seconds = 1;
    savedMono = monoMs();
    sleepStartedClockUs = clockUs();
    esp_sleep_enable_timer_wakeup(uint64_t(seconds)*1000000ULL);
    esp_deep_sleep_start();
}

static bool connectWifi(uint32_t deadline)
{
    String ssid, password;
    Preferences settings;
    if (settings.begin("wificaptive",true)) {
        int index = settings.getInt("wifi_last_index",0);
        if (index<0 || index>=5) index=0;
        String prefix="wifi_"+String(index);
        ssid=settings.getString((prefix+"_ssid").c_str(),"");
        password=settings.getString((prefix+"_pswd").c_str(),"");
        if (ssid.isEmpty()) {
            ssid=settings.getString("wifi_0_ssid","");
            password=settings.getString("wifi_0_pswd","");
        }
        settings.end();
    }
    if (ssid.isEmpty()) return false;
    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid.c_str(),password.c_str());
    while (WiFi.status()!=WL_CONNECTED && millis()<deadline) delay(50);
    return WiFi.status()==WL_CONNECTED;
}

static void subscribe()
{
    JsonDocument request;
    request["APIKey"]=AISSTREAM_API_KEY;
    JsonArray boxes=request["BoundingBoxes"].to<JsonArray>();
    JsonArray box=boxes.add<JsonArray>();
    // Lite större än 10-km-cirkeln för att också se rapporter om utträde.
    JsonArray a=box.add<JsonArray>(); a.add(58.5302); a.add(16.4233);
    JsonArray b=box.add<JsonArray>(); b.add(58.7464); b.add(16.8376);
    JsonArray types=request["FilterMessageTypes"].to<JsonArray>();
    types.add("PositionReport"); types.add("StandardClassBPositionReport");
    types.add("ExtendedClassBPositionReport");
    types.add("ShipStaticData"); types.add("StaticDataReport");
    String text; serializeJson(request,text); ais.sendTXT(text);
}

static void copyName(char* target, size_t size, const char* value)
{
    if (!value || !*value) return;
    String clean=value; clean.trim();
    if (clean.isEmpty()) return;
    size_t n=clean.length(); if (n>=size) n=size-1;
    // Kapa inte mitt i ett UTF-8-tecken.
    if (n<clean.length()) {
        while (n>0 && (uint8_t(clean[n]) & 0xc0)==0x80) n--;
    }
    memcpy(target,clean.c_str(),n); target[n]=0;
}

static void socketEvent(WStype_t type,uint8_t* payload,size_t length)
{
    if (type==WStype_CONNECTED) {
        aisError=false; confirmed=false; subscribe(); return;
    }
    if (type!=WStype_BIN && type!=WStype_TEXT) return;
    JsonDocument message;
    if (deserializeJson(message,static_cast<const uint8_t*>(payload),length)) {
        parseError=true; return;
    }
    if (!message["error"].isNull() || !message["Error"].isNull()) {
        aisError=true; return;
    }
    const char* kind=message["MessageType"] | "";
    if (!strcmp(kind,"SubscriptionConfirmation")) { confirmed=true; return; }
    bool position=!strcmp(kind,"PositionReport")
        || !strcmp(kind,"StandardClassBPositionReport")
        || !strcmp(kind,"ExtendedClassBPositionReport");
    bool info=!strcmp(kind,"ShipStaticData") || !strcmp(kind,"StaticDataReport");
    if (!position && !info) return;
    gotAis=true;
    JsonVariantConst meta=message["MetaData"];
    JsonVariantConst body=message["Message"][kind];
    uint32_t mmsi=meta["MMSI"] | uint32_t(0);
    if (!mmsi) mmsi=body["UserID"] | uint32_t(0);
    int index=findShip(ships,mmsi);

    if (position && (body["Valid"].isNull() || body["Valid"].as<bool>())) {
        if (!body["Latitude"].isNull() && !body["Longitude"].isNull()) {
            index=updateShipPosition(ships,mmsi,body["Latitude"].as<double>(),
                                     body["Longitude"].as<double>(),monoMs());
        }
    } else if (info && index<0) {
        JsonVariantConst lat=meta["latitude"].isNull() ? meta["Latitude"] : meta["latitude"];
        JsonVariantConst lon=meta["longitude"].isNull() ? meta["Longitude"] : meta["longitude"];
        if (!lat.isNull() && !lon.isNull()) {
            index=updateShipPosition(ships,mmsi,lat.as<double>(),lon.as<double>(),monoMs());
        }
    }
    if (index<0) return;
    Ship& ship=ships[index];
    copyName(ship.name,sizeof(ship.name),meta["ShipName"] | "");
    if (position) {
        if (!body["Sog"].isNull()) {
            double v=body["Sog"].as<double>();
            ship.hasSpeed=isfinite(v) && v>=0 && v<102.3;
            if (ship.hasSpeed) ship.speed=v;
        }
        if (!body["Cog"].isNull()) {
            double v=body["Cog"].as<double>();
            ship.hasCourse=isfinite(v) && v>=0 && v<360;
            if (ship.hasCourse) ship.course=v;
        }
    }
    JsonVariantConst dimensions=body["Dimension"];
    if (!strcmp(kind,"ShipStaticData")) {
        copyName(ship.name,sizeof(ship.name),body["Name"] | "");
        copyName(ship.destination,sizeof(ship.destination),body["Destination"] | "");
    } else if (!strcmp(kind,"StaticDataReport")) {
        copyName(ship.name,sizeof(ship.name),body["ReportA"]["Name"] | "");
        dimensions=body["ReportB"]["Dimension"];
    }
    if (!dimensions["A"].isNull() && !dimensions["B"].isNull()) {
        float len=dimensions["A"].as<float>()+dimensions["B"].as<float>();
        if (len>0 && len<=1022) { ship.length=len; ship.hasLength=true; }
    }
}

static bool fetchAis(uint32_t deadline)
{
    if (millis()>=deadline) return false;
    ais.onEvent(socketEvent);
    ais.setReconnectInterval(10000);
    ais.beginSslWithCA("stream.aisstream.io",443,"/v0/stream",AISSTREAM_CA,"");
    while (millis()<deadline && !aisError) { ais.loop(); delay(5); }
    bool ok=ais.isConnected() && !aisError && !parseError && (confirmed || gotAis);
    ais.disconnect();
    return ok;
}

static void initDisplay()
{
    display.setBuffer(screenBuffer);
    display.setPanelType(EP75_800x480_4GRAY);
    display.initIO(5,10,4,6,8,7,8000000);
}

static String clockLine(const tm& t)
{
    static const char* hours[]={"tolv","ett","två","tre","fyra","fem","sex","sju","åtta","nio","tio","elva"};
    static const char* prefixes[]={"Klockan är ","Fem över ","Tio över ","Kvart över ","Tjugo över ","Fem i halv ","Halv ","Fem över halv ","Tjugo i ","Kvart i ","Tio i ","Fem i "};
    int minute=t.tm_min/5;
    int hour=(t.tm_hour+(t.tm_min>=25))%12;
    return String(prefixes[minute])+hours[hour]+".";
}

static String clip(String text,int width)
{
    BB_RECT box; display.getStringBox(text.c_str(),&box);
    if (box.w<=width) return text;
    String suffix="…";
    while (text.length()) {
        int cut=text.length()-1;
        while (cut>0 && (uint8_t(text[cut])&0xc0)==0x80) cut--;
        text.remove(cut);
        String candidate=text+suffix;
        display.getStringBox(candidate.c_str(),&box);
        if (box.w<=width) return candidate;
    }
    return suffix;
}

static void textLine(String text,int x,int y,int width,bool large=false)
{
    if (large) display.setFont(Roboto_Black_32);
    else display.setFont(Roboto_Black_32);
    display.setTextColor(BBEP_GRAY0,BBEP_GRAY3);
    String fitted=clip(text,width);
    display.setCursor(x,y);
    display.print(fitted);
}

static void drawShip(const Ship& ship,int x,int width)
{
    String name=ship.name[0] ? String(ship.name) : "Okänd";
    textLine(name,x,60,width,true);
    textLine(ship.hasLength ? "Längd: "+String(ship.length,0)+" m" : "Längd: Okänd",x,100,width);
    textLine("DWT: Okänd",x,142,width);
    textLine(ship.hasSpeed ? "Fart: "+String(ship.speed,1)+" knop" : "Fart: Okänd",x,184,width);
    char course[32];
    if (ship.hasCourse) snprintf(course,sizeof(course),"Kurs: %03d°",int(lround(ship.course))%360);
    else snprintf(course,sizeof(course),"Kurs: Okänd");
    textLine(course,x,226,width);
    textLine("Från: Okänd",x,268,width);
    textLine("Till:",x,310,width);
    textLine(ship.destination[0] ? String(ship.destination) : "Okänd",x,348,width);
}

void setup()
{
    bootMillis=millis();
    int64_t rawClock=clockUs();
    bool timedWake=esp_sleep_get_wakeup_cause()==ESP_SLEEP_WAKEUP_TIMER;
    if (!timedWake) {
        trustedTime=false; plannedSlot=0; lastUpdateMono=0;
        savedMono=0; sleepStartedClockUs=0;
        memset(ships,0,sizeof(ships));
    }
    int64_t slept=timedWake && sleepStartedClockUs ? rawClock-sleepStartedClockUs : 0;
    if (slept<0) slept=0;
    bootMono=savedMono+uint64_t(slept/1000);
    setenv("TZ","CET-1CEST,M3.5.0,M10.5.0/3",1); tzset();
    uint32_t deadline=millis()+FETCH_MS;
    bool wifiOk=connectWifi(deadline);
    if (wifiOk) {
        sntp_set_time_sync_notification_cb(onTimeSync);
        configTzTime("CET-1CEST,M3.5.0,M10.5.0/3","pool.ntp.org");
        uint32_t ntpDeadline=millis()+10000;
        if (ntpDeadline>deadline) ntpDeadline=deadline;
        while (!receivedNtp && millis()<ntpDeadline) delay(50);
    }
    if (receivedNtp) trustedTime=true;
    time_t now=time(nullptr);
    if (trustedTime) {
        if (!plannedSlot || now>=plannedSlot) plannedSlot=nextSlot(now+ADVANCE_SECONDS);
        time_t updateAt=plannedSlot-ADVANCE_SECONDS;
        if (updateAt-now>PREPARATION_SECONDS) {
            WiFi.mode(WIFI_OFF);
            sleepFor(updateAt-PREPARATION_SECONDS-now);
        }
    }
    // Ingen ny NTP behövs för TLS om tidigare tillförlitlig tid finns.
    bool aisOk=wifiOk && trustedTime && fetchAis(deadline);
    WiFi.mode(WIFI_OFF);
    if (trustedTime) {
        while (time(nullptr)<plannedSlot-ADVANCE_SECONDS) delay(50);
    }
    if (lastUpdateMono) {
        while (monoMs()-lastUpdateMono<300000ULL) delay(50);
    }
    if (trustedTime && time(nullptr)>=plannedSlot) {
        plannedSlot=nextSlot(time(nullptr)+ADVANCE_SECONDS);
        sleepFor(plannedSlot-ADVANCE_SECONDS-PREPARATION_SECONDS-time(nullptr));
    }
    initDisplay();
    tm shown={};
    if (trustedTime) localtime_r(&plannedSlot,&shown);
    int selected[2];
    int count=aisOk ? selectShips(ships,monoMs(),selected) : 0;
    if (count>0) {
        display.fillScreen(BBEP_GRAY3);
        if (count==1) drawShip(ships[selected[0]],30,740);
        else {
            drawShip(ships[selected[0]],20,360);
            drawShip(ships[selected[1]],420,360);
            display.drawLine(400,35,400,375,BBEP_GRAY0);
        }
        if (count>2) textLine(String(count-2)+" ytterligare fartyg",20,396,740);
        textLine(trustedTime ? clockLine(shown) : "Displayen vet inte vad klockan är.",20,445,740);
    } else if (trustedTime) {
        drawSwedishClock(display,shown);
    } else {
        display.fillScreen(BBEP_GRAY3);
        textLine("Displayen vet inte vad klockan är.",40,230,720);
    }
    if (!aisOk) textLine("AIS!",5,5,100);
    if (!receivedNtp) textLine("NTP?",710,5,85);
    lastUpdateMono=monoMs();
    display.writePlane(PLANE_BOTH);
    display.refresh(REFRESH_FULL,true);
    display.sleep(DEEP_SLEEP);
    if (!trustedTime) { plannedSlot=0; sleepFor(300); }
    now=time(nullptr);
    plannedSlot=nextSlot(now+ADVANCE_SECONDS);
    sleepFor(plannedSlot-ADVANCE_SECONDS-PREPARATION_SECONDS-now);
}

void loop() {}
