/*
 * Dynamic Top | dtop
 * Copyright (c) 2026 - Talha "tal" Ijaz
 * Licensed under the GNU General Public License v3.0. See LICENSE file in the project root.
 * https://github.com/Talha-Ijaz-Qureshi/dtop
 */

#ifndef DTOP_RAPL_H
#define DTOP_RAPL_H


#define MSR_RAPL_POWER_UNIT   0x606U
#define MSR_PKG_ENERGY_STATUS 0x611U
#define MSR_PP0_ENERGY_STATUS 0x639U
#define MSR_PP1_ENERGY_STATUS 0x641U
#define RAPL_MAX_DOMAINS 3

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    const char   *name;
    uint32_t      reg;
    uint32_t      prev_raw;
    double        watts;
    double        peak;
    double        sum;
    unsigned long samples;
} RaplDomain;

typedef struct {
    int        fd;
    int        unit_bits;
    double     scale;
    int        count;
    RaplDomain domains[RAPL_MAX_DOMAINS];
} RaplState;

bool raplInit(RaplState *state);
void raplRead(RaplState *state, double dt);
double raplDomainAvg(const RaplDomain *domain);
void raplClose(RaplState *state);

#endif
