#pragma once
#include <WebServer.h>
#include <DNSServer.h>
#include <esp_system.h>
#include <errno.h>
#include "settings_model.h"
#if __has_include("config_password.h")
#include "config_password.h"
#endif
#ifndef VESSEL_CONFIG_PASSWORD
#define VESSEL_CONFIG_PASSWORD ""
#endif

struct DeviceSettings {
    NumericSettings numbers;
    String wifiSsid,wifiPassword,apiKey,apName="VesselDisplay",apPassword,ntpHost="pool.ntp.org";
};
static DeviceSettings config;
static bool allowSvea=false;
static bool configurationSaved=false;

static bool validApPassword(const String& s)
{
    if(s.length()<8 || s.length()>63 || s.startsWith("BYT-DETTA"))return false;
    for(unsigned i=0;i<s.length();i++)if(uint8_t(s[i])<32 || uint8_t(s[i])>126)return false;
    return true;
}
static bool validHost(const String& s)
{
    if(!s.length() || s.length()>253)return false;
    for(unsigned i=0;i<s.length();i++){
        char c=s[i];if(!((c>='a'&&c<='z') || (c>='A'&&c<='Z') ||
            (c>='0'&&c<='9') || c=='.' || c=='-'))return false;
    }
    return true;
}
static bool validDeviceSettings(const DeviceSettings& s,bool requirePassword)
{
    if(!validNumbers(s.numbers) || !validHost(s.ntpHost) || s.wifiSsid.length()>32 ||
       s.apName.length()<1 || s.apName.length()>32 || s.apiKey.length()>512 ||
       (requirePassword && !validApPassword(s.apPassword)))return false;
    if(s.wifiPassword.length() && (s.wifiPassword.length()<8 || s.wifiPassword.length()>63))return false;
    for(unsigned i=0;i<s.apiKey.length();i++)if(uint8_t(s.apiKey[i])<=32 || uint8_t(s.apiKey[i])>=127)return false;
    return true;
}
static void settingsToJson(const DeviceSettings& s,JsonDocument& d)
{
    d["version"]=1;d["calibrationHours"]=s.numbers.calibrationHours;
    d["lat"]=s.numbers.latitude;d["lon"]=s.numbers.longitude;d["radius"]=s.numbers.radiusKm;
    d["residence"]=s.numbers.residenceMinutes;d["start"]=s.numbers.nightStart;d["end"]=s.numbers.nightEnd;
    d["interval"]=s.numbers.nightInterval;d["advance"]=s.numbers.advanceSeconds;d["fetch"]=s.numbers.fetchSeconds;
    d["ssid"]=s.wifiSsid;d["wifiPwd"]=s.wifiPassword;d["key"]=s.apiKey;
    d["apName"]=s.apName;d["apPwd"]=s.apPassword;d["ntp"]=s.ntpHost;
}
static void loadConfiguration()
{
    DeviceSettings s;s.apiKey=PELYR_API_KEY;s.apPassword=VESSEL_CONFIG_PASSWORD;
    Preferences p;
    if(p.begin("vesseldisplay",true)){
        String stored=p.getString("config","");p.end();
        JsonDocument d;
        if(stored.length() && stored.length()<=4096 && !deserializeJson(d,stored) && d["version"]==1){
            DeviceSettings candidate=s;
            candidate.numbers.latitude=d["lat"] | s.numbers.latitude;
            candidate.numbers.longitude=d["lon"] | s.numbers.longitude;
            candidate.numbers.radiusKm=d["radius"] | s.numbers.radiusKm;
            candidate.numbers.residenceMinutes=d["residence"] | s.numbers.residenceMinutes;
            candidate.numbers.nightStart=d["start"] | s.numbers.nightStart;
            candidate.numbers.nightEnd=d["end"] | s.numbers.nightEnd;
            candidate.numbers.nightInterval=d["interval"] | s.numbers.nightInterval;
            candidate.numbers.advanceSeconds=d["advance"] | s.numbers.advanceSeconds;
            candidate.numbers.fetchSeconds=d["fetch"] | s.numbers.fetchSeconds;
            candidate.numbers.calibrationHours=d["calibrationHours"] | s.numbers.calibrationHours;
            candidate.wifiSsid=d["ssid"].as<String>();candidate.wifiPassword=d["wifiPwd"].as<String>();
            candidate.apiKey=d["key"] | s.apiKey;candidate.apName=d["apName"] | s.apName;
            candidate.apPassword=d["apPwd"] | s.apPassword;candidate.ntpHost=d["ntp"] | s.ntpHost;
            if(validDeviceSettings(candidate,true))s=candidate;
        }
    }
    config=s;
    DISPLAY_LAT=s.numbers.latitude;DISPLAY_LON=s.numbers.longitude;RADIUS_KM=s.numbers.radiusKm;
    SHIP_LIMIT_MS=uint64_t(s.numbers.residenceMinutes)*60000ULL;
}
static bool saveConfiguration(const DeviceSettings& s)
{
    JsonDocument d;settingsToJson(s,d);String encoded;
    if(d.overflowed() || !serializeJson(d,encoded) || encoded.length()>4096)return false;
    Preferences p;if(!p.begin("vesseldisplay",false))return false;
    bool ok=p.putString("config",encoded)==encoded.length();p.end();return ok;
}
static String htmlEscape(const String& s)
{
    String out;
    for(unsigned i=0;i<s.length();i++)switch(s[i]){
        case '&':out+="&amp;";break;case '<':out+="&lt;";break;case '>':out+="&gt;";break;
        case '\"':out+="&quot;";break;case '\'':out+="&#39;";break;default:out+=s[i];
    }
    return out;
}
static String clockInput(int minutes)
{
    char text[6];snprintf(text,sizeof(text),"%02d:%02d",minutes/60,minutes%60);return text;
}
static bool readClockInput(const String& text,int& minutes)
{
    if(text.length()!=5 || text[2]!=':')return false;
    for(int i=0;i<5;i++)if(i!=2 && (text[i]<'0'||text[i]>'9'))return false;
    int hour=(text[0]-'0')*10+text[1]-'0',minute=(text[3]-'0')*10+text[4]-'0';
    if(hour>23 || minute>59)return false;minutes=hour*60+minute;return true;
}
static bool readNumber(const String& text,double& value)
{
    if(!text.length() || text.length()>32)return false;
    errno=0;char* end=nullptr;value=strtod(text.c_str(),&end);
    return !errno && end && *end==0 && end!=text.c_str() && isfinite(value);
}
static bool readInteger(const String& text,int& value)
{
    double n;if(!readNumber(text,n) || n!=floor(n) || n<-2147483647.0 || n>2147483647.0)return false;
    value=int(n);return true;
}

