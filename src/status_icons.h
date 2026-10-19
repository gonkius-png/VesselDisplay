#pragma once
#include <bb_epaper.h>
// Same 24x24 footprint as previous icons. Pixel labels avoid font clipping.
enum StatusKind { STATUS_WIFI, STATUS_AIS, STATUS_TIME };
static uint8_t statusLetter(char c,int row)
{
    static const uint8_t A[]={14,17,17,31,17,17,17},I[]={31,4,4,4,4,4,31},
        S[]={15,16,16,14,1,1,30},T[]={31,4,4,4,4,4,4},
        D[]={30,17,17,17,17,17,30},W[]={17,17,17,21,21,21,10},
        F[]={31,16,16,30,16,16,16};
    const uint8_t* g=c=='A'?A:c=='I'?I:c=='S'?S:c=='T'?T:c=='D'?D:c=='W'?W:c=='F'?F:nullptr;
    return g?g[row]:0;
}
static void drawStatusIcon(BBEPAPER& d,int x,int y,StatusKind kind)
{
    d.fillRect(x-2,y-2,24,24,BBEP_GRAY3);
    const char* label=kind==STATUS_WIFI?"WIFI":kind==STATUS_AIS?"AIS":"TID";
    int left=kind==STATUS_WIFI?x-2:x+1;
    for(int n=0;label[n];n++)for(int row=0;row<7;row++)for(int col=0;col<5;col++)
        if(statusLetter(label[n],row)&(16>>col))d.drawPixel(left+n*6+col,y-2+row,BBEP_GRAY0);
    if(kind==STATUS_WIFI){
        // Wi-Fi waves with diagonal strike.
        d.drawLine(x+1,y+10,x+5,y+7,BBEP_GRAY0);d.drawLine(x+5,y+7,x+13,y+7,BBEP_GRAY0);d.drawLine(x+13,y+7,x+17,y+10,BBEP_GRAY0);
        d.drawLine(x+4,y+13,x+7,y+11,BBEP_GRAY0);d.drawLine(x+7,y+11,x+11,y+11,BBEP_GRAY0);d.drawLine(x+11,y+11,x+14,y+13,BBEP_GRAY0);
        d.fillRect(x+8,y+17,3,3,BBEP_GRAY0);d.drawLine(x+1,y+7,x+18,y+20,BBEP_GRAY0);
    }else if(kind==STATUS_TIME){
        d.drawCircle(x+8,y+14,5,BBEP_GRAY0);
        d.drawLine(x+8,y+14,x+8,y+10,BBEP_GRAY0);d.drawLine(x+8,y+14,x+11,y+15,BBEP_GRAY0);
        d.fillRect(x+17,y+9,2,7,BBEP_GRAY0);d.fillRect(x+17,y+18,2,2,BBEP_GRAY0);
    }else{
        d.drawLine(x+9,y+7,x+1,y+20,BBEP_GRAY0);d.drawLine(x+9,y+7,x+18,y+20,BBEP_GRAY0);d.drawLine(x+1,y+20,x+18,y+20,BBEP_GRAY0);
        d.fillRect(x+8,y+11,2,5,BBEP_GRAY0);d.fillRect(x+8,y+18,2,1,BBEP_GRAY0);
    }
}
