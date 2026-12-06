# Keyboard-first launcher — proposed architecture

The existing carousel requires excessive navigation. The new launcher should make every installed application reachable by typing its name or using favorites, without losing the existing app ecosystem.

## MVP acceptance criteria

- 320x170 layout with 4x2 favorites grid (design proposal), readable status bar, category list and immediate search.
- Direct numeric shortcuts for favorites; arrow navigation, Enter launch, Esc back; confirm actual key mappings before implementation.
- Discover and launch existing Cardputer apps through compatible adapters; preserve metadata, lifecycle and permissions. Support standard Linux desktop entries where feasible without shell injection.
- Restore display/input ownership when a child exits or crashes; keep original launcher installed and provide a recovery switch.
- No continuous rendering when display is locked; preserve background audio, recording, mesh and GNSS operations.
- No mandatory internet dependency for local application launch.

## Proposed modules

```text
src/
  ui/           # home, search, categories, status bar, settings
  input/        # keyboard events and shortcuts
  apps/         # catalog, manifest adapters, process lifecycle
  platform/     # display, network, audio, battery adapters
  power/        # idle/display policy, workload performance requests
  plugins/      # versioned integration API (future)
  telemetry/    # local timing and resource metrics
 tests/        # unit, integration, lifecycle and regression tests
```

C++17/20 and CMake are proposed, not implemented. Evaluate LVGL and the existing launcher SDK/source, licensing and simulator support before committing to a framework. Prefer reusing proven platform adapters where licensing allows. Do not assume a launcher alone can provide full graphical multitasking: window/display ownership and application compatibility must be designed separately.

## Power policy

Balanced default: dynamic frequency. Performance mode: application-requested and time-bounded where useful. Screen-off mode: backlight off, stop unnecessary UI work, retain active workloads and wake by keyboard. Low-power CPU limits only after testing latency, RF and audio. System suspend currently not exposed by kernel; no promise of deep sleep. Privileged operations via a narrowly scoped service, not a root UI or arbitrary shell commands.

## Milestones

1. Inventory installed applications, manifests, SDK, license, input and display ownership. Build host simulator and ARM64 test binary.
2. Implement catalog, search, favorites, category grid and keyboard navigation. Unit tests for ranking and manifest parsing.
3. Implement safe process launch, exit/crash handling, original launcher rollback. Test real apps on hardware.
4. Add settings, battery telemetry, power profiles, notifications and local benchmarking.
5. Add documented plugin API, optional app-store integration, and background app lifecycle where supported.
6. Publish reproducible packages, installation/rollback guide, benchmark comparisons and compatibility matrix.

## Initial performance targets (not results)

Search response under 100 ms on device; common apps reachable in three or fewer navigation actions or by typing their names; idle CPU/PSS no worse than original under matched workload; no display-off rendering; no regressions in existing app launch and hardware features. Establish measured original-launcher baseline before setting strict FPS or battery targets.
