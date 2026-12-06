# Custom launcher task tracker

| ID | Priority | Dependencies | Status | Modified files | Acceptance criteria | Test results | Known issues |
| --- | --- | --- | --- | --- | --- | --- | --- |
| P0-01 | Critical | None | DONE | current-architecture.md | Verify checkout, build configuration, source boundaries, assets and licenses | Branch, remote, HEAD, SDK and LVGL header checked against source | License obligations should be rechecked against the final release package |
| P0-02 | Critical | P0-01 | DONE | ../../.gitignore | Keep local Python environment and generated builds out of Git | `git check-ignore -v` confirmed environment, build and dist rules | None observed |
| P0-03 | Critical | P0-01 | DONE | current-architecture.md | Check prior editor and compatibility of candidate editors with LVGL 9.5 | Searched checkout for editable projects and checked both official changelogs | Export compile remains a Phase 2 test |
| P1-01 | Critical | P0-01 | DONE | build-guide.md, build-simulator.sh, run-simulator.sh | Build and launch the original SDL2 app from repeatable scripts | Incremental SCons build succeeded; benchmark launched the simulator four times | Clean build and ARM64 build have not been independently run |
| P1-02 | Critical | P1-01 | DONE | benchmark-launcher.sh, benchmark-probe.c, benchmark.py, performance-baseline.md, original-carousel.png | Capture original UI and measure first present, memory, idle CPU and navigation CPU | Three WSLg X11 samples recorded; native screenshot visually checked | Present cadence is a proxy; isolated rendering and device latency require separate instrumentation |
| P2-01 | High | P0-03, P1-02, user approval | IN_PROGRESS | design/README.md, design/previews/ | Capture the approved visual direction and verify an editable LVGL export | User approved the 6 × 2 concept; simulator image checked at native size | Editable EEZ export is pending |
| P4-01 | High | P0-01, P2-01 | IN_PROGRESS | projects/APPLaunch/main/ui/, design/ | Add an opt-in grid driven by the existing application catalog | SDL2 SCons build passed; WSLg X11 smoke checks confirmed grid focus, Settings activation using Enter, and carousel fallback | Search, categories, complete chrome and hardware validation remain open |
| P5-01 | High | P4-01 | REVIEW | projects/APPLaunch/main/ui/, design/README.md | Switch categories by keyboard and enter a separate application search mode | SDL2 build passed; injected SDL Tab, Ctrl+D, slash, C and Esc exercised category and search states; F/C/Z/X smoke test confirmed focus moves between tabs and grid | Physical keyboard and hardware validation pending |
| P6-01 | High | P5-01 | IN_PROGRESS | projects/APPLaunch/main/ui/, design/previews/ | List enabled, frequent, favorite and downloaded apps and filter by name | Simulator captures verified favorite selection, empty Downloads and name filtering | Downloaded classification uses existing desktop origin metadata. |

| P6-02 | High | P6-01 | REVIEW | projects/APPLaunch/main/ui/model/grid_preferences.*, design/README.md | Preserve favorites and launch counts across simulator restarts | SDL2 build passed; restart persistence, malformed row recovery and concurrent update checks passed | Linux SDL2 and ARM64 |

| P6-03 | High | P6-01 | DONE | design/README.md | Verify live install discovery, launch and removal in SDL2 | An isolated desktop entry appeared in All and Downloads; Enter ran its executable and returned to Downloads; deleting the entry removed it from both tabs with the same process still running | Actual AppStore installation and device validation remain open |

| P13-01 | Critical | P4-01, P5-01 | IN_PROGRESS | hardware-validation.md, design/previews/device-grid.png | Validate ARM64 UI and performance on a physical Cardputer Zero Lite | ARM64 binary ran on the 320 × 170 LCD; framebuffer captured and three alternating benchmark samples recorded per build; the original service was restored | Physical keyboard and AppStore workflow still need dedicated confirmation |

Script paths above refer to `scripts/custom-launcher/`. Documentation and the
preview are in `docs/custom-launcher/`.
