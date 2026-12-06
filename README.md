# Cardputer Zero Lab

A keyboard-first launcher experiment for the **M5Stack Cardputer Zero Lite**.
The home screen fits a **6 × 2 app grid** on the native **320 × 170** LCD,
with a smoke-blue status bar, a centered clock and a visible keyboard focus.
The grid uses the existing Cardputer application catalog and launch lifecycle.

<img src="design/previews/device-grid.png" alt="The Zero Grid launcher running on the Cardputer Zero Lite LCD" width="640">

*Actual 320 × 170 framebuffer capture from the ARM64 hardware trial.*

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
| `F` from the top row | Move focus to the category bar |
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

## Hardware status

The ARM64 build ran during a temporary trial on a physical Cardputer Zero Lite.
In three runs per build, idle CPU was **5.50% of one core** for both launchers
and the grid used **60 KiB** more median PSS. See the [measurement notes](docs/custom-launcher/hardware-validation.md)
for test conditions and the limits of comparing different builds.

**Use SDL2 for routine testing.** A later permanent service override left the
device UI unresponsive and was rolled back to the stock launcher. The cause
and reboot-safe deployment remain open.

## Upstream and licensing

This independent project builds on [CardputerZero/launcher](https://github.com/CardputerZero/launcher).
The upstream Git history, submodule references, [README](README.upstream.md),
[MIT license](LICENSE), and [third-party notices](LICENSES/README.md)
are retained.
