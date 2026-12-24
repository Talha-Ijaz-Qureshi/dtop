/*
 * Dynamic Top | dtop
 * Copyright (c) 2026 - Talha "tal" Ijaz
 * Licensed under the GNU General Public License v3.0. See LICENSE file in the project root.
 * https://github.com/Talha-Ijaz-Qureshi/dtop
 */

#define _POSIX_C_SOURCE 200809L

#include "gpu.h"
#include "sysfs.h"
#include <glob.h>
#include <stdio.h>
#include <string.h>

void gpuInit(GpuInfo *gpu) {
    memset(gpu, 0, sizeof(*gpu));
    glob_t g = {0};
    if (glob("/sys/class/drm/card[0-9]*/device", 0, NULL, &g) != 0) {
        return;
    }
    for (size_t i = 0; i < g.gl_pathc; i++) {
        char path[320], vendor[32];
        snprintf(path, sizeof(path), "%s/vendor", g.gl_pathv[i]);
        if (readText(path, vendor, sizeof(vendor)) && strcmp(vendor, "0x8086") == 0) {
            gpu->found = true;
            snprintf(gpu->devDir, sizeof(gpu->devDir), "%s", g.gl_pathv[i]);
            snprintf(gpu->cardDir, sizeof(gpu->cardDir), "%s", gpu->devDir);
            char *slash = strrchr(gpu->cardDir, '/');
            if (slash) {
                *slash = '\0';
            }
            const char *base = strrchr(gpu->cardDir, '/');
            snprintf(gpu->cardName, sizeof(gpu->cardName), "%s", base ? base + 1 : "card?");
            snprintf(path, sizeof(path), "%s/driver", gpu->devDir);
            readLinkName(path, gpu->driver, sizeof(gpu->driver), "unknown");
            break;
        }
    }
    globfree(&g);
}
void gpuRead(GpuInfo *gpu) {
    gpu->hasFreq = false;
    if (!gpu->found) {
        return;
    }

    char current[300], actual[300], min[300], max[300];
    snprintf(current, sizeof(current), "%s/tile0/gt0/freq0/cur_freq", gpu->devDir);
    if (readText(current, gpu->cur, sizeof(gpu->cur))) {
        /* for xe drivers */
        snprintf(actual, sizeof(actual), "%s/tile0/gt0/freq0/act_freq", gpu->devDir);
        snprintf(min, sizeof(min), "%s/tile0/gt0/freq0/min_freq", gpu->devDir);
        snprintf(max, sizeof(max), "%s/tile0/gt0/freq0/max_freq", gpu->devDir);
    } else {
        /* i915 drivers */
        snprintf(current, sizeof(current), "%s/gt_cur_freq_mhz", gpu->cardDir);
        if (!readText(current, gpu->cur, sizeof(gpu->cur))) {
            return;
        }
        snprintf(actual, sizeof(actual), "%s/gt_act_freq_mhz", gpu->cardDir);
        snprintf(min, sizeof(min), "%s/gt_min_freq_mhz", gpu->cardDir);
        snprintf(max, sizeof(max), "%s/gt_max_freq_mhz", gpu->cardDir);
    }

    readTextOr(actual, gpu->act, sizeof(gpu->act), "?");
    readTextOr(min, gpu->min, sizeof(gpu->min), "?");
    readTextOr(max, gpu->max, sizeof(gpu->max), "?");
    gpu->hasFreq = true;
}
