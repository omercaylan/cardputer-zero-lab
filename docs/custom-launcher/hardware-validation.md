# Cardputer Zero Lite validation

## 2026-12-05 physical smoke test

Cross-built APPLaunch for AArch64 with the Linux cross profile and the upstream
v0.0.7 BSP. The staged binary matched its SHA-256 after transfer and resolved
its dynamic libraries on the device. It ran with `ZERO_HOME_LAYOUT=grid`
under the existing launcher account and resource directory. The native
framebuffer exposed 320 × 170 pixels, 16 bits per pixel and a 640-byte stride.
The captured framebuffer showed the new status bar, the selected page and
installed applications. The original user service was restarted after the test.

![Native RGB565 framebuffer capture](../../design/previews/device-grid.png)

The updated SDL2 preview showed long app labels confined to one line with an
ellipsis. The device framebuffer capture confirmed that behavior with real
catalog entries. Physical key actions and actual AppStore installation need
separate confirmation.

## Performance check

One device, six alternating launcher runs. The stock package was
`applaunch 0.6.111` and the candidate was a development ARM64 build.
Startup measures process spawn to the existing home-screen log message, sampled
every 10 ms. It does not measure power-button-to-interactive or LCD scanout.
CPU percent is share of one core over four seconds with the display on and
after a one-second settling interval. Memory is process RSS and PSS from
`/proc/PID/smaps_rollup`. Stop measures SIGTERM to process exit, with a five
second deadline. The original service was confirmed active after the benchmark.

| Build | Run | Home log (ms) | SIGTERM to exit (ms) | Idle CPU (% of one core) | RSS (KiB) | PSS (KiB) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Stock | 1 | 2330.5 | 644.8 | 5.50 | 28444 | 19167 |
| Stock | 2 | 2311.2 | 355.1 | 5.50 | 28452 | 19175 |
| Stock | 3 | 2329.5 | 322.3 | 5.74 | 28444 | 19167 |
| Grid | 1 | 2208.6 | 32.4 | 5.74 | 28520 | 19243 |
| Grid | 2 | 2272.5 | 32.2 | 5.24 | 28504 | 19227 |
| Grid | 3 | 2232.9 | 32.3 | 5.50 | 28484 | 19207 |

Median PSS increased by 60 KiB and median idle CPU was 5.50% in both.
Median startup to the home log was 96.6 ms faster in the grid build.
The stock package and the candidate can differ beyond their layout, so the
comparison does not isolate a causal layout improvement.

The most recent system boot was 19.144 s according to `systemd-analyze time`
(4.315 s kernel and 14.828 s userspace). After the benchmark the system reported
446 MiB visible RAM, 249 MiB available, no swap in use, and 47.8 °C at one sample.
Full operating-system shutdown time and active navigation latency were not
measured.

## Permanent deployment status

The maintainer traced the later reboot hang to the system splash loader's
fixed launcher executable path and reported a successful physical reboot
with the corrected deployment. See [BUG-001](bugfixes/BUG-001-boot-splash-handover.md)
for diagnosis, installation, rollback, and the separate handover timings.
