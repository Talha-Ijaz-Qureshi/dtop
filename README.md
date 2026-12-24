# dtop

`dtop` is a lightweight Linux terminal monitor that reports Intel RAPL power wattages, battery draw, Intel LPMD status, CPU/GPU frequency and utilisation.

I developed this monitor as an all-in-one monitor for CPU/GPU resource, wattage, utilisation and platform monitoring since no other monitoring tool does this, it quickly got annoying to keep track of the processor behaviour while configuring `intel-lpmd` for my laptop, my custom hardware profile for it is available [in this repo](https://github.com/Talha-Ijaz-Qureshi/yoga-15ill9-power-optimisations) (still fine-tuning it). 

Unintentionally it serves well for running alongside [`drapl`](https://github.com/Talha-Ijaz-Qureshi/dynamic-rapl) whilst remaining light on CPU cycles.

## Features

- Reads `/dev/cpu/0/msr` directly and reports Package, CPU and GPU wattages independently. Reports real-time, average and peaks.
- Battery discharge/charge wattages, along with an estimate power consumption of the system excluding the processor package.
- iGPU frequency reporting for both xe and i915 drivers.
- CPU per-core utilisation and frequencies, EPP and platform profile in real-time.
- Keeps track of `intel-lpmd` status on whether workload is confined to the efficient cores or not.
- It has no runtime dependencies, and needs only built-in system libraries.

## Build & Installation

To build and install from source

```bash
git clone https://github.com/Talha-Ijaz-Qureshi/dtop
make
sudo make install
sudo dtop
```
To uninstall
```bash
sudo make uninstall
```

## Usage

```bash
sudo dtop # by default the tui refreshes every second
sudo dtop -i <seconds> # configurable tui refresh
sudo dtop --once # prints the readings once
```

## Limitations

This monitor was primarily coded around Intel Lunar Lake (Ultra 7 258V), so its focused for Intel's hybrid CPUs, although there is some crude fallback support for older Intel CPUs and the i915 driver, it is untested in this first release.

`dtop` is only tested on Yoga Slim 7i 15ILL9 Ultra 7 258V so far.

## To do

- Print configured PL1/2 values
- Make it not ugly as shit
- No idea, hunt for bugs

## Open to contribution

Your contributions are very welcomed, whether its opening an issue or a PR. Feel free to do so!


## License

Licensed under the GNU General Public License v3.0. see [LICENSE](LICENSE) for details.

Copyright (c) 2026 - Dynamic Top  | dtop by Talha "tal" Ijaz
