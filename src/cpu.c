/*
 * Dynamic Top | dtop
 * Copyright (c) 2026 - Talha "tal" Ijaz
 * Licensed under the GNU General Public License v3.0. See LICENSE file in the project root.
 * https://github.com/Talha-Ijaz-Qureshi/dtop
 */

#define _POSIX_C_SOURCE 200809L

#include "cpu.h"
#include "sysfs.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static void readCpuModel(char *out, size_t sz) {
    FILE *f = fopen("/proc/cpuinfo", "r");
    snprintf(out, sz, "N/A");
    if (!f) {
        return;
    }
    char line[256];
    while (fgets(line, sizeof(line), f)) {
        if (strncmp(line, "model name", 10) == 0) {
            char *colon = strchr(line, ':');
            if (colon) {
                colon++;
                while (*colon == ' ' || *colon == '\t')
                    colon++;
                colon[strcspn(colon, "\r\n")] = '\0';
                snprintf(out, sz, "%s", colon);
            }
            break;
        }
    }
    fclose(f);
}

static bool parseStatus(const char *line, CpuStat *out) {
    const char *p = strchr(line, ' ');
    if (!p) {
        return false;
    }
    unsigned long long v[8] = {0};
    int n = sscanf(p, "%llu %llu %llu %llu %llu %llu %llu %llu", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7]);
    if (n < 4) {
        return false;
    }
    out->idle = v[3] + v[4];
    out->total = 0;
    for (int i = 0; i < n; i++) {
        out->total += v[i];
    }
    return true;
}

static void readProcStatus(CpuStat *total, CpuStat *cores) {
    FILE *f = fopen("/proc/stat", "r");
    if (!f) {
        return;
    }
    char line[256];
    while (fgets(line, sizeof(line), f)) {
        if (strncmp(line, "cpu ", 4) == 0) {
            parseStatus(line, total);
        } else if (strncmp(line, "cpu", 3) == 0 && line[3] >= '0' && line[3] <= '9') {
            int cid = atoi(line + 3);
            if (cid >= 0 && cid < 32) {
                parseStatus(line, &cores[cid]);
            }
        }
    }
    fclose(f);
}

static double calcUtil(CpuStat prev, CpuStat cur) {
    if (cur.total <= prev.total) {
        return 0.0;
    }
    double dt = (double)(cur.total - prev.total);
    double di = (cur.idle >= prev.idle) ? (double)(cur.idle - prev.idle) : 0.0;
    double u = 100.0 * (dt - di) / dt;
    return (u < 0.0) ? 0.0 : (u > 100.0 ? 100.0 : u);
}

static const char *workloadLabel(const char *idx) {
    if (strcmp(idx, "0") == 0) return "0 (Idle)";
    if (strcmp(idx, "1") == 0) return "1 (Battery)";
    if (strcmp(idx, "2") == 0) return "2 (Sustained)";
    if (strcmp(idx, "3") == 0) return "3 (Bursty)";
    return idx;
}

static bool loadAtomRange(int *coreStart, int *coreStop) {
    char buf[128];
    if (!readText("/sys/devices/cpu_atom/cpus", buf, sizeof(buf))) return false;

    int val1 = 0, val2 = -1;
    if (sscanf(buf, "%d-%d", &val1, &val2) < 1) return false;
    *coreStart = val1;
    *coreStop  = val2;
    return true;
}

void cpuInit(CpuState *cpu) {
    memset(cpu, 0, sizeof(*cpu));
    readCpuModel(cpu->model, sizeof(cpu->model));

    long long maxKhz[32] = {0}, globalMax = 0;
    for (int cid = 0; cid < 32; cid++) {
        char path[128];
        snprintf(path, sizeof(path), "/sys/devices/system/cpu/cpu%d", cid);
        if (access(path, F_OK) != 0) {
            continue;
        }
        cpu->cores[cpu->count++].id = cid;
        snprintf(path, sizeof(path), "/sys/devices/system/cpu/cpu%d/cpufreq/cpuinfo_max_freq", cid);
        if (readInt(path, &maxKhz[cid]) && maxKhz[cid] > globalMax) {
            globalMax = maxKhz[cid];
        }
    }
    int atomStart = -1, atomStop = -1;
    bool hasAtom = loadAtomRange(&atomStart, &atomStop);

    for (int i = 0; i < cpu->count; i++) {
        int cid = cpu->cores[i].id;
        long long k = maxKhz[cpu->cores[i].id];
        cpu->cores[i].isLpe = hasAtom ? (cid >= atomStart && cid <= atomStop) : (globalMax > 0 && k > 0 && k < globalMax * 0.9);
    }

    readProcStatus(&cpu->prevTotal, cpu->prevCore);
}

void cpuRead(CpuState *cpu) {
    CpuStat currentTotal = {0}, currentCore[32] = {0};
    readProcStatus(&currentTotal, currentCore);

    cpu->totalUtil = calcUtil(cpu->prevTotal, currentTotal);
    cpu->prevTotal = currentTotal;

    for (int i = 0; i < cpu->count; i++) {
        int cid = cpu->cores[i].id;
        cpu->cores[i].util = calcUtil(cpu->prevCore[cid], currentCore[cid]);
        cpu->prevCore[cid] = currentCore[cid];

        char path[128];
        long long khz = 0;
        snprintf(path, sizeof(path), "/sys/devices/system/cpu/cpu%d/cpufreq/scaling_cur_freq", cid);
        cpu->cores[i].mhz = readInt(path, &khz) ? (int)(khz / 1000) : 0;
    }

    readTextOr("/sys/devices/system/cpu/cpu0/cpufreq/energy_performance_preference", cpu->epp, sizeof(cpu->epp), "?");
    readTextOr("/sys/firmware/acpi/platform_profile", cpu->profile, sizeof(cpu->profile), "?");

    if (!readText("/sys/fs/cgroup/user.slice/cpuset.cpus.effective", cpu->cpuset, sizeof(cpu->cpuset)) || cpu->cpuset[0] == '\0') {
        readTextOr("/sys/fs/cgroup/user.slice/cpuset.cpus", cpu->cpuset, sizeof(cpu->cpuset), "all");
    }
    char workload[16];
    if (readText("/sys/devices/pci0000:00/0000:00:04.0/workload_hint/workload_type_index", workload, sizeof(workload))) {
        snprintf(cpu->workload, sizeof(cpu->workload), "%s", workloadLabel(workload));
    } else {
        snprintf(cpu->workload, sizeof(cpu->workload), "n/a");
    }
}
