# GNSS and LoRa integration

Hardware: Cardputer Zero Lite + CAP LoRa-1262 (SX1262 and ATGM336H/AT6668 GNSS). GNSS UART `/dev/ttyS0`, 115200 8N1, EXT 5V required. MeshZero 0.3.0 and meshtasticd 2.7.26 (reported build 54e0d8d).

## GNSS firmware upgrade

Observed firmware URANUS6 V6.3.2.0 → V6.3.8.0, confirmed via receiver TXT firmware response. Vendor guide: https://docs.m5stack.com/en/guide/common/at6668_internal_fw_upgrade

Firmware used: `AT6668-ATGM336H_6N74_V6380_20260525-2800.ubf`, recorded SHA256 `9220d0ef77ebbf5d1a7e16d9fb8cffe8c071d14326eb031f94da78a1993c1e42`. Do not redistribute firmware without permission; verify vendor compatibility and checksum before flashing.

Experimental Linux workflow: stop MeshZero to release UART, enable EXT 5V, bridge serial via socat TCP bound to loopback and SSH port forwarding, expose a local PTY to Wine COM7. Wine PTY modem-status ioctl compatibility workaround was used. GnssToolKit3 3.0.159, Tools > Update GNSS code. Initial transfers failed; disabling periodic NMEA before flashing preceded a successful transfer. Exact failure cause unproven. Do not treat this as a universal flashing procedure; prefer official instructions and uninterrupted power.

Recorded NMEA commands (shell single quoting prevents `$` expansion):
```sh
printf '$PCAS03,0,0,0,0,0,0,0,0,0,0,,,0,0*02\r\n' > /tmp/gnss-uart
# After successful upgrade, restore desired NMEA outputs:
printf '$PCAS03,1,1,1,1,1,1,1,0,0,0,,,0,0*03\r\n' > /tmp/gnss-uart
```
Use only with the verified serial bridge and compatible receiver. These commands do not constitute a complete flash/recovery guide.

## Meshtastic compatibility fix

Legacy CFG-NAVX (CASIC class 06, ID 07) returns NACK on tested AT6668. Patch probes chipset identity and skips legacy navigation configuration only when AT6668 is confirmed; keeps 1 Hz rate and RMC/GGA configuration, retains fallback for other receivers. ARM64 build and manual daemon run succeeded; log `AT6668 detected; keeping receiver navigation settings` without previous configuration error. Installed binary deployment and actual GNSS fix still need confirmation. Do not infer acquisition performance improvements from initialization success.

Recorded development branches (not independently fetched for this snapshot):
- https://github.com/omercaylan/meshtastic-firmware/tree/fix/at6668-casic-v6
- https://github.com/omercaylan/MeshZero/tree/fix/cardputer-zero-gnss-probe

## LoRa GPIO ownership conflict

Observed SX1262 initialization assertion related to GPIO22. NFC overlay `spi0-spidev2-gpio22-overlay` occupied that line. Runtime removal with `sudo dtoverlay -r spi0-spidev2-gpio22-overlay` followed by MeshZero restart allowed SX1262 initialization. This is an experiment, not a permanent solution; simultaneous NFC/LoRa ownership must be managed explicitly. End-to-end RF TX/RX and message delivery remain unverified. Respect local radio regulations.

## Open issues

Indoor zero satellites, antenna-open notification, outdoor C/N0 and TTFF, A-GNSS compatibility, persistent EXT 5V policy, reliable radio resource ownership, PKI/ACK delivery. Firmware upgrade does not establish improved GNSS sensitivity. A-GNSS cannot substitute for usable RF signal.
