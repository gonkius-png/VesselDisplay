#pragma once
#include <Arduino.h>
#include <bb_epaper.h>
#include <time.h>
#include "clock_face.h"

static String swedishTimePhrase(const tm& t)
{
    static const char* hours[]={"tolv","ett","två","tre","fyra","fem","sex","sju","åtta","nio","tio","elva"};
    static const char* prefix[]={"Klockan är ","Fem över ","Tio över ","Kvart över ","Tjugo över ","Fem i halv ","Halv ","Fem över halv ","Tjugo i ","Kvart i ","Tio i ","Fem i "};
    return String(prefix[t.tm_min/5])+hours[(t.tm_hour+(t.tm_min>=25))%12];
}

// Fixed 242px font, kerning and baselines for every phrase; >=15px margins.
static void drawSwedishClock(BBEPAPER& display, const tm& t)
{
    int rounded=((t.tm_hour*60+t.tm_min+2)/5)*5;
    tm shown=t;shown.tm_hour=(rounded/60)%24;shown.tm_min=rounded%60;
    String phrase=swedishTimePhrase(shown);
    int first=phrase.indexOf(' '), second=phrase.indexOf(' ',first+1);
    int cut=second<0?first:second;
    String rows[]={phrase.substring(0,cut),phrase.substring(cut+1)};
    const int baselines[]={211,426};
    display.fillScreen(BBEP_GRAY3);
    for(int i=0;i<2;i++){
        int width=clockFaceClockWidth(rows[i].c_str());
        drawClockFaceClock(display,rows[i].c_str(),(800-width)/2,baselines[i]);
    }
}
