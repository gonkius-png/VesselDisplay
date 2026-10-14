#include <cassert>
#include <cstdio>
#include "../src/ship_tracker.h"
int main(){
 Ship s[MAX_SHIPS]={};int sel[2];const unsigned id=265000001;
 assert(selectShips(s,0,sel)==0);
 int a=updateShipPosition(s,id,DISPLAY_LAT,DISPLAY_LON,1000);assert(a>=0);
 assert(selectShips(s,1000,sel)==1);
 s[a].speed=0;s[a].navStatus=0;assert(selectShips(s,1000,sel)==1);
 strcpy(s[a].name,"SVEA");assert(selectShips(s,1000,sel)==0);
 assert(selectShips(s,1000,sel,true)==1);
 s[a].navStatus=1;assert(selectShips(s,1000,sel,true)==0);
 s[a].navStatus=0;assert(selectShips(s,1000,sel)==0);
 strcpy(s[a].name," svea ");assert(selectShips(s,1000,sel)==0);
 strcpy(s[a].name,"SVEABORG");assert(selectShips(s,1000,sel)==1);
 strcpy(s[a].name,"S");assert(selectShips(s,1000,sel)==1);
 s[a].name[0]=0;
 s[a].navStatus=1;assert(selectShips(s,1000,sel)==0);
 updateShipPosition(s,id+1,DISPLAY_LAT+.01,DISPLAY_LON,1000);
 updateShipPosition(s,id+2,DISPLAY_LAT+.02,DISPLAY_LON,1000);
 assert(selectShips(s,1000,sel)==2 && s[sel[0]].mmsi==id+1 && s[sel[1]].mmsi==id+2);
 s[a].navStatus=0;assert(selectShips(s,1000,sel)==3 && s[sel[0]].mmsi==id);
 assert(selectShips(s,3601000,sel)==3);assert(selectShips(s,3601001,sel)==0);
 updateShipPosition(s,id,DISPLAY_LAT,DISPLAY_LON,3602000);assert(s[a].arrived==1000);
 assert(selectShips(s,3602000,sel)==0);
 updateShipPosition(s,id,DISPLAY_LAT+.05,DISPLAY_LON,3603000);assert(findShip(s,id)<0);
 a=updateShipPosition(s,id,DISPLAY_LAT,DISPLAY_LON,3604000);assert(s[a].arrived==3604000);
 assert(selectShips(s,3604000,sel)==1);
 assert(updateShipPosition(s,id+3,91,0,0)==-1);
 assert(updateShipPosition(s,992650001,DISPLAY_LAT,DISPLAY_LON,0)==-1);
 for(int i=3;i<MAX_SHIPS;i++)assert(updateShipPosition(s,id+i,DISPLAY_LAT,DISPLAY_LON,3604000)>=0);
 assert(updateShipPosition(s,id+99,DISPLAY_LAT,DISPLAY_LON,3604000)==-2);
 printf("Tracker OK: radius %.1f km, anchored filter, zero speed, nearest order, residence/return, invalid positions, capacity; ship RTC table %zu bytes\n",RADIUS_KM,sizeof(s));
}