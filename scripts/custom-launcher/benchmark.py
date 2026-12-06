"""Measure the original launcher using fresh per-run simulator settings."""
import json
import os
from pathlib import Path
import statistics
import subprocess
import sys
import tempfile
import time


def snapshot(pid):
    proc = Path("/proc") / str(pid)
    stat = (proc / "stat").read_text().rsplit(")", 1)[1].split()
    ticks = int(stat[11]) + int(stat[12])
    memory = {}
    for line in (proc / "smaps_rollup").read_text().splitlines():
        if line.startswith(("Rss:", "Pss:")):
            name, value, _ = line.split()
            memory[name[:-1].lower() + "_kib"] = int(value)
    return time.monotonic(), ticks, memory


def cpu_percent(start, end):
    return round(100 * (end[1] - start[1]) /
                 (os.sysconf("SC_CLK_TCK") * (end[0] - start[0])), 2)


def frames(path):
    if not path.exists():
        return []
    return [int(line) for line in path.read_text().splitlines() if line.isdigit()]


def run(launcher, probe, output, index, capture=False):
    with tempfile.TemporaryDirectory(prefix="zero-benchmark-") as work:
        work = Path(work)
        frame_log, navigate = work / "frames", work / "navigate"
        env = os.environ | {
            "LD_PRELOAD": probe, "ZERO_FRAMES": str(frame_log),
            "ZERO_NAVIGATE": str(navigate), "XDG_CONFIG_HOME": str(work / "config"),
        }
        if capture:
            env["ZERO_SCREENSHOT"] = str(output / "original-carousel.bmp")
        start = time.monotonic_ns()
        with (output / f"launcher-{index}.log").open("w") as log:
            process = subprocess.Popen([launcher], env=env, stdout=log, stderr=log)
            try:
                first = []
                while not first and process.poll() is None:
                    if time.monotonic_ns() - start > 10_000_000_000:
                        break
                    time.sleep(0.02)
                    first = frames(frame_log)
                if not first:
                    raise RuntimeError(f"No SDL present. Inspect {log.name}.")
                time.sleep(2)
                idle_start = snapshot(process.pid)
                time.sleep(4)
                idle_end = snapshot(process.pid)
                nav_start = time.monotonic_ns()
                navigate.touch()
                time.sleep(4)
                nav_end = time.monotonic_ns()
                nav_sample = snapshot(process.pid)
                present = [t for t in frames(frame_log) if nav_start <= t <= nav_end]
                gaps = [(b - a) / 1e6 for a, b in zip(present, present[1:])]
                return {
                    "first_present_ms": round((first[0] - start) / 1e6, 2),
                    **idle_end[2],
                    "idle_cpu_percent": cpu_percent(idle_start, idle_end),
                    "navigation_cpu_percent": cpu_percent(idle_end, nav_sample),
                    "navigation_presents": len(present),
                    "present_gap_median_ms": round(statistics.median(gaps), 2) if gaps else None,
                }
            finally:
                if process.poll() is None:
                    process.terminate()
                    try:
                        process.wait(timeout=3)
                    except subprocess.TimeoutExpired:
                        process.kill()
                        process.wait()


if __name__ == "__main__":
    launcher, probe, output = sys.argv[1:]
    destination = Path(output)
    measurements = [run(launcher, probe, destination, n) for n in range(1, 4)]
    run(launcher, probe, destination, "capture", capture=True)
    if not (destination / "original-carousel.bmp").is_file():
        raise RuntimeError("The screenshot could not be captured.")
    report = json.dumps(measurements, indent=2)
    (destination / "results.json").write_text(report + "\n")
    print(report)