// Nätverket och webbservern finns bara under första uppstartens konfigurationsfönster.
static void runConfigurationPortal(time_t closeAt,uint32_t fallbackMs)
{
    if(!validApPassword(config.apPassword))return; // aldrig ett oskyddat reservnät
    WiFi.persistent(false);WiFi.mode(WIFI_AP);
    WiFi.softAPConfig(IPAddress(192,168,4,1),IPAddress(192,168,4,1),IPAddress(255,255,255,0));
    if(!WiFi.softAP(config.apName.c_str(),config.apPassword.c_str(),1,false,2)){WiFi.mode(WIFI_OFF);return;}
    WebServer web(80);DNSServer dns;
    dns.start(53,"*",IPAddress(192,168,4,1));
    char random[33];snprintf(random,sizeof(random),"%08lx%08lx%08lx%08lx",
        (unsigned long)esp_random(),(unsigned long)esp_random(),(unsigned long)esp_random(),(unsigned long)esp_random());
    String token=random;
    ConfigurationWindow window={closeAt,millis(),fallbackMs};
    auto expired=[&](){return window.expired(time(nullptr),millis());};
    auto send=[&](int code,const String& body){
        web.sendHeader("Cache-Control","no-store");web.sendHeader("X-Frame-Options","DENY");
        web.send(code,"text/html; charset=utf-8",body);
    };
    web.on("/",HTTP_GET,[&](){
        if(expired()){send(410,"Konfigurationstiden har gått ut.");return;}
        String h=R"HTML(<!doctype html><html lang="sv"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>VesselDisplay</title><style>body{font:17px system-ui;max-width:620px;margin:24px auto;padding:0 16px;background:#fafafa}label{display:block;margin:18px 0}input{display:block;width:100%;box-sizing:border-box;padding:10px;font:inherit}button{padding:12px 22px;font:inherit}small{display:block;color:#444}fieldset{margin:24px 0;border:1px solid #bbb}</style><h1>VesselDisplay</h1><p>Nätverket stängs automatiskt vid nästa ordinarie displayuppdatering. Spara innan dess. Displayens bild ligger kvar under konfigureringen.</p>)HTML";
        if(closeAt){tm t;localtime_r(&closeAt,&t);char until[16];strftime(until,sizeof(until),"%H:%M:%S",&t);h+="<p>Stänger klockan <strong>"+String(until)+"</strong>.</p>";}
        else h+="<p>Klockan är inte synkroniserad. Nätverket stängs senast fem minuter efter att det öppnats.</p>";
        if(configurationSaved)h+="<p><strong>Inställningarna är sparade.</strong> De börjar användas när nätverket stängs. Nytt namn eller lösenord för konfigurationsnätverket gäller vid nästa uppstart.</p>";
        h+="<form method='post' action='/save'><input type='hidden' name='token' value='"+token+"'>";
        auto field=[&](const char* name,const char* label,const String& value,const char* type,const char* attrs=""){
            h+="<label>"+String(label)+"<input name='"+name+"' type='"+type+"' value='"+htmlEscape(value)+"' "+attrs+"></label>";
        };
        h+="<fieldset><legend>Fartyg</legend>";
        field("lat","Latitud",String(config.numbers.latitude,6),"number","step='0.000001' min='-85' max='85' required");
        field("lon","Longitud",String(config.numbers.longitude,6),"number","step='0.000001' min='-180' max='180' required");
        field("radius","Radie i km",String(config.numbers.radiusKm,2),"number","step='0.1' min='0.1' max='20' required");
        field("residence","Visningstid för ett fartyg, minuter",String(config.numbers.residenceMinutes),"number","min='5' max='1440' required");
        h+="<small>Högst två fartyg visas. Ankrade fartyg döljs alltid. SVEA tillåts bara i första presentationen efter uppstart.</small></fieldset><fieldset><legend>Klocka och hämtning</legend>";
        field("start","Natten börjar",clockInput(config.numbers.nightStart),"time","required");
        field("end","Natten slutar",clockInput(config.numbers.nightEnd),"time","required");
        field("interval","Nattintervall, minuter (5, 10, 15, 20, 30 eller 60)",String(config.numbers.nightInterval),"number","min='5' max='60' step='5' required");
        field("advance","Tidsförsprång, sekunder",String(config.numbers.advanceSeconds),"number","min='0' max='120' required");
        field("fetch","Tidsbudget för anslutning och hämtning, sekunder",String(config.numbers.fetchSeconds),"number","min='10' max='60' required");
        field("calibration","RC-kalibrering, intervall i timmar",String(config.numbers.calibrationHours),"number","min='1' max='24' required");
        field("ntp","NTP-server",config.ntpHost,"text","maxlength='253' required");
        h+="<small>Dagintervallet är alltid fem minuter. Tidszonen är svensk tid med automatisk sommar- och vintertid.</small></fieldset><fieldset><legend>Internet och Pelyr</legend>";
        field("ssid","Wi-Fi-namn (tomt använder tidigare TRMNL-nätverk)",config.wifiSsid,"text","maxlength='32'");
        field("wifiPwd","Nytt Wi-Fi-lösenord", "","password","maxlength='63' autocomplete='new-password'");
        h+="<label><input style='width:auto' type='checkbox' name='openWifi' value='1'> Wi-Fi-nätverket saknar lösenord</label>";
        field("key","Ny Pelyr API-nyckel","","password","maxlength='512' autocomplete='new-password'");
        h+="<small>Tomma lösenords- och nyckelfält behåller tidigare värden. Sparade hemligheter visas aldrig på sidan.</small></fieldset><fieldset><legend>Konfigurationsnätverk</legend>";
        field("apName","Nätverksnamn",config.apName,"text","maxlength='32' required");
        field("apPwd","Nytt lösenord (8–63 ASCII-tecken)","","password","maxlength='63' autocomplete='new-password'");
        h+="<small>Nytt nätverksnamn och lösenord gäller nästa gång displayen startas med strömbrytaren.</small></fieldset><button>Spara inställningar</button></form></html>";
        send(200,h);
    });
    web.on("/save",HTTP_POST,[&](){
        if(expired()){send(410,"Tiden har gått ut. Starta om displayen för att konfigurera igen.");return;}
        if(web.arg("token")!=token){send(403,"Ogiltigt formulär. Öppna sidan igen.");return;}
        if(web.args()>20){send(400,"För många fält.");return;}
        for(int i=0;i<web.args();i++)if(web.arg(i).length()>512){send(400,"För långt fält.");return;}
        DeviceSettings next=config;
        bool numbers=readNumber(web.arg("lat"),next.numbers.latitude) && readNumber(web.arg("lon"),next.numbers.longitude) &&
            readNumber(web.arg("radius"),next.numbers.radiusKm) && readInteger(web.arg("residence"),next.numbers.residenceMinutes) &&
            readClockInput(web.arg("start"),next.numbers.nightStart) && readClockInput(web.arg("end"),next.numbers.nightEnd) &&
            readInteger(web.arg("interval"),next.numbers.nightInterval) && readInteger(web.arg("advance"),next.numbers.advanceSeconds) &&
            readInteger(web.arg("fetch"),next.numbers.fetchSeconds) &&
            readInteger(web.arg("calibration"),next.numbers.calibrationHours);
        next.ntpHost=web.arg("ntp");next.ntpHost.trim();next.wifiSsid=web.arg("ssid");next.wifiSsid.trim();
        next.apName=web.arg("apName");next.apName.trim();
        if(web.arg("wifiPwd").length())next.wifiPassword=web.arg("wifiPwd");
        if(web.arg("openWifi")=="1")next.wifiPassword="";
        if(web.arg("key").length()){next.apiKey=web.arg("key");next.apiKey.trim();}
        if(web.arg("apPwd").length())next.apPassword=web.arg("apPwd");
        if(!numbers || !validDeviceSettings(next,true)){
            send(400,"Ogiltiga inställningar. Kontrollera intervall, gränser och lösenord. Inget har sparats. <a href='/'>Tillbaka</a>");return;
        }
        if(!saveConfiguration(next)){send(500,"Kunde inte spara. Tidigare inställningar behålls.");return;}
        // Formuläret uppdateras, men aktiva radio- och schemainställningar ändras först efter stängning.
        config=next;configurationSaved=true;
        web.sendHeader("Location","/");web.send(303,"text/plain","");
    });
    web.onNotFound([&](){web.sendHeader("Location","http://192.168.4.1/");web.send(302,"text/plain","");});
    web.begin();
    while(!expired()){dns.processNextRequest();web.handleClient();delay(10);}
    web.stop();dns.stop();WiFi.softAPdisconnect(true);WiFi.mode(WIFI_OFF);
}
