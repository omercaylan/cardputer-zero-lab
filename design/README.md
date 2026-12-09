# Zero launcher design

The approved 320 × 170 concept uses a 6 × 2 app grid, smoky blue-black
surfaces, glossy application icons and an ice-blue keyboard focus ring.

## SDL2 prototype

From the repository root:

```bash
scripts/custom-launcher/build-simulator.sh
ZERO_HOME_LAYOUT=grid scripts/custom-launcher/run-simulator.sh
```

The current 5 × 2 layout uses 42 px icons. Navigate with the arrow keys or
F/X/Z/C. Press Enter to open the focused app.
The prototype reads the live app catalog, uses existing icon assets and launches
through the existing lifecycle. Moving past the visible page reveals more apps
when the catalog has them. Run the launcher without the environment variable
to open the original carousel.

| Control | Action |
| --- | --- |
| Fresh F / Up press from the first row of page 1 | Move focus to the category bar. On later pages, Up crosses to the previous page. |
| Z/C or Left/Right in the category bar | Select the previous/next category |
| X / Down or Enter in the category bar | Return focus to the current app list when it has entries |
| Tab / Shift+Tab | Next / previous category |
| Ctrl+D | Toggle favorite for the selected application |
| / or Search | Filter the entire catalog by application name |
| Esc in search | Close search and return to the current category |
| Hold Esc for 1.2 seconds in an app | Return to the launcher |

All lists every enabled catalog entry. Frequent orders apps by recorded
launches across runs. Favorites lists manually selected apps. Downloads lists
entries the existing desktop loader classifies as StoreInstalled. A vanilla
simulator can have no entries in Downloads.

The Linux SDL2 prototype stores favorites and launch counts in
`~/.config/applaunch-sdl/zero-grid-preferences.tsv` by default. It honors
`APPLAUNCH_SDL_CONFIG_DIR` and `XDG_CONFIG_HOME`. Preferences are keyed by
stable catalog ID. Changes are saved on a favorite toggle or an app launch.
Browsing, searching and tab changes do not write this file.

[Native-size grid prototype](previews/sdl-grid.png) ·
[Search preview](previews/sdl-grid-search.png)

The grid uses a 20 px blue-black status bar with a centered clock and the
existing battery and network indicators. The original launcher is still the
default. The ARM64 device build can opt in with `ZERO_HOME_LAYOUT=grid` for temporary testing. See the hardware validation notes before changing the boot service.

[Physical framebuffer capture and measurements](../docs/custom-launcher/hardware-validation.md)

## Custom home wallpaper

Place a **320 × 150 PNG** at `~/.config/APPLaunch/grid-wallpaper.png`.
The launcher loads it at startup and dims it so labels stay readable.
The status and category bars retain their own styling. Remove the file and
restart to restore the default gradient.

In WSL, set `ZERO_GRID_WALLPAPER` to an absolute path for a one-off preview:

```bash
ZERO_HOME_LAYOUT=grid ZERO_GRID_WALLPAPER="$HOME/Pictures/zero.png" \
  scripts/custom-launcher/run-simulator.sh
```

On the device, copy the file to the default path as the launcher user, then
run `systemctl --user restart APPLaunch.service` in the device SSH session.

## Downloads validation

The Linux SDL2 launcher watches `applications/` next to the executable
(`projects/APPLaunch/dist/applications/` in a normal build). The native backend
resolves the location through its own platform path. The grid uses the
`StoreInstalled` origin assigned by the desktop loader.

A temporary SDL2 staging directory was tested with an executable fixture and
a valid `.desktop` entry. With the launcher still open, the entry appeared in
both All and Downloads after a watcher refresh. Enter started the executable,
which wrote its marker and exited. The launcher returned to Downloads.
Removing the entry removed the tile from both tabs without a restart.
This verifies the catalog and launch lifecycle in SDL2. A real AppStore
installation and physical device validation are pending.
