# Deferred engineering investigations

## NM-001 — duplicate Netplan generation at startup

Priority low; deferred intentionally rather than replacing a core system package for ~2–3 s estimated benefit. No patched binary installed.

Exact package source acquired using Raspberry Pi deb-src: network-manager 1.52.1-1+rpt4, netplan.io 1.1.2-7+rpt1. `src/core/settings/plugins/keyfile/nms-keyfile-plugin.c:811–834`, `reload_connections()` unconditionally calls `generate_netplan(NULL)` at line 822 when WITH_NETPLAN. `nms-keyfile-utils.c:405–418` uses `g_spawn_sync` to call `netplan generate`; child exit status not checked in shown implementation. Python `generate.py` calls generator, udev reload and systemd daemon-reload. Latest log: NM starts 12.482 s, reload requested 15.903 s, completed 17.611 s (reported 1705 ms), NM started 18.045 s. Wi-Fi association completed 19.405 s, DHCP lease 23.928 s. Systemd generator symlink and stamp present; stamp alone does not establish configuration freshness. `_netplan_split_connections()` early returns for empty generated profiles but otherwise deletes YAML files and rebuilds them; preserve semantics pending separate investigation.

Future solution: distinguish initial startup from explicit runtime reload, prove generated output freshness and safe fallback across YAML locations, errors, service restart, and netplan try. Regression tests for new/changed/deleted YAML, duplicate profiles, native profiles, hotspot, Wi-Fi and Ethernet. Source code review and isolated benchmark before any deployment.

## Other backlog

- Kernel initcall profiling: ~5 s kernel/initramfs; gaps at 0.068–1.191 s, 1.201–2.010 s and 3.241–4.337 s are not proven individual function durations.
- GPU memory 32 MiB multimedia regression, actual SPI clock and FPS; keep codec, ISP, GPU, HDMI, sound and USB.
- CPUIdle driver absence, controlled power benchmarks, battery gauge consistency, event-driven screen-off power management.
- GNSS outdoor baseline and A-GNSS; LoRa end-to-end messaging and peripheral ownership.
- Reassess earlier disabled desktop/remote-printing/network services against feature preservation requirement.
- Final clean baseline after codec restoration and reboot; publish only sanitized logs.
