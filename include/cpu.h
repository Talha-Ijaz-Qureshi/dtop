/*
 * Dynamic Top | dtop
 * Copyright (c) 2026 - Talha "tal" Ijaz
 * Licensed under the GNU General Public License v3.0. See LICENSE file in the project root.
 * https://github.com/Talha-Ijaz-Qureshi/dtop
 */

#ifndef DTOP_CPU_H
#define DTOP_CPU_H

#include <stdbool.h>

typedef struct {
    unsigned long long idle;
    unsigned long long total;
} CpuStat;

typedef struct {
    int    id;
    bool   isLpe;
    int    mhz;
    double util;
} CpuCore;

typedef struct {
    char    model[128];
    int     count;
    CpuCore cores[32];
    CpuStat prevTotal;
    CpuStat prevCore[32];
    double  totalUtil;
    char    epp[32];
    char    profile[32];
    char    cpuset[64];
    char    workload[32];
} CpuState;

void cpuInit(CpuState *cpu);
void cpuRead(CpuState *cpu);

#endif
