/*
 * Dynamic Top | dtop
 * Copyright (c) 2026 - Talha "tal" Ijaz
 * Licensed under the GNU General Public License v3.0. See LICENSE file in the project root.
 * https://github.com/Talha-Ijaz-Qureshi/dtop
 */

#ifndef DTOP_UI_H
#define DTOP_UI_H

#include <stdbool.h>
#include "battery.h"
#include "cpu.h"
#include "gpu.h"
#include "rapl.h"

void uiEnter(void);
void uiExit(void);
void renderer(const RaplState *rapl, double dt, const GpuInfo *gpu, const BatteryInfo *bat, const CpuState *cpu, bool tui);

#endif
