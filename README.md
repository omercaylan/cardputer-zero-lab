# Cardputer Zero Lab

A keyboard-first launcher experiment for the **M5Stack Cardputer Zero Lite**.
The home screen fits a **5 × 2 app grid** on the native **320 × 170** LCD,
with a smoke-blue status bar, a centered clock and a visible keyboard focus.
The grid uses the existing Cardputer application catalog and launch lifecycle.

<img src="design/previews/sdl-grid.png" alt="Zero Grid with five columns and large glossy icons at 320 by 170 pixels" width="640">

*Current 320 × 170 SDL2 preview, enlarged for readability.* See the
[hardware notes and initial LCD capture](docs/custom-launcher/hardware-validation.md).

## Try it in the SDL2 simulator

Run these commands in Ubuntu or WSL2 with WSLg. The commands create
`cardputer-zero-lab/` under your current directory.

```bash
git clone https://github.com/omercaylan/cardputer-zero-lab.git
cd cardputer-zero-lab
git submodule update --init SDK

sudo apt install python3 python3-pip python3-venv build-essential pkg-config \
  libffi-dev libsdl2-dev libfreetype6-dev libcurl4-openssl-dev

python3 -m venv .venv
.venv/bin/python -m pip install parse scons requests tqdm setuptools-rust paramiko scp

scripts/custom-launcher/build-simulator.sh
ZERO_HOME_LAYOUT=grid scripts/custom-launcher/run-simulator.sh
```

The simulator binary is generated at
`projects/APPLaunch/dist/M5CardputerZero-APPLaunch`. Running the launch script
without `ZERO_HOME_LAYOUT=grid` opens the original carousel.

## Controls

| Key | Action |
| --- | --- |
| `F` / `X` / `Z` / `C` or arrow keys | Move up / down / left / right |
| `F` from the first row of page 1 | Move focus to the category bar |
| `Z` / `C` in the category bar | Change category |
| `X` or `Enter` in the category bar | Return focus to the apps |
| `Enter` on an app | Open the selected app |
| `Tab` / `Shift+Tab` | Switch category |
| `/` | Search the application catalog by name |
| `Ctrl+D` | Toggle a favorite |
| Hold `Esc` for 1.2 seconds in an app | Return to the launcher |

Favorites and launch counts persist across runs. **Downloads** shows apps
classified as user-installed by the existing desktop-entry loader, including
eligible manually registered apps.

## Project map

| Path | Contents |
| --- | --- |
| [projects/APPLaunch](projects/APPLaunch/) | Launcher application, native and SDL2 builds |
| [projects/APPLaunch/main/ui](projects/APPLaunch/main/ui/) | Home grid, input, catalog and lifecycle integration |
| [design](design/) | [Original concept](design/home-concept.svg), simulator previews and device capture |
| [scripts/custom-launcher](scripts/custom-launcher/) | Simulator build, run and benchmark scripts |
| [docs/custom-launcher](docs/custom-launcher/) | [Build guide](docs/custom-launcher/build-guide.md), [architecture](docs/custom-launcher/current-architecture.md), and [hardware validation](docs/custom-launcher/hardware-validation.md) |
| [docs/lab](docs/lab/) | Earlier [system benchmarks](docs/lab/benchmarks.md) and [optimization notes](docs/lab/optimization-journal.md) |

## Performance vs. the original launcher

Measured on one Cardputer Zero Lite, with three alternating runs per build.
Values are medians. The original package was `applaunch 0.6.111`.

| Measurement | Original launcher | Zero Grid |
| --- | ---: | ---: |
| Process start to home-screen log | 2.330 s | 2.233 s |
| SIGTERM to launcher process exit | 355.1 ms | 32.3 ms |
| Idle CPU, display on (% of one core) | 5.50% | 5.50% |
| Launcher memory (PSS) | 18.72 MiB | 18.78 MiB |

Startup timing ends at the home-screen log. The build comparison does not
isolate the effect of the grid alone or measure full system boot and shutdown.
See the [raw measurements and methods](docs/custom-launcher/hardware-validation.md).

## Hardware installation and boot splash

