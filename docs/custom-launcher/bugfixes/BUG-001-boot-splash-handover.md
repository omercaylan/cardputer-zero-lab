# BUG-001 · Boot splash handover failure

**Device:** Cardputer Zero Lite. **Status:** Resolved on the tested device image.
The incident and successful physical reboot check were reported by the project
maintainer on 2026-12-05.

## Symptom and cause

The launcher worked after a manual service restart. After a reboot, SSH worked
and the launcher process was running, but the LCD stayed on the boot logo.
The affected setup redirected `APPLaunch.service` to an executable under
`~/.local/bin`.

The device's `fb_load.service` runs `/usr/sbin/fb_load --keep-open`. The shipped
loader uses executable paths to detect the next process in the display handover.
Inspection showed a `/proc/%ld/exe` lookup and the stock
`/usr/share/APPLaunch/bin/M5CardputerZero-APPLaunch` path. Running the grid from
that path restored the handover after reboot. The fix is deployment compatibility
with the system's splash loader and requires no launcher source patch.

## Install while preserving the original

1. Build the [ARM64 target](../build-guide.md#linux-x86_64-to-arm64). Copy its
   `M5CardputerZero-APPLaunch` binary to the device as
   `~/zero-grid-launcher.arm64`. Keep your SSH session available.
2. Start from the stock system binary on the first install. If the stock path
   already contains a custom binary and you have no original backup, recover
   the stock binary before creating the backup. The commands below preserve
   an existing backup.
3. Run this block on the device using the account that owns
   `APPLaunch.service`.

```bash
(
  set -e
  candidate="$HOME/zero-grid-launcher.arm64"
  launcher=/usr/share/APPLaunch/bin/M5CardputerZero-APPLaunch
  dropin="$HOME/.config/systemd/user/APPLaunch.service.d"

  test "$(uname -m)" = aarch64
  file "$candidate" | grep -Eq 'ARM aarch64|ARM64|AArch64'
  sudo cp -an -- "$launcher" "$launcher.original"
  sudo test -s "$launcher.original"

  systemctl --user stop APPLaunch.service
  trap 'systemctl --user start APPLaunch.service' EXIT
  sudo install -m755 -- "$candidate" "$launcher"
  mkdir -p -- "$dropin"
  printf '[Service]\nEnvironment=ZERO_HOME_LAYOUT=grid\n' > "$dropin/90-zero-grid.conf"
  systemctl --user daemon-reload
)
systemctl --user show APPLaunch.service -p ActiveState -p ExecStart
```

Confirm that the service starts from the stock path and the grid appears.
Reboot from the device or with `sudo reboot`, then confirm the boot logo hands
over to the grid. If the LCD remains on the logo, reconnect via SSH and read:

```bash
sudo journalctl -b -u fb_load.service -o short-monotonic --no-pager
journalctl --user -b -u APPLaunch.service --no-pager
```

## Recover from the old override-only method

Use these commands only if the stock executable was never replaced. If you
installed the grid at the stock path, use the
[backup-based rollback](../../../README.md#return-to-the-original-launcher).

```bash
rm -f -- "$HOME/.config/systemd/user/APPLaunch.service.d/90-zero-grid.conf"
systemctl --user daemon-reload
systemctl --user restart APPLaunch.service
systemctl --user status APPLaunch.service --no-pager
```

## Reported reboot results

Times are seconds since boot from the device's monotonic journal.

| Event | Override to a different executable path | Stock executable path |
| --- | ---: | ---: |
| Splash loader started | 8.37 s | 9.23 s |
| LCD ready | 10.50 s | 11.16 s |
| Boot logo shown | 10.82 s | 11.48 s |
| Launcher detected | 231.48 s | 20.21 s |
| Handover complete | 231.48 s | 20.22 s |

With the incorrect path, splash wait reached 220.65 s and ended when the
original launcher was restored manually. With the corrected path the reported
wait was 8.73 s. This verifies recovery from blocked handover. The timings are
separate from the [stock-versus-grid process benchmark](../hardware-validation.md).
