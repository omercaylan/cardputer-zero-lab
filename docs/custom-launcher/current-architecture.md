# Current APPLaunch architecture

## Checkout and build

The inspected branch is `feature/blackberry-launcher` at
`d59f15918c473bc61de13b4960d69ce0e7514899`, contained in the locally recorded
`origin/master`. The origin is https://github.com/CardputerZero/launcher.git.
The SDK submodule is at `1846503d46fa74685b6df4735aad6391d1624a96`.
The SDK LVGL headers and generated configuration identify LVGL **9.5.0**.
The cached source archive and the separate emulator LVGL submodule reference
`85aa60d18b3d5e5588d7b247abf90198f07c8a63`.

APPLaunch and other device projects live in `projects/`, shared adapters in
`ext_components/`, and SCons tooling and sourced dependencies in `SDK/`.
`projects/CardputerZero-Emulator` is a separate CMake entry point.
`projects/APPLaunch/SConstruct` selects the profile and delegates to the SDK.
`projects/APPLaunch/main/SConstruct` stages resources, applies the local
LodePNG override, and generates the page include header.
`projects/APPLaunch/main/Kconfig` and `ext_components/cp0_lvgl/Kconfig`
control app and platform settings. The SDL and ARM64 profiles are listed in
[the build guide](build-guide.md).

## Startup and data flow

```mermaid
flowchart TD
    Main["main/src/main.cpp: main"] --> Runner["cp0_lvgl_app_runner.cpp: cp0_lvgl_run"]
    Runner --> HAL["cp0_lvgl_init: SDL or CP0 backend"]
    Runner --> UI["ui.cpp: launcher_ui::init"]
    UI --> Runtime["LauncherUiRuntime"]
    Runtime --> Home["UILaunchPage and carousel view"]
    Runtime --> Registry["AppDescriptor catalog"]
    Registry --> Builtins["BUILTIN_APPS and registered pages"]
    Registry --> Desktop["Desktop entry loader and directory watcher"]
    Home --> Launch["Internal AppPage or Launch::launch_Exec"]
    Launch --> Home
```

APPLaunch paths below are relative to `projects/APPLaunch/main/`. Platform
paths are relative to `ext_components/cp0_lvgl/`.

| Boundary | Source and implementation |
| --- | --- |
| Startup | `src/main.cpp` sets runner callbacks. `src/cp0_lvgl_app_runner.cpp` in the platform component initializes LVGL and drives `lv_timer_handler` with a wakeable wait. |
| Home | `ui/launcher_ui_runtime.cpp` owns launcher startup. `ui/ui_launch_page.cpp`, `ui/ui_launch_page_carousel_view.cpp`, and `ui/animation/launcher_carousel_layout.h` own carousel behavior and rendering. |
| Application catalog | `ui/app_registry.h` defines `AppDescriptor`. `ui/builtin_app_registry.cpp` defines `BUILTIN_APPS` and `append_page_app`. `ui/desktop_app_loader.cpp`, `ui/desktop_entry.cpp`, and `ui/app_directory_watcher.cpp` handle desktop discovery, parsing and refresh. |
| Launch and return | `ui/launch.cpp` implements `Launch::launch_Exec` and display/input handoff. `ui/model/launcher_navigation_model.hpp` models page lifecycle. The platform supplies `include/ui_app_page.hpp`, `src/cp0/cp0_external_app_runner.cpp` and `src/sdl/sdl_external_app_runner.cpp`. |
| Keyboard | `ui/ui_launch_page_input.cpp` handles home keys. Platform device delivery uses `src/cp0/cp0_keyboard_lvgl_input.c`; SDL delivery uses `src/sdl/sdl_lvgl_keyboard.c`. Navigation context maps F/X/Z/C to up/down/left/right. Text context and `LV_EVENT_KEYBOARD` carry text and raw key data. `LV_EVENT_KEY` carries normalized group input. Both can receive one press, so each action needs one owner. |
| Display | `ext_components/cp0_lvgl/SConstruct` selects backend sources. `src/sdl/sdl_lvgl_display.c` uses SDL. `src/cp0/cp0_lvgl_freambuffer.c` integrates the device framebuffer. The active area is 320 × 170. Test external framebuffer ownership before changing lifecycle. |
| Services | `include/cp0_lvgl_app.h` exposes the C API. `include/signal_register_plan.h` defines the service bus. Wi-Fi, Bluetooth, audio, battery, settings, process and display implementations are selected by backend and Kconfig. `ui/ui_screensaver.cpp` owns lock behavior; `ui/launcher_media_controls.cpp` owns brightness and volume UI controls. |

## Assets and editor compatibility

Runtime assets ship in `projects/APPLaunch/APPLaunch/share/{images,font,audio}`.
Representative fonts include Montserrat, DejaVu, JetBrains Mono and Noto CJK.
The home view includes `ui/home_icon_buffer_pool.cpp` and the compiled
fallback in `ui/home_icon_fallback.c`.

The upstream README identifies SquareLine Studio 1.5.0 historically. The
current carousel is implemented directly in C++ and LVGL. A checkout search
found no editable `.spj`, `.slproj`, or `.eez-project` project, so a new
editor project would be needed. Both
[EEZ Studio](https://github.com/eez-open/studio/releases) (support listed in
0.28.0) and [SquareLine Studio](https://docs.squareline.io/docs/miscellanos/changelog/)
(support added in 1.6.2) document LVGL 9.5 support. Export against the actual
Kconfig on both backends remains untested.

After design approval, start with an editable EEZ project for static layout
and compile one small export against this exact LVGL build. Keep the dynamic
grid, focus, search and launch calls in handwritten C++. SquareLine remains an
editor option if its export fits the existing SCons integration better.

## License boundaries

The root and SDK are MIT with separate notices. Use `LICENSES/README.md`,
`docs/OPEN_SOURCE_COMPONENTS.md`, and vendored headers to verify distribution
obligations. LVGL is MIT, eventpp is Apache-2.0, and bundled fonts have their
own terms. The inventory also records GPL/LGPL components and a cached
SimpleBLE BUSL source whose link status is unconfirmed. Verify the actual link
and package inventory before release or asset redistribution.