**BUG-001 resolved on the tested device image.** A launcher installed under
`~/.local/bin` could start successfully after a service restart and still leave
the splash logo on the LCD after reboot. The system splash loader
(`fb_load --keep-open`) detects the launcher at its stock executable path.
Installing the ARM64 binary at that path and using an environment-only
service override restored the handover. The device reboot check was reported
successful. Follow the [installation and troubleshooting guide](docs/custom-launcher/bugfixes/BUG-001-boot-splash-handover.md).

### Install the prebuilt ARM64 preview

1. On your computer, open the [GitHub Releases page](https://github.com/omercaylan/cardputer-zero-lab/releases)
   and download `zero-grid-arm64.tar.gz`. Keep your Cardputer connected to the
   network and make sure you can reach it over SSH before installing.
2. On your computer, open a terminal in the download folder. Replace
   `DEVICE_USER` and `DEVICE_IP` with your Cardputer login and IP address.

   ```bash
   scp zero-grid-arm64.tar.gz DEVICE_USER@DEVICE_IP:~/
   ssh DEVICE_USER@DEVICE_IP
   ```

3. In the **Cardputer SSH session**, extract the archive and run the installer.
   Start on the stock launcher. If you previously used the old executable-path
   override, [remove it first](docs/custom-launcher/bugfixes/BUG-001-boot-splash-handover.md#recover-from-the-old-override-only-method).

   ```bash
   cd ~
   tar -xzf zero-grid-arm64.tar.gz
   cd zero-grid-arm64
   bash install-device.sh
   ```

   The script checks the archive checksums, backs up the stock binary, and
   starts Zero Grid. If it asks for your password, enter the device password.
   Check the LCD before closing SSH. Keep the extracted directory for rollback.

### Roll back with the release script

In the **Cardputer SSH session**, paste:

```bash
cd ~/zero-grid-arm64 && bash rollback-device.sh
```

The script restores the verified backup and restarts the launcher. If the
script is unavailable, use the manual steps below.

### Return to the original launcher

Use this procedure if you installed Zero Grid at the stock executable path
and kept the `.original` backup.

1. Open a terminal on your computer. Replace `DEVICE_USER` with the account
   that runs the launcher and `DEVICE_IP` with your Cardputer's IP address.

   ```bash
   ssh DEVICE_USER@DEVICE_IP
   ```

2. Sign in and wait for the **Cardputer's shell prompt**. Paste the entire block
   below into that SSH session, from the opening `(` through the final status
   command, then press Enter. Use the README code block's copy button if your
   chat or editor displays escaped characters such as `&#x20;`.
3. If `sudo` asks for a password, enter the device account's password. The
   terminal does not display characters as you type.

The block checks the backup before stopping the launcher. It restores the
original executable, removes the Zero Grid override and starts APPLaunch again.

```bash
(
  set -e
  launcher=/usr/share/APPLaunch/bin/M5CardputerZero-APPLaunch
  sudo test -s "$launcher.original" || {
    echo "Original backup missing. The launcher was left running." >&2
    exit 1
  }
  systemctl --user stop APPLaunch.service
  trap 'systemctl --user start APPLaunch.service' EXIT
  sudo cp -a -- "$launcher.original" "$launcher"
  rm -f -- "$HOME/.config/systemd/user/APPLaunch.service.d/90-zero-grid.conf"
  systemctl --user daemon-reload
) && systemctl --user status APPLaunch.service --no-pager
```

When the command finishes, look for **`active (running)`** in the status output
and confirm that the original carousel is back on the LCD. No reboot is needed.
If you see **`Original backup missing`**, the block exits before it stops the
launcher.

If you only used the old `~/.local/bin` override and never replaced the stock
binary, [remove only that override](docs/custom-launcher/bugfixes/BUG-001-boot-splash-handover.md#recover-from-the-old-override-only-method).

## Upstream and licensing

This independent project builds on [CardputerZero/launcher](https://github.com/CardputerZero/launcher).
The upstream Git history, submodule references, [README](README.upstream.md),
[MIT license](LICENSE), and [third-party notices](LICENSES/README.md)
are retained.
