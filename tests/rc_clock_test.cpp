#include <cassert>
#include <cstdio>
#include "../src/rc_clock.h"
static RcClock sample(double speed){
 RcClock r;r.sleepReferenceTrusted=true;r.sleepStartUtcUs=1000000000000LL;
 r.expectedWakeUtcUs=r.sleepStartUtcUs+240000000;r.loadedTimerUs=240000000;
 int64_t elapsed=llround(double(r.loadedTimerUs)/speed);
 // 15 sekunder för anslutning/NTP får inte räknas som timerfel.
 assert(calibrateRc(r,r.sleepStartUtcUs+elapsed+15000000,15000000,4));
 assert(fabs(r.factor-speed)<0.0000001);return r;
}
int main(){
 RcClock slow=sample(.98),fast=sample(1.02);
 assert(correctedTimerUs(slow,240000000)==235200000);
 assert(correctedTimerUs(fast,240000000)==244800000);
 assert(!calibrationDue(slow,slow.lastCalibrationUtcUs+14399000000LL,4));
 assert(calibrationDue(slow,slow.lastCalibrationUtcUs+14400000000LL,4));
 assert(calibrationDue(slow,slow.lastCalibrationUtcUs+3600000000LL,1));
 double old=slow.factor;
 assert(!calibrateRc(slow,slow.lastCalibrationUtcUs+1000000,15000000,4));assert(slow.factor==old);
 RcClock missing;assert(!calibrateRc(missing,1000000000,1000000,4));assert(missing.factor==1);
 RcClock bad;bad.sleepReferenceTrusted=true;bad.loadedTimerUs=240000000;
 assert(!calibrateRc(bad,1000000000000LL,15000000,4));assert(bad.factor==1 && bad.lastCalibrationUtcUs==0);
 RcClock shortSample;shortSample.sleepReferenceTrusted=true;shortSample.loadedTimerUs=1000000;
 assert(!calibrateRc(shortSample,1000000,0,4));
 assert(correctedTimerUs(missing,-1)==1000000);
 puts("RC OK: slow/fast correction, network latency removed, first sample, interval 1/4 h, rejected/missing samples retain correction");
}
