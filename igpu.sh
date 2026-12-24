#!/usr/bin/env bash

<<<<<<< HEAD
=======
# Dynamic Top | dtop
# Copyright (c) 2026 - Talha "tal" Ijaz
# Licensed under the GNU General Public License v3.0. See LICENSE file in the project root.
# https://github.com/Talha-Ijaz-Qureshi/dtop

>>>>>>> 9513050 (behold, ocd and adhd)
# Print the iGPU's wattages
# Install msr-tools from ur package manager
# chmod +x igpu.sh && ./igpu.sh

set -euo pipefail

if ! lsmod | grep -q '^msr '; then
    sudo modprobe msr
fi

unit_raw=$(sudo rdmsr -d 0x606)
energy_unit_bits=$(( (unit_raw >> 8) & 0x1f ))
prev_raw=$(sudo rdmsr -d 0x641)
prev=$(( prev_raw & 0xffffffff ))
prev_ts=$(date +%s.%N)

while true; do
    sleep 1

    cur_raw=$(sudo rdmsr -d 0x641)
    cur=$(( cur_raw & 0xffffffff ))
    cur_ts=$(date +%s.%N)
    delta=$(( (cur - prev) & 0xffffffff ))

    awk -v d="$delta" -v eu="$energy_unit_bits" -v t0="$prev_ts" -v t1="$cur_ts" 'BEGIN {
        dt = t1 - t0;
        if (dt <= 0) dt = 1;
        energy_j = d / (2 ^ eu);
        power_w = energy_j / dt;
        printf "GPU RAPL: %.3f W\n", power_w;
    }'

    prev=$cur
    prev_ts=$cur_ts
done
