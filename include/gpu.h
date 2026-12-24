/*
 * Dynamic Top | dtop
 * Copyright (c) 2026 - Talha "tal" Ijaz
 * Licensed under the GNU General Public License v3.0. See LICENSE file in the project root.
 * https://github.com/Talha-Ijaz-Qureshi/dtop
 */

#ifndef DTOP_GPU_H
#define DTOP_GPU_H

#include <stdbool.h>

typedef struct {
    bool found;
    char cardName[32];
    char cardDir[256];
    char devDir[256];
    char driver[64];
    bool hasFreq;
    char cur[16];
    char act[16];
    char min[16];
    char max[16];
} GpuInfo;

void gpuInit(GpuInfo *gpu);
void gpuRead(GpuInfo *gpu);

#endif
