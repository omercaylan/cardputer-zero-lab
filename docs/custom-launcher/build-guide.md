# Build original APPLaunch

## Linux x86_64 SDL2

Run in Ubuntu or WSL2. Use WSLg or an equivalent SDL-capable desktop session.
The upstream dependency set is documented in [upstream README](../../README.upstream.md#build).

```bash
sudo apt install python3 python3-pip python3-venv build-essential pkg-config \
  libffi-dev libsdl2-dev libfreetype6-dev libcurl4-openssl-dev
git submodule update --init --recursive
python3 -m venv .venv
.venv/bin/python -m pip install parse scons requests tqdm setuptools-rust paramiko scp
scripts/custom-launcher/build-simulator.sh
scripts/custom-launcher/run-simulator.sh
```

The build script runs SCons inside `projects/APPLaunch`, defaults to eight jobs,
and selects `linux_x86_sdl2_config_defaults.mk`. Set `JOBS` to change the job
count and `SCONS` to select an alternate executable. Run with `--clean` for a clean
build or when switching from a different target profile. SCons replaces the
staged resource tree in `dist/`. Keep personal files outside generated
directories. The launch script sets the required working directory.

## Linux x86_64 to ARM64

The cross profile needs `gcc-aarch64-linux-gnu` and `g++-aarch64-linux-gnu`.
`SConstruct` uses the SDK BSP sysroot identified by
`ext_components/cp0_lvgl/sdk_version.txt`. A first build may download the
matching archive and pinned dependencies. From the repository root:

```bash
source .venv/bin/activate
cd projects/APPLaunch
unset CardputerZero
export CONFIG_DEFAULT_FILE=linux_x86_cross_cp0_config_defaults.mk
export CONFIG_REPO_AUTOMATION=y
scons distclean
scons -j8
file dist/M5CardputerZero-APPLaunch
```

Expect an AArch64 ELF. `config_defaults.mk` is the native build profile.
Cross-compilation and device operation are separate verification steps.
After a cross-build use `build-simulator.sh --clean` to restore SDL2 output.
