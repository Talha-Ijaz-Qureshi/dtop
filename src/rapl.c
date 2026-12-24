/*
 * Dynamic Top | dtop
 * Copyright (c) 2026 - Talha "tal" Ijaz
 * Licensed under the GNU General Public License v3.0. See LICENSE file in the project root.
 * https://github.com/Talha-Ijaz-Qureshi/dtop
 */

#define _POSIX_C_SOURCE 200809L

#include "rapl.h"
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>


void raplClose(RaplState *state) {
    if (state->fd >= 0) {
        close(state->fd);
        state->fd = -1;
    }
}

static int openMsr(void) {
    int fd = open("/dev/cpu/0/msr", O_RDONLY);
    if (fd < 0 && (errno == ENOENT || errno == ENODEV)) {
        if (system("modprobe msr 2>/dev/null") == 0) {
            fd = open("/dev/cpu/0/msr", O_RDONLY);
        }
    }
    if (fd < 0) {
        fprintf(stderr, "Escalated privilages required to read msr %s\n", strerror(errno));
    }
    return fd;
}

static bool readMsr(int fd, uint32_t reg, uint64_t *out) {
    return pread(fd, out ,sizeof(*out), (off_t)reg) == (ssize_t)sizeof(*out);
}

bool raplInit(RaplState *state) {
    memset(state, 0, sizeof(*state));
    state->fd = openMsr();
    if (state->fd < 0)
        return false;

    uint64_t raw = 0;
    if (!readMsr(state->fd, MSR_RAPL_POWER_UNIT, &raw)) {
        fprintf(stderr, "Failed to read MSR_RAPL_POWER_UNIT (0x%x).\n", MSR_RAPL_POWER_UNIT);
        raplClose(state);
        return false;
    }

    state->unit_bits = (int)((raw >> 8) & 0x1FU);
    state->scale = 1.0 / (double)(1ULL << state->unit_bits);

    static const struct { const char *name; uint32_t reg; } probes[RAPL_MAX_DOMAINS] = {
        { "GPU", MSR_PP1_ENERGY_STATUS },
        { "Pkg", MSR_PKG_ENERGY_STATUS },
        { "CPU", MSR_PP0_ENERGY_STATUS },
    };

    for (int i = 0; i < RAPL_MAX_DOMAINS; i++) {
        if (readMsr(state->fd, probes[i].reg, &raw)) {
            state->domains[state->count++] = (RaplDomain){
                .name = probes[i].name,
                .reg = probes[i].reg,
                .prev_raw = (uint32_t)raw,
            };
        }
    }

    if (state->count == 0) {
        fprintf(stderr, "No RAPL energy MSRs found.\n");
        raplClose(state);
        return false;
    }
    return true;
}

void raplRead(RaplState *state, double dt) {
    for (int i = 0; i < state->count; i++) {
        RaplDomain *d = &state->domains[i];
        uint64_t raw = 0;
        if (!readMsr(state->fd, d->reg, &raw))
            continue;

        uint32_t cur = (uint32_t)raw;
        uint32_t delta = cur - d->prev_raw;
        double w = ((double)delta * state->scale) / dt;

        d->prev_raw = cur;
        d->watts = w;
        d->sum += w;
        d->samples++;
        if (w > d->peak)
            d->peak = w;
    }
}

double raplDomainAvg(const RaplDomain *domain) {
    return domain->samples ? (domain->sum / (double)domain->samples) : 0.0;
}
