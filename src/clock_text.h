#pragma once
#include <Arduino.h>
#include <bb_epaper.h>
#include <time.h>
#include "clock_assets.h"

// Rita en komprimerad rasterbild. Ingen text eller font används här.
static void drawClockImage(BBEPAPER& display, const ClockImage& image, int top)
{
    uint32_t pixel = 0;
    for (uint32_t i = 0; i + 1 < image.size; i += 2) {
        uint8_t count = pgm_read_byte(image.data + i);
        uint8_t value = pgm_read_byte(image.data + i + 1);
        for (int repeat = 0; repeat < count; repeat++) {
            int x = pixel % 800;
            int y = top + pixel / 800;
            if (value != 255) {
                for (int p = 0; p < 4; p++) {
                    uint8_t gray = (value >> (6 - 2*p)) & 3;
                    if (gray != 3) display.drawPixel(x + p, y, gray);
                }
            }
            pixel += 4;
        }
    }
}

// Samma anrop som förut. t är det schemalagda klockslag som ska visas.
static void drawSwedishClock(BBEPAPER& display, const tm& t)
{
    // Behåll avrundningen för eventuella direkta testanrop.
    int rounded = ((t.tm_hour * 60 + t.tm_min + 2) / 5) * 5;
    int hour = (rounded / 60) % 24;
    int minute = rounded % 60;
    if (minute >= 25) hour++;
    int twelveHour = hour % 12;
    int hourIndex = twelveHour == 0 ? 11 : twelveHour - 1;

    display.fillScreen(BBEP_GRAY3);
    drawClockImage(display, clockTops[minute / 5], 0);
    drawClockImage(display, clockHours[hourIndex], 200);
}
