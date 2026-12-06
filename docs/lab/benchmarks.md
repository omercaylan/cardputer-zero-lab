# Benchmarks

## Storage

64 GB microSD (58.3 GiB exposed), reported name MSSD0, SD High Speed, 50 MHz, 4-bit, 3.3 V. Theoretical bus limit 25 MB/s. Read-only fio 3.39 tests, synchronous QD1.

| Metric | Sequential 1 MiB | Random 4 KiB |
|---|---:|---:|
| Throughput | 22.5 MiB/s (23.6 MB/s) | 10.3 MiB/s (10.8 MB/s) |
| IOPS | 22 | 2643 |
| Mean completion latency | 44.401 ms | 370.90 µs |
| P99 completion latency | 49.021 ms | 453 µs |
| Duration | 11.373 s | 20.001 s |

Sequential throughput is ~94.4% of the theoretical interface limit. No evidence that replacing the card is the highest priority. Raw first-1-GiB read test does not characterize filesystem or write performance.

```sh
sudo fio --name=sd-seq-read --filename=/dev/mmcblk0 --readonly --rw=read --bs=1M --direct=1 --ioengine=psync --size=256M --numjobs=1 --group_reporting
sudo fio --name=sd-rand-read --filename=/dev/mmcblk0 --readonly --rw=randread --bs=4k --direct=1 --ioengine=psync --size=1G --runtime=20 --time_based --numjobs=1 --group_reporting
```
Verify device path. Never remove `--readonly` or change to a write workload on a live system disk.

## Memory snapshot

MemTotal 457460 KiB, MemAvailable 267584 KiB, AnonPages 63396 KiB, Slab 47120 KiB (20920 reclaimable, 26200 unreclaimable), CMA 65536 KiB, CMA free 59420 KiB. PSS: APPLaunch 21194 KiB, WirePlumber 17047 KiB, NM 10523 KiB, PipeWire Pulse 7583 KiB, PipeWire 7071 KiB, meshzerod 1024 KiB. Second PipeWire process uses filter-chain.conf, ~1 MiB PSS. File-backed memory may be reclaimable. No convincing memory leak observed in this snapshot. No blanket cache dropping recommended.

## Display

Framebuffer `panel-mipi-dbid`, 320x170 RGB565, SPI MIPI DBI. Device Tree `spi-max-frequency=60000000`. Full frame 108800 bytes, theoretical transfer 14.51 ms at 60 MHz, ~68.9 frames/s ignoring overhead. Actual bus clock, panel refresh and achieved frame rate unmeasured. APPLaunch samples typically 4–6% of one CPU core with display active, ~1% locked. This is not a controlled FPS benchmark.

## Power

BQ27220 battery gauge; design capacity 1750 mAh. Wi-Fi power save on. CPUIdle driver `none`; `/sys/power/state` empty. This does not prove that architectural CPU idle is absent. `ondemand` governor 600–1000 MHz, sampling 100 ms, up_threshold 50, sampling_down_factor 50. Temporary performance mode reverted.

Observed screen-on/mixed 1574.2 mW and backlight-off 1535.9 mW. **Invalid as controlled A/B comparison**: auto-lock after 10 s and manual unlocks during measurement. Difference 38.3 mW must not be interpreted as backlight power. Instantaneous voltage/current and gauge average power disagree; validate gauge scaling and longer-term charge change against an external meter if possible. No measured battery lifetime improvement yet.

## Repeatable release protocol

Record OS/kernel, package versions, governor, temperature, battery state, brightness, radios, SD card and workload. Use at least five comparable cold boots; report median and range, kernel/userspace separately, and physical power-on-to-interactive UI separately. Use `systemd-analyze`, `systemd-analyze critical-chain`, `systemd-analyze blame`, and monotonic journal timestamps. Do not sum parallel service times. For launcher compare idle CPU/PSS, input-to-frame latency, frame time percentiles, app launch latency and power draw. For battery compare repeated controlled intervals with charging disconnected and fixed workload/brightness. Retest audio playback/recording, H.264 playback, GPU graphics, USB, Wi-Fi/hotspot, Bluetooth, GNSS and LoRa before accepting a tuning change.
