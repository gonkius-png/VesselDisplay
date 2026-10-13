#pragma once
#include <stdint.h>
#include <math.h>
#include <string.h>

constexpr int MAX_SHIPS = 32;
constexpr double DISPLAY_LAT = 58.638306;
constexpr double DISPLAY_LON = 16.630469;
constexpr double RADIUS_KM = 10.0;
constexpr uint64_t SHIP_LIMIT_MS = 3600000ULL;

struct Ship {
    uint32_t mmsi;
    double lat, lon;
    uint64_t arrived;
    float speed, course, length;
    bool hasSpeed, hasCourse, hasLength;
    char name[49];
    char destination[49];
};

static double shipDistance(double lat, double lon)
{
    constexpr double RAD = 3.14159265358979323846 / 180.0;
    double a = DISPLAY_LAT * RAD, b = lat * RAD;
    double dlat = b - a, dlon = (lon - DISPLAY_LON) * RAD;
    double h = sin(dlat/2)*sin(dlat/2)
        + cos(a)*cos(b)*sin(dlon/2)*sin(dlon/2);
    return 12742.0 * asin(sqrt(fmin(1.0, fmax(0.0, h))));
}

static int findShip(Ship* ships, uint32_t mmsi)
{
    for (int i=0; i<MAX_SHIPS; i++) {
        if (ships[i].mmsi == mmsi) return i;
    }
    return -1;
}

static int updateShipPosition(Ship* ships, uint32_t mmsi,
                             double lat, double lon, uint64_t now)
{
    if (!mmsi || !isfinite(lat) || !isfinite(lon)
        || lat < -90 || lat > 90 || lon < -180 || lon > 180) return -1;
    int index = findShip(ships, mmsi);
    if (shipDistance(lat, lon) > RADIUS_KM) {
        if (index >= 0) ships[index] = Ship{};
        return -1;
    }
    if (index < 0) {
        for (int i=0; i<MAX_SHIPS; i++) {
            if (!ships[i].mmsi) { index=i; break; }
        }
        if (index < 0) return -1;
        ships[index] = Ship{};
        ships[index].mmsi = mmsi;
        ships[index].arrived = now;
    }
    ships[index].lat = lat;
    ships[index].lon = lon;
    return index;
}

static int selectShips(const Ship* ships, uint64_t now, int* selected)
{
    selected[0] = selected[1] = -1;
    int count = 0;
    double closest = 1e9, second = 1e9;
    for (int i=0; i<MAX_SHIPS; i++) {
        if (!ships[i].mmsi || now - ships[i].arrived > SHIP_LIMIT_MS) continue;
        double d = shipDistance(ships[i].lat, ships[i].lon);
        if (d > RADIUS_KM) continue;
        count++;
        if (d < closest) {
            second = closest; selected[1] = selected[0];
            closest = d; selected[0] = i;
        } else if (d < second) {
            second = d; selected[1] = i;
        }
    }
    return count;
}
