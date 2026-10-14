#include "stubs/Arduino.h"
#include <cassert>
constexpr int WIFI_OFF=0,WIFI_AP=1;
struct WiFiMock {
 int current=0;String password;
 void persistent(bool){} void mode(int m){current=m;}
 bool softAPConfig(IPAddress,IPAddress,IPAddress){return true;}
 bool softAP(const char*,const char* p,int,bool,int){password=p;return true;}
 void softAPdisconnect(bool){}
} WiFi;
int writes=0;String stored;
class Preferences {public:
 bool begin(const char*,bool){return true;}void end(){}
 String getString(const char*,const char*){return "";}
 size_t putString(const char*,const String& s){writes++;stored=s;return s.length();}
};
// Skrivnings-/läsningsmock: dessa tester verifierar formulär och NVS-anrop, inte ArduinoJson.
struct JsonValue {
 template<class T>JsonValue& operator=(const T&){return *this;}
 template<class T>T operator|(const T& fallback)const{return fallback;}
 template<class T>T as()const{return T();}
 bool operator==(int)const{return false;}
};
class JsonDocument {public:JsonValue operator[](const char*){return JsonValue{};}bool overflowed(){return false;} };
inline bool deserializeJson(JsonDocument&,const String&){return true;}
inline size_t serializeJson(JsonDocument&,String& s){s="mock-config";return s.length();}
static const char* PELYR_API_KEY="PRIVATE-API-KEY";
#define VESSEL_CONFIG_PASSWORD "test-private-password"
#include "../src/ship_tracker.h"
#include "../src/config_portal.h"
uint32_t ticks=0;int responseCode=0;String responseBody;bool webStopped=false;
std::function<void(WebServer&)> requestDriver;
int main(){
 loadConfiguration();
 assert(validApPassword(config.apPassword));assert(!validApPassword("short"));
 assert(!validApPassword("BYT-DETTA-LOSENORD"));
 assert(htmlEscape("<\"&'>")=="&lt;&quot;&amp;&#39;&gt;");
 int minutes;assert(readClockInput("22:05",minutes) && minutes==1325);
 assert(!readClockInput("24:00",minutes));assert(!readClockInput("12:99",minutes));
 int integer;assert(!readInteger("15x",integer));assert(!readInteger("15.5",integer));
 double d;assert(!readNumber("NaN",d));assert(!readNumber("",d));
 int step=0;String token;
 requestDriver=[&](WebServer& w){
  if(step==0){
   w.routes[{"/",HTTP_GET}]();assert(responseCode==200);
   assert(responseBody.find("PRIVATE-API-KEY")==String::npos);
   assert(responseBody.find("test-private-password")==String::npos);
   auto start=responseBody.find("name='token' value='");assert(start!=String::npos);start+=20;
   token=responseBody.substr(start,responseBody.find("'",start)-start);
   w.argsMap={{"token",token},{"lat","58.638306"},{"lon","16.630469"},{"radius","4"},{"residence","60"},
    {"start","22:00"},{"end","07:00"},{"interval","15"},{"advance","60"},{"fetch","60"},
    {"calibration","4"},{"ntp","pool.ntp.org"},{"ssid",""},{"wifiPwd",""},{"key",""},{"apName","VesselDisplay"},{"apPwd",""}};
  }else if(step==1){w.argsMap["token"]="wrong";w.routes[{"/save",HTTP_POST}]();assert(responseCode==403 && writes==0);}
  else if(step==2){w.argsMap["token"]=token;w.argsMap["interval"]="25";w.routes[{"/save",HTTP_POST}]();assert(responseCode==400 && writes==0);}
  else if(step==3){w.argsMap["interval"]="15";w.argsMap["apPwd"]="new-private-password";
   w.routes[{"/save",HTTP_POST}]();assert(responseCode==303 && writes==1 && configurationSaved);
   assert(config.apiKey=="PRIVATE-API-KEY");assert(WiFi.password=="test-private-password");
  }else if(step==4){w.routes[{"/",HTTP_GET}]();assert(responseBody.find("new-private-password")==String::npos);}
  step++;
 };
 runConfigurationPortal(0,100);
 assert(webStopped && WiFi.current==WIFI_OFF && ticks==100 && writes==1);
 puts("Portal OK: password protection, HTML escaping, strict field validation, token, rejected saves, single NVS write, secrets hidden, fixed closing time and radio shutdown (mocked hardware/API)");
}
