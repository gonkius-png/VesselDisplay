#pragma once
#include <math.h>
#include <stdint.h>
#include <time.h>

struct NumericSettings {
    double latitude=58.638306, longitude=16.630469, radiusKm=4.0;
    int residenceMinutes=60, nightStart=22*60, nightEnd=7*60;
    int nightInterval=15, advanceSeconds=60, fetchSeconds=60, calibrationHours=4;
};
static bool validNumbers(const NumericSettings& s)
{
    return isfinite(s.latitude) && fabs(s.latitude)<=85 &&
        isfinite(s.longitude) && fabs(s.longitude)<=180 &&
        isfinite(s.radiusKm) && s.radiusKm>=0.1 && s.radiusKm<=20 &&
        s.residenceMinutes>=5 && s.residenceMinutes<=1440 &&
        s.nightStart>=0 && s.nightStart<1440 && s.nightEnd>=0 && s.nightEnd<1440 &&
        s.nightStart!=s.nightEnd && s.nightInterval>=5 && s.nightInterval<=60 &&
        s.nightInterval%5==0 && 60%s.nightInterval==0 &&
        s.advanceSeconds>=0 && s.advanceSeconds<=120 &&
        s.fetchSeconds>=10 && s.fetchSeconds<=60 && s.calibrationHours>=1 && s.calibrationHours<=24;
}
static int intervalFor(const NumericSettings& s,const tm& t)
{
    int minute=t.tm_hour*60+t.tm_min;
    bool night=s.nightStart<s.nightEnd ? minute>=s.nightStart && minute<s.nightEnd
        : minute>=s.nightStart || minute<s.nightEnd;
    return night?s.nightInterval:5;
}
static time_t nextConfiguredSlot(const NumericSettings& s,time_t after)
{
    time_t candidate=(after/60+1)*60;
    for(int i=0;i<1440;i++,candidate+=60){
        tm local={};localtime_r(&candidate,&local);
        if(local.tm_min%intervalFor(s,local)==0)return candidate;
    }
    return candidate;
}
static time_t currentConfiguredSlot(const NumericSettings& s,time_t now)
{
    // Kalendersekunder bakåt undviker mktime-tvetydighet vid vintertidsbyte.
    time_t candidate=(now/60)*60;
    for(int i=0;i<60;i++,candidate-=60){
        tm local={};localtime_r(&candidate,&local);
        if(local.tm_min%intervalFor(s,local)==0)return candidate;
    }
    return candidate;
}

struct ConfigurationWindow {
    time_t closeAt;
    uint32_t openedAt,maximumMs;
    bool expired(time_t now,uint32_t ticks) const {
        return (closeAt && now>=closeAt) || uint32_t(ticks-openedAt)>=maximumMs;
    }
};
