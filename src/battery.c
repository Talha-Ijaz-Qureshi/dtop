/*
 * Dynamic Top | dtop
 * Copyright (c) 2026 - Talha "tal" Ijaz
 * Licensed under the GNU General Public License v3.0. See LICENSE file in the project root.
 * https://github.com/Talha-Ijaz-Qureshi/dtop
 */

#define _POSIX_C_SOURCE 200809L

#include "battery.h"
#include "sysfs.h"
#include <glob.h>
#include <stdio.h>
#include <string.h>

void batteryInit(BatteryInfo *bat) {
    memset(bat, 0, sizeof(*bat));
    glob_t g = {0};
    if (glob("/sys/class/power_supply/BAT*", 0, NULL, &g) != 0) {
        return;
    }
    for (size_t i = 0; i < g.gl_pathc; i++) {
        char path[256];
        long long uw = 0;
        snprintf(path, sizeof(path), "%s/power_now", g.gl_pathv[i]);
        if (readInt(path, &uw)) {
            bat->found = true;
            snprintf(bat->dir, sizeof(bat->dir), "%s", g.gl_pathv[i]);
            break;
        }
    }
    globfree(&g);
}

void batteryRead(BatteryInfo *bat) {
    if (!bat->found) {
        return;
    }
    char path[256];
    long long uw = 0;
    snprintf(path, sizeof(path), "%s/power_now", bat->dir);
    bat->watts = readInt(path, &uw) ? (double)uw / 1e6 : 0.0;
    snprintf(path, sizeof(path), "%s/status", bat->dir);
    readTextOr(path, bat->status, sizeof(bat->status), "?");
    snprintf(path, sizeof(path), "%s/capacity", bat->dir);
    readTextOr(path, bat->cap, sizeof(bat->cap), "?");
}
