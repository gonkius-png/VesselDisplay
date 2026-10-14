#pragma once
#include "Arduino.h"
constexpr int HTTP_GET=0,HTTP_POST=1;
extern int responseCode;extern String responseBody;extern bool webStopped;
extern std::function<void(class WebServer&)> requestDriver;
class WebServer {
public:
 std::map<String,String> argsMap;
 std::map<std::pair<String,int>,std::function<void()>> routes;
 explicit WebServer(int){}
 void on(const String& path,int method,std::function<void()> cb){routes[{path,method}]=cb;}
 void onNotFound(std::function<void()> cb){}
 void sendHeader(const char*,const String&){}
 void send(int code,const char*,const String& s){responseCode=code;responseBody=s;}
 String arg(const char* key){return argsMap[key];}
 String arg(int n){auto it=argsMap.begin();std::advance(it,n);return it->second;}
 int args(){return argsMap.size();}
 void begin(){}
 void handleClient(){requestDriver(*this);}
 void stop(){webStopped=true;}
};
