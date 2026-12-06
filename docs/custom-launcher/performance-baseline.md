# Original launcher performance baseline

Measured on 2026-12-05 using Ubuntu 22.04.5 under WSL2 x86_64, WSLg X11,
SDL2 2.0.20, Python 3.10.12 and SCons 4.11.1. APPLaunch was built with
`linux_x86_sdl2_config_defaults.mk` at
`d59f15918c473bc61de13b4960d69ce0e7514899` using an existing SCons cache.

| Run | First SDL present (ms) | RSS (MiB) | PSS (MiB) | Idle CPU (% of one core) | Navigation CPU (% of one core) | Navigation presents | Median present gap (ms) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 1052.94 | 155.10 | 134.70 | 2.00 | 6.24 | 88 | 35.01 |
| 2 | 299.76 | 156.93 | 136.90 | 2.25 | 6.49 | 89 | 35.20 |
| 3 | 295.79 | 154.70 | 134.66 | 2.12 | 6.45 | 86 | 35.19 |

The first run took longer. OS and graphics caches were left intact between
runs. Three samples establish a local comparison point. Keep individual runs
and compare matching host, profile, SDL driver, state and workload.

![Original SDL carousel, native 320 × 170](original-carousel.png)

## Reproduction

```bash
scripts/custom-launcher/build-simulator.sh
SDL_VIDEODRIVER=x11 scripts/custom-launcher/benchmark-launcher.sh /tmp/zero-baseline
```

Use a new output directory for each comparison. The script runs three timed
samples and a separate screenshot run. Each process starts with a fresh
`XDG_CONFIG_HOME`. A temporary SDL probe records monotonic timestamps after
`SDL_RenderPresent`. Start timing immediately before spawning the process.
After the first present, allow two seconds to settle. Measure Linux process
CPU ticks over four seconds idle and four seconds alternating left/right
navigation (eight planned key presses at 500 ms intervals). Take RSS and PSS
from `/proc/PID/smaps_rollup` at the end of the idle window. The probe takes
one 320 × 170 screenshot on a separate run to keep readback outside timed
samples. Results and simulator logs are written to the output directory.

First present measures process start to SDL presentation. It does not identify
the first interactive frame, compositor display time or hardware boot time.
Present intervals include UI idle gaps and SDL/compositor scheduling. They
are not isolated frame-render times or input-to-display latency. The probe
adds timestamp logging and checks for the navigation start marker. Use the same
probe across comparisons. CPU and memory figures are for the launcher process
and its threads. WSLg, the compositor and the Windows host contribute separately.

## Historical device references

The engineering notes supplied with this plan report approximately 20.7 MiB
PSS, 4–6% of one core with the screen on, and 0–1.5% with it off. Those
measurements used different conditions and are retained as historical reference.
Device-side frame timing, screen-off usage and input latency remain unmeasured
by this benchmark.
