#include <cassert>
#include "../src/destination_format.h"
#include <cstdio>
#include <cstdlib>
#include "../src/eta_format.h"
#include "../src/port_names.h"
#include "../src/ship_tracker.h"
int main(){
 setenv("TZ","CET-1CEST,M3.5.0,M10.5.0/3",1);tzset();
 char result[64];auto received=parseReception("2026-10-14T08:00:00Z");assert(received);
 assert(formatEta("10-16T12:30",received,result,sizeof(result)) && !strcmp(result,"ETA: 16 oktober 14:30"));
 assert(formatEta("01-01T00:30",parseReception("2026-12-31T12:00:00Z"),result,sizeof(result)) && !strcmp(result,"ETA: 1 januari 01:30"));
 assert(formatEta("10-26T12:30",received,result,sizeof(result)) && !strcmp(result,"ETA: 26 oktober 13:30"));
 assert(formatEta("10-15T23:30",received,result,sizeof(result)) && !strcmp(result,"ETA: 16 oktober 01:30"));
 assert(!formatEta("00-00T24:60",received,result,sizeof(result)));
 assert(!formatEta("02-30T12:30",received,result,sizeof(result)));
 assert(!formatEta("10-16T12:30",0,result,sizeof(result)));
 assert(!parseReception("2026-02-30T08:00:00Z"));
 assert(parseReception("2026-10-14T08:00:00.123Z")==received);
 auto p=findPort("SENRK");assert(p && !strcmp(reinterpret_cast<const char*>(PORT_NAMES+p->offset),"Norrköping"));
 p=findPort("DEKEL");assert(p && !strcmp(reinterpret_cast<const char*>(PORT_NAMES+p->offset),"Kiel") && !strcmp(PORT_COUNTRIES[p->country],"Germany"));
 assert(!findPort("XXXXX"));
 assert(destinationText("SENRK")=="SENRK - Norrköping, Sweden");
 assert(destinationText(" se nrk ")=="SENRK - Norrköping, Sweden");
 assert(destinationText("SENRK>SEGVX")=="SEGVX - Gävle, Sweden");
 assert(destinationText(" se nrk > se gvx ")=="SEGVX - Gävle, Sweden");
 assert(destinationText("SEGVX>SENRK")=="SENRK - Norrköping, Sweden");
 for(const char* raw:{"SENRK>XXXXX","XXXXX>SEGVX","SENRK>SEGVX>DEKEL","SENRK>>SEGVX","SENRK>",">SEGVX","SENRK-SEGVX","FOR ORDERS",""})assert(destinationText(raw)==raw);
 assert(sizeof(Ship)*MAX_SHIPS+8*(8+160)<7200);
 puts("Voyage OK: ETA Swedish dates, UTC/local and year rollover, DST, invalid/missing values; Norrköping/Kiel lookup, route destination and free-text fallback; RTC size");
}
