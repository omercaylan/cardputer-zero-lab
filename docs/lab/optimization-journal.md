# Optimization journal

Target: Cardputer Zero Lite, Raspberry Pi Compute Module 0, 4x Cortex-A53, 512 MiB physical RAM, Raspberry Pi OS Trixie ARM64, kernel 6.18.39+rpt-rpi-v8. Tests conducted November 30–December 4, 2026. Commands below document experiments, not a universal installation script. Back up the system and ensure local recovery before changing boot/network settings.

## 1. Boot history

| Stage | Kernel + userspace | Notes |
|---|---:|---|
| Original | 53.603 s | 5.248 + 48.355 s |
| Desktop/service changes | 47.814 s | LightDM, CUPS, WayVNC disabled in earlier experiments |
| Cloud-init disabled | 42.298 s | 5.077 + 37.220 s |
| Repeat baseline | 42.372 s | NM 21.173 s |
| Native NetworkManager keyfiles | 28.438 s | NM 6.914 s |
| Wait-online change | 24.158 s | NM 7.002 s |
| Pure ZRAM | 19.931 s | NM 5.596 s |
| GPU memory 64 MiB | 19.908 s | ARM memory 448 MiB |
| GPU memory 32 MiB | 19.681 s | ARM memory 480 MiB |
| Camera overlay removed | 19.804 s | 5.061 + 14.743 s |

Single observed runs; changes overlap and timings fluctuate. Do not attribute every delta exclusively to one modification. Final multimedia-restored boot measurement pending.

## 2. Desktop and background services

Earlier experiments disabled LightDM, CUPS and WayVNC, and selected `multi-user.target`. The device's native APPLaunch user service still works without a desktop session. These are configuration changes, not removal of packages; remote desktop and printing availability can be affected. Reassess them against the general-purpose handheld objective before recommending a public preset.

Recovery examples (only for services previously enabled): `sudo systemctl enable lightdm.service`, `sudo systemctl set-default graphical.target`, enable CUPS/WayVNC using the actual installed unit names. Verify original enablement first.

## 3. Cloud-init

Created `/etc/cloud/cloud-init.disabled` on an already provisioned device. Existing networking was retained. Backup recorded at `/root/network-backup`. Rollback: remove the marker and reboot if cloud-init provisioning is needed. This is not appropriate for an unprovisioned image or a deployment relying on cloud-init.

## 4. NetworkManager native profiles

Raspberry Pi OS packages: network-manager 1.52.1-1+rpt4, netplan.io 1.1.2-7+rpt1. Four synchronous systemd reloads were seen in the original NM startup, totaling ~13.1 s. Migrated existing generated Wi-Fi/Ethernet profiles to native keyfiles using `nmcli connection clone <old-profile> <new-profile>`, then deleted old profiles after verifying replacements. Backup of `/etc/netplan` and `/etc/NetworkManager` at `/root/network-backup-dec03/`. `/etc/netplan` became empty; vendor renderer configuration remained in `/usr/lib/netplan`. SSH and Wi-Fi were verified after reboot in two networks. One reload remains; see backlog.

This migration changes the source of truth for these profiles. Never delete original profiles until replacements are verified; preserve secrets and file permissions. Rollback by restoring backed-up configurations from a local console, regenerating Netplan if needed, and rebooting. Do not publish profile contents.

## 5. Network-online dependency

Disabled `NetworkManager-wait-online.service` and masked `rpc-statd-notify.service` after checking reverse dependencies, mounts and fstab. No NFS mounts were present at test time. This can affect future NFS or other services requiring network readiness; not a universal preset.

Rollback:
```sh
sudo systemctl unmask rpc-statd-notify.service
sudo systemctl enable NetworkManager-wait-online.service
```

## 6. ZRAM without disk writeback

Original automatic configuration used a loop-backed `/var/swap` file as ZRAM writeback. The resize service took ~2.9 s. Configured pure ZRAM in `/etc/rpi/swap.conf.d/90-mesh-performance.conf`:
```ini
[Main]
Mechanism=zram
[Zram]
FixedSizeMiB=352
```
Verified after reboot: ZRAM ~352 MiB, zstd, no backing device, no loop device. Rollback: remove this drop-in and reboot. Pure ZRAM eliminates disk writeback capacity; test memory pressure and OOM behavior under multimedia workloads. Do not delete the old swap file without checking ownership and usage.

## 7. GPU firmware memory reservation

Changed `gpu_mem` in `/boot/firmware/config.txt` from 128 to 64 to 32. Firmware ARM/GPU split changed from 384/128 to 480/32 MiB, and Linux MemTotal rose from ~352 to ~446 MiB. CMA remained 64 MiB; CMA and GPU firmware memory are distinct. Backups: `.bak-gpu128`, `.bak-gpu64` (config.txt suffixes). Restore the relevant value and reboot if multimedia regression is found. Do not overwrite unrelated later config changes with a whole-file backup. GPU memory 16 MiB has not been tested. Hardware video decoding and OpenGL regression tests are mandatory before recommending 32 MiB broadly.

## 8. Camera and multimedia

Commented `dtoverlay=imx219` in `/boot/firmware/config.txt` because no camera was attached. After reboot imx219/unicam absent. Restore overlay if a camera is added. No IMU/magnetometer removal verified.

Temporarily unloaded `bcm2835_codec`, `bcm2835_v4l2`, `bcm2835_isp`. This was rejected as incompatible with the general-purpose handheld objective. All three were loaded again using `sudo modprobe <module>`; lsmod confirmed them. If `/etc/modprobe.d/90-mesh-lite.conf` exists, check whether it contains the experimental blacklist and remove that blacklist before reboot. Persistent restoration after reboot needs verification. No confirmed functional video playback benchmark yet.

## 9. CPU governor

Temporary `performance` test via `/sys/devices/system/cpu/cpufreq/policy0/scaling_governor`; restored `ondemand`. 1 GHz observed, 45.1–48.3 C, throttled=0x0. No overclock or permanent governor change. No quantified responsiveness gain. Power management remains a separate investigation.

## Evidence status

Results are transcribed from terminal outputs and prior engineering session notes. Some early commands and measurements were reconstructed from the project history rather than a complete raw log. Treat them as a lab journal; rerun final validation before publishing a release.
