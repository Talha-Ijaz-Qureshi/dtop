/*
 * Dynamic Top | dtop
 * Copyright (c) 2026 - Talha "tal" Ijaz
 * Licensed under the GNU General Public License v3.0. See LICENSE file in the project root.
 * https://github.com/Talha-Ijaz-Qureshi/dtop
 */

#include "ui.h"
#include "sysfs.h"
#include <stdio.h>
#include <string.h>

#define RST     "\033[0m"
#define BOLD    "\033[1m"
#define DIM     "\033[2m"
#define CYAN    "\033[36m"
#define GREEN   "\033[32m"
#define YELLOW  "\033[33m"
#define RED     "\033[31m"
#define MAGENTA "\033[35m"

static const char *wattsColor(double w) {
    return (w < 2.0) ? GREEN : (w < 6.0 ? YELLOW : RED);
}

static const char *utilColor(double u) {
    return (u < 30.0) ? GREEN : (u < 75.0 ? YELLOW : RED);
}

static void printLine(const char *eol) {
    fputs(DIM "──────────────────────────────────────────────────────────────────────" RST, stdout);
    fputs(eol, stdout);
}

static void printPower(const RaplState *rapl, const BatteryInfo *bat, const char *eol) {
    long long pl1Uw = 0, pl2Uw = 0;
    readInt("/sys/class/powercap/intel-rapl-mmio/intel-rapl-mmio:0/constraint_0_power_limit_uw", &pl1Uw);
    readInt("/sys/class/powercap/intel-rapl-mmio/intel-rapl-mmio:0/constraint_1_power_limit_uw", &pl2Uw);
    printf(BOLD "POWER (RAPL MSR)" RST "  " DIM "PL1 %.1f W | PL2 %.1f W" RST "%s",
            pl1Uw / 1e6, pl2Uw / 1e6, eol);    double pkg = -1.0;

    for (int i = 0; i < rapl->count; i++) {
        const RaplDomain *d = &rapl->domains[i];
        if (d->reg == MSR_PKG_ENERGY_STATUS) {
            pkg = d->watts;
        }
        printf("  %-9s: %s%6.2f W%s  " DIM "Average" RST " %5.2fW  " DIM "Peak" RST " %5.2fW%s", d->name, wattsColor(d->watts), d->watts, RST, raplDomainAvg(d), d->peak, eol);
    }

    if (bat->found) {
        printf("  %-9s: %s%6.2f W%s  " DIM "%s, %s%%" RST, "Battery", wattsColor(bat->watts), bat->watts, RST, bat->status, bat->cap);
        fputs(eol, stdout);
        if (pkg >= 0.0 && strcmp(bat->status, "Discharging") == 0) {
            double nonSoC = bat->watts - pkg;
            if (nonSoC < 0.0) nonSoC = 0.0;
            printf("  %-9s: %s%6.2f W%s  " DIM "(Battery - Pkg)" RST, "Non-SoC", wattsColor(nonSoC), nonSoC, RST);
            fputs(eol, stdout);
        }
    }
}


static void printGpu(const GpuInfo *gpu, const char *eol) {
    printf(BOLD "iGPU" RST "  " DIM "driver:" RST " " MAGENTA "%s" RST "  " DIM "card:" RST " %s%s",
           gpu->found ? gpu->driver : "none",
           gpu->found ? gpu->cardName : "n/a", eol);
    if (gpu->hasFreq)
        printf("  Freq     : Requested " BOLD "%s" RST " MHz | Actual " BOLD "%s" RST " MHz  "
               DIM "[%s-%s MHz]" RST "%s",
               gpu->cur, gpu->act, gpu->min, gpu->max, eol);
    else
        printf("  Freq     : " DIM "unavailable" RST "%s", eol);
}

static void printCoreCell(const CpuCore *c) {
    printf("cpu%-2d [%s%s%s] %s%5.1f%%%s  %4d MHz", c->id, c->isLpe ? GREEN : YELLOW, c->isLpe ? "E-core" : "P-core", RST, utilColor(c->util), c->util, RST, c->mhz);
}

static void printCpu(const CpuState *cpu, const char *eol) {
    printf(BOLD "CPU" RST "   " DIM "%s" RST "%s", cpu->model, eol);
    printf("  Total    : %s%5.1f%%%s   " DIM "EPP:" RST " %s   " DIM "Platform Profile:" RST " %s%s", utilColor(cpu->totalUtil), cpu->totalUtil, RST, cpu->epp, cpu->profile, eol);
    printf("  LPMD     : " DIM "cpuset:" RST " " BOLD "%s" RST "   " DIM "Workload:" RST " %s%s", cpu->cpuset, cpu->workload, eol);
    fputs(eol, stdout);

    int rows = (cpu->count + 1) / 2;
    for (int r = 0; r < rows; r++) {
        fputs("  ", stdout);
        printCoreCell(&cpu->cores[r]);
        if (r + rows < cpu->count) {
            fputs("    ", stdout);
            printCoreCell(&cpu->cores[r + rows]);
        }
        fputs(eol, stdout);
    }
}

void uiEnter(void) {
    fputs("\033[?1049h\033[?25l", stdout);
    fflush(stdout);
}

void uiExit(void) {
    fputs("\033[?25h\033[?1049l", stdout);
    fflush(stdout);
}

void renderer(const RaplState *rapl, double dt, const GpuInfo *gpu, const BatteryInfo *bat, const CpuState *cpu, bool tui) {
    const char *eol = tui ? "\033[K\n" : "\n";
    if (tui) {
        fputs("\033[H", stdout);
    }
    printf(RST DIM);
    printLine(eol);
    printPower(rapl, bat, eol);
    printLine(eol);
    printGpu(gpu, eol);
    printLine(eol);
    printCpu(cpu, eol);
    printLine(eol);
    printf(RST DIM BOLD CYAN "dtop\n");
    if (tui) {
        fputs("\033[J", stdout);
    }
    fflush(stdout);
}
