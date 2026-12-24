/*
 * Dynamic Top | dtop
 * Copyright (c) 2026 - Talha "tal" Ijaz
 * Licensed under the GNU General Public License v3.0. See LICENSE file in the project root.
 * https://github.com/Talha-Ijaz-Qureshi/dtop
 */

#ifndef DTOP_BATTERY_H
#define DTOP_BATTERY_H
#include <stdbool.h>

typedef struct {
    bool   found;
    char   dir[128];
    double watts;
    char   status[32];
    char   cap[16];
} BatteryInfo;

void batteryInit(BatteryInfo *bat);
void batteryRead(BatteryInfo *bat);

#endif
