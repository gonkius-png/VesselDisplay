#pragma once
#include <stdint.h>
#include <math.h>
#include <string.h>

constexpr int MAX_SHIPS = 32;
static double DISPLAY_LAT = 58.638306;
static double DISPLAY_LON = 16.630469;
static double RADIUS_KM = 4.0;
static uint64_t SHIP_LIMIT_MS = 3600000ULL;
enum ShipFields : uint16_t { HAS_SPEED=1, HAS_COURSE=2, HAS_LENGTH=4,
    HAS_BEAM=8, HAS_DRAUGHT=16, HAS_TYPE=32 };

struct Ship {
    uint32_t mmsi;
    double lat, lon;
    uint64_t arrived;
    uint32_t staticEpoch;
    float speed, course, length, beam, draught;
    uint16_t fields;
    uint8_t type;
    int8_t navStatus; // -1: okänd, 1: ankrat
    char name[41], destination[41], eta[12];
    char positionLicense[8], staticLicense[8];
};

static double shipDistance(double lat, double lon)
{
    constexpr double RAD=3.14159265358979323846/180.0;
    double a=DISPLAY_LAT*RAD, b=lat*RAD;
    double dlat=b-a, dlon=(lon-DISPLAY_LON)*RAD;
    double h=sin(dlat/2)*sin(dlat/2)+cos(a)*cos(b)*sin(dlon/2)*sin(dlon/2);
    return 12742.0*asin(sqrt(fmin(1.0,fmax(0.0,h))));
}

static bool isShipMmsi(uint32_t mmsi)
{
    // Uteslut sjömärken, flygplan och nödsändare.
    uint32_t mid=mmsi/1000000;
    return mid>=201 && mid<=775;
}

static int findShip(const Ship* ships,uint32_t mmsi)
{
    if (!mmsi) return -1;
    for (int i=0;i<MAX_SHIPS;i++) if (ships[i].mmsi==mmsi) return i;
    return -1;
}

static int updateShipPosition(Ship* ships,uint32_t mmsi,double lat,double lon,uint64_t now)
{
    if (!isShipMmsi(mmsi) || !isfinite(lat) || !isfinite(lon)
        || lat < -90 || lat > 90 || lon < -180 || lon > 180) return -1;
    int index=findShip(ships,mmsi);
    if (shipDistance(lat,lon)>RADIUS_KM) {
        if (index>=0) ships[index]=Ship{};
        return -1;
    }
    if (index<0) {
        for (int i=0;i<MAX_SHIPS;i++) if (!ships[i].mmsi) { index=i;break; }
        if (index<0) return -2; // tabellen är full; dölj inte problemet
        ships[index]=Ship{};
        ships[index].mmsi=mmsi;
        ships[index].arrived=now;
        ships[index].navStatus=-1;
    }
    ships[index].lat=lat; ships[index].lon=lon;
    return index;
}

static bool excludedShipName(const char* name)
{
    // Matcha hela namnet, oavsett gemener och omgivande AIS-mellanslag.
    while (*name==' ') name++;
    const char* blocked="SVEA";
    for(int i=0;i<4;i++) {
        char c=*name++;
        if(c>='a' && c<='z')c-=32;
        if(c!=blocked[i])return false;
    }
    while(*name==' ')name++;
    return *name==0;
}

static int selectShips(const Ship* ships,uint64_t now,int* selected,bool allowSvea=false)
{
    selected[0]=selected[1]=-1;
    double closest=1e9,second=1e9;
    int count=0;
    for (int i=0;i<MAX_SHIPS;i++) {
        const Ship& s=ships[i];
        if (!s.mmsi || s.navStatus==1 || (!allowSvea && excludedShipName(s.name)) || now-s.arrived>SHIP_LIMIT_MS) continue;
        double d=shipDistance(s.lat,s.lon);
        if (d>RADIUS_KM) continue;
        count++;
        if (d<closest || (d==closest && selected[0]>=0 && s.mmsi<ships[selected[0]].mmsi)) {
            second=closest;selected[1]=selected[0];closest=d;selected[0]=i;
        } else if (d<second) {second=d;selected[1]=i;}
    }
    return count;
}
