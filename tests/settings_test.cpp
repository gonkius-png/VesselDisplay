#include <cassert>
#include <initializer_list>
#include <cstdlib>
#include <cstdio>
#include "../src/settings_model.h"
static time_t at(int hour,int minute,int second=0){
 tm t={};t.tm_year=126;t.tm_mon=9;t.tm_mday=14;t.tm_hour=hour;t.tm_min=minute;t.tm_sec=second;
 t.tm_isdst=-1;return mktime(&t);
}
int main(){
 setenv("TZ","CET-1CEST,M3.5.0,M10.5.0/3",1);tzset();
 NumericSettings s;assert(validNumbers(s));
 assert(s.calibrationHours==4);s.calibrationHours=0;assert(!validNumbers(s));
 s.calibrationHours=25;assert(!validNumbers(s));s.calibrationHours=4;
 assert(nextConfiguredSlot(s,at(14,42)+60)==at(14,45));
 assert(nextConfiguredSlot(s,at(14,44)+60)==at(14,50));
 assert(nextConfiguredSlot(s,at(22,1)+60)==at(22,15));
 assert(currentConfiguredSlot(s,at(14,44)+60)==at(14,45));
 assert(currentConfiguredSlot(s,at(22,8)+60)==at(22,0));
 tm t={};t.tm_hour=6;t.tm_min=59;assert(intervalFor(s,t)==15);
 t.tm_hour=7;t.tm_min=0;assert(intervalFor(s,t)==5);
 s.nightStart=8*60;s.nightEnd=17*60;t.tm_hour=12;assert(intervalFor(s,t)==15);
 t.tm_hour=20;assert(intervalFor(s,t)==5);
 for(int value:{5,10,15,20,30,60}){s.nightInterval=value;assert(validNumbers(s));}
 s.nightInterval=25;assert(!validNumbers(s));s.nightInterval=15;
 s.radiusKm=NAN;assert(!validNumbers(s));s.radiusKm=4;
 s.advanceSeconds=121;assert(!validNumbers(s));s.advanceSeconds=60;
 s.nightEnd=s.nightStart;assert(!validNumbers(s));s=NumericSettings{};
 ConfigurationWindow w={at(14,44),1000,120000};
 assert(!w.expired(at(14,43),2000));assert(w.expired(at(14,44),2000));
 // Ändringar i schemat påverkar inte den redan öppnade konfigurationens sluttid.
 s.advanceSeconds=0;s.nightInterval=30;assert(w.expired(at(14,44),2000));
 ConfigurationWindow fallback={0,0xffffff00U,300000};
 assert(!fallback.expired(0,100));assert(fallback.expired(0,uint32_t(0xffffff00U+300000U)));
 puts("Settings OK: validation, day/night boundaries, startup clock phrase, immutable portal deadline, no-NTP fallback, millis wrap");
}
