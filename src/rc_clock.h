#pragma once
#include <stdint.h>
#include <math.h>
struct RcClock {
    double factor=1.0; // programmerade timer-us per verklig us
    int64_t sleepStartUtcUs=0,expectedWakeUtcUs=0,loadedTimerUs=0,lastCalibrationUtcUs=0;
    bool sleepReferenceTrusted=false;
};
static int64_t correctedTimerUs(const RcClock& rc,int64_t desiredUs)
{
    if(desiredUs<1000000)desiredUs=1000000;
    double f=isfinite(rc.factor) && rc.factor>=0.8 && rc.factor<=1.2?rc.factor:1.0;
    return int64_t(llround(double(desiredUs)*f));
}
static bool calibrationDue(const RcClock& rc,int64_t utcUs,int intervalHours)
{
    return !rc.lastCalibrationUtcUs || utcUs<rc.lastCalibrationUtcUs ||
        utcUs-rc.lastCalibrationUtcUs>=int64_t(intervalHours)*3600000000LL;
}
static bool calibrateRc(RcClock& rc,int64_t ntpUtcUs,int64_t awakeUs,int intervalHours)
{
    if(!calibrationDue(rc,ntpUtcUs,intervalHours) || !rc.sleepReferenceTrusted || awakeUs<0)return false;
    int64_t actualWake=ntpUtcUs-awakeUs;
    int64_t actualSleep=actualWake-rc.sleepStartUtcUs;
    // Korta/reversed mätningar och orimliga avvikelser får inte ändra timern.
    if(actualSleep<30000000LL || rc.loadedTimerUs<30000000LL)return false;
    double measured=double(rc.loadedTimerUs)/double(actualSleep);
    if(!isfinite(measured) || measured<0.8 || measured>1.2)return false;
    rc.factor=measured;rc.lastCalibrationUtcUs=ntpUtcUs;
    return true;
}
