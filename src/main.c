/*
 * Dynamic Top | dtop
 * Copyright (c) 2026 - Talha "tal" Ijaz
 * Licensed under the GNU General Public License v3.0. See LICENSE file in the project root.
 * https://github.com/Talha-Ijaz-Qureshi/dtop
 */

#define _POSIX_C_SOURCE 200809L

#include "battery.h"
#include "cpu.h"
#include "gpu.h"
#include "rapl.h"
#include "ui.h"
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static volatile sig_atomic_t g_running = 1;

static void handle_sig(int sig) {
    (void)sig;
    g_running = 0;
}

static double currentSeconds(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

static void sleepSeconds(double sec) {
    struct timespec ts;
    ts.tv_sec = (time_t)sec;
    ts.tv_nsec = (long)((sec - (double)ts.tv_sec) * 1e9);
    if (ts.tv_nsec >= 1000000000L) {
        ts.tv_sec++;
        ts.tv_nsec -= 1000000000L;
    }
    nanosleep(&ts, NULL);
}

static int parseArgs(int argc, char **argv, double *interval, bool *once) {
    *interval = 1.0;
    *once = false;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--once") == 0) {
            *once = true;
        } else if ((strcmp(argv[i], "-i") == 0 || strcmp(argv[i], "--interval") == 0) && i + 1 < argc) {
            char *end = NULL;
            double v = strtod(argv[++i], &end);
            if (end == argv[i] || *end != '\0' || !(v >= 0.1)) {
                fprintf(stderr, "Interval must be a number >= 0.1\n");
                return -1;
            }
            *interval = v;
        } else if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            printf("Usage: %s [-i seconds] [--once]\n", argv[0]);
            return 1;
        } else {
            fprintf(stderr, "Unknown option: %s (try --help)\n", argv[i]);
            return -1;
        }
    }
    return 0;
}

int main(int argc, char **argv) {
    double interval;
    bool once;
    int arg_rc = parseArgs(argc, argv, &interval, &once);
    if (arg_rc != 0) {
        return (arg_rc > 0) ? 0 : 1;
    }
    RaplState rapl;
    if (!raplInit(&rapl)) {
        return 1;
    }
    GpuInfo gpu;
    BatteryInfo bat;
    CpuState cpu;
    gpuInit(&gpu);
    batteryInit(&bat);
    cpuInit(&cpu);

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handle_sig;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    bool tui = !once;
    if (tui) {
        uiEnter();
    }

    double prevTime = currentSeconds();
    while (g_running) {
        sleepSeconds(interval);
        if (!g_running) {
            break;
        }
        double currentTime = currentSeconds();
        double dt = (currentTime - prevTime > 1e-6) ? (currentTime - prevTime) : interval;
        prevTime = currentTime;

        raplRead(&rapl, dt);
        gpuRead(&gpu);
        batteryRead(&bat);
        cpuRead(&cpu);
        renderer(&rapl, dt, &gpu, &bat, &cpu, tui);

        if (once){
            break;
        }
    }

    if (tui) {
        uiExit();
        printf("Program Terminated.\n");
    }

    raplClose(&rapl);
    return 0;
}
