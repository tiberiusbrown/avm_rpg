"""Run genuine SDK-emulated guests and device QA.

The default suite must finish within SUITE_LIMIT_SECONDS. It watches the workloads that run closest
to the frame budget and checks what only an emulated device can show; the native CTest suites own
game rules. Keep it that way: before adding to it, make room, and leave broad coverage to --full or
to a scenario run by hand. --full is the on-demand measurement run behind collect_evidence.py.
"""

import argparse
import hashlib
import json
import os
import re
import subprocess
import sys
import tempfile
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from elf import symbols
from generate_assets import load_world

TIMINGS = {}
SUITE_LIMIT_SECONDS = 30
FRAME_BUDGET = 320000
# The summary lists the workloads whose longest frame reaches this share of the budget.
WATCH_FRACTION = 0.8

# The device scenarios of the default suite as (guest, package variant, scenario), the longest
# first. `boot` is the one scenario that watches the opening cutscene; the others start past it.
QUICK_CASES = [
    ("rpg_qa", "", "boot"),  # Title, audio and every frame of the opening.
    ("rpg_qa", "", "battle-peaks"),  # Battle entry and the longest battle actions.
    ("rpg_qa", "", "gate"),  # The longest exploration frames.
    ("rpg_qa", "", "smoke"),  # Input, menus, save and restart.
    ("rpg_qa", ".fxc", "smoke"),  # The same on the FX-C chip and its interpreter.
    ("rpg_qa", "", "transitions"),  # Fades, pause, load and Journal, all near the budget.
    ("m0_proof", "", "proof"),
]
FULL_SCENARIOS = [
    "story", "sounds", "cave", "perk-ranks", "battle-classes", "battle-formation", "pause",
    "journal", "enemy-chase", "game-over", "battle",
]
FULL_CASES = [("m0_proof", "", "proof")] + [
    ("rpg_qa", variant, scenario)
    for variant, mode in (("", "normal"), (".fxc", "fxc"))
    for scenario in [mode, *FULL_SCENARIOS]
]


def run(argv, log):
    started = time.monotonic()
    result = subprocess.run(
        [str(a) for a in argv],
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        text=True,
        timeout=180,
    )
    log.write_text(result.stdout, encoding="utf-8")
    TIMINGS[log.stem] = round(time.monotonic() - started, 3)
    print(f"{log.stem}: {TIMINGS[log.stem]:.3f}s", flush=True)
    if result.returncode:
        raise RuntimeError(f"{argv[0]} failed ({result.returncode}):\n{result.stdout}")
    return result.stdout


def lldb(sdk, elf, commands, log):
    # Command files preserve actual newlines and paths with spaces.
    script = log.with_suffix(".lldb")
    script.write_text("\n".join(commands) + "\n")
    exe = sdk / "bin" / ("avm-lldb.exe" if sys.platform == "win32" else "avm-lldb")
    return run([exe, "--no-lldbinit", "--batch", "--source", script, elf], log)


def values_of(output, kind):
    return [int(v) for v in re.findall(rf"\({kind}\) \$\d+ = (\d+)", output)]


def sdk_input_check(sdk, artifacts, work, maps, names):
    """Walking, pausing and a menu choice through avm-lldb, which needs no device harness."""
    commands = [
        "breakpoint set --name loop",
        "run",
        "breakpoint delete 1",
        "avm button set",
        "avm run-for 150ms",
        "avm button set A",
        "avm run-for 100ms",
        "avm button set",
        "avm run-for 500ms",
        # A new game's opening cutscene takes most of a minute, so it is marked as seen before
        # the guest asks whether it is due.
        "breakpoint set --name story_cutscene_due",
        "avm button set A",
        "continue",
        "breakpoint delete 2",
        "expr game.flags.bytes[0] = (unsigned char)(game.flags.bytes[0] | 2)",
        "avm button set",
        "avm run-for 1000ms",
        "expr (int)game.ticks",
        "expr (int)game.player.x",
        "avm button set DOWN",
        "avm run-for 400ms",
        "expr (int)game.player.y",
        # Let an in-flight exploration frame finish before checking paused ticks.
        "avm button set B",
        "avm run-for 100ms",
        "expr (int)game.ticks",
        "avm run-for 100ms",
        "expr (int)game.ticks",
        "thread backtrace",
        "avm button set",
        "avm run-for 100ms",
        "avm button set DOWN",
        "avm run-for 100ms",
        "avm button set",
        "avm run-for 100ms",
        "avm button set DOWN",
        "avm run-for 100ms",
        "avm button set",
        "avm run-for 100ms",
        "avm button set A",
        "avm run-for 100ms",
        "avm button set",
        "avm run-for 400ms",
        "expr (int)game.party.count",
        "thread backtrace",
    ]
    output = lldb(sdk, artifacts / "rpg.elf", commands, work / "sdk-input.log")
    values = values_of(output, "int")
    # The player starts on the map's spawn marker and walks down from it.
    spawn = names[next(m for m in maps if m.symbol == "OUTDOOR").spawn]
    assert (
        values[0] > 0
        and values[1] == spawn["tx"] * 16
        and values[2] > spawn["ty"] * 16
        and values[3] == values[4]
    ), f"AVM shared rules/input diverged: {values}"
    # The opening menu holds Resume, Save, Map and Audio, so the third row opens the map.
    assert values[5] == 1
    assert "map_screen" in output and "explore" in output


def m0_check(sdk, artifacts, work):
    proof = [
        # M0 returns from loop every frame; setup is a one-shot stop during boot.
        "breakpoint set --name setup",
        "run",
        "breakpoint delete 1",
        "avm button set",
        "avm run-for 150ms",
        "avm button set RIGHT DOWN A",
        "avm run-for 200ms",
        "expr (int)x",
        "expr (int)y",
        "avm button set LEFT UP B",
        "avm run-for 100ms",
        "avm button set",
        "breakpoint set --name proof_present",
        "continue",
        "expr (int)x",
        "expr (int)y",
        "expr (int)area",
        "expr (int)action",
        f'avm display save "{work / "proof.pgm"}" --mode logical',
    ]
    output = lldb(sdk, artifacts / "m0_proof.elf", proof, work / "m0-proof.log")
    values = values_of(output, "int")
    assert (
        values[0] > 24
        and values[1] > 24
        and values[2] < values[0]
        and values[3] < values[1]
        and values[4:] == [1, 0]
    ), f"M0 input failure: {values}"
    assert any((work / "proof.pgm").read_bytes()[len(b"P5\n128 64\n255\n") :]), (
        "blank M0 framebuffer"
    )


def probe_check(sdk, artifacts, work, maps, name, minimum, exhaustive):
    """Runs a guest rules probe and returns the number of checks that it passed."""
    commands = ["breakpoint set --name probe_done", "run"]
    if exhaustive:
        commands = [
            "breakpoint set --name setup",
            "run",
            "breakpoint delete 1",
            "expr probe_exhaustive = true",
            "breakpoint set --name probe_done",
            "continue",
        ]
    # The check counter is 16 bits wide and can pass 32767.
    commands += ["expr (unsigned)probe_checks", "expr (unsigned)probe_failure"]
    if name == "m15_probe":
        commands += ["expr (unsigned long)probe_collision_hash"]
    output = lldb(sdk, artifacts / f"{name}.elf", commands, work / f"{name}.log")
    values = values_of(output, "unsigned (?:int|long)")
    assert (
        len(values) == (3 if name == "m15_probe" else 2)
        and values[0] >= minimum
        and values[1] == 0
    ), f"{name}: {values}"
    if name == "m15_probe":
        expected = 2166136261
        for area in sorted(maps, key=lambda m: m.area):
            for tile in range(256):
                mask = area.tiles[tile]["collision"] if tile != 255 else 0xFFFF
                for byte in (mask & 255, mask >> 8):
                    expected = ((expected ^ byte) * 16777619) & 0xFFFFFFFF
        assert values[2] == expected, "guest tile collision lookup differs from TSX metadata"
    return values[0]


def device_case(device, artifacts, work, guest, variant, scenario):
    """Runs one device scenario and returns the measurements that it reports."""
    refs = symbols(artifacts / f"{guest}.elf")
    proof = guest == "m0_proof"
    addresses = (
        [0, refs["proof_marker"]["address"], refs["proof_serial"]["address"]]
        if proof
        else [refs[k]["address"] for k in ["game", "frame_marker", "frame_serial"]]
    )
    qa_keys = [
        "dialog_prompt", "world_phase", "battle_qa_state", "battle_qa_ready",
        "dialog_panel_open", "runtime_workspace",
    ]
    qa_addresses = [0 if proof else refs[key]["address"] for key in qa_keys]
    mode = "proof" if proof else "fxc" if variant else "normal"
    label = mode if scenario == mode else f"{mode}-{scenario}"
    output = run(
        [
            device, artifacts / f"{guest}{variant}.arduboy", *addresses,
            work / label, scenario, *qa_addresses,
        ],
        work / f"{label}.log",
    )
    measurements = [json.loads(row) for row in output.splitlines() if row.startswith("{")]
    if mode == "fxc":
        for measurement in measurements:
            if "workload" in measurement:
                measurement["workload"] = "fxc_" + measurement["workload"]
    return measurements


def profile(profiler, artifacts, work, name):
    path = work / f"{name}.avmp"
    run(
        [
            profiler,
            "record",
            artifacts / f"{name}.elf",
            "--warmup",
            # The replay presses through the opening cutscene before it walks.
            "65s",
            "--for",
            "8s",
            "--native",
            "--replay",
            ROOT / "tests/replays/exploration.json",
            "-o",
            path,
        ],
        work / f"{name}-record.log",
    )
    value = json.loads(path.read_text())
    assert value["window"]["complete"]
    assert int(value["window"]["partial_cycles"]) == 0
    run(
        [profiler, "report", path, "--html", work / f"{name}.html"],
        work / f"{name}-profile.log",
    )


def print_budget_watch(measurements):
    """The workloads whose longest frames come closest to the budget."""
    worst = {}
    for m in measurements:
        if "workload" in m:
            name, cycles = m["workload"], m.get("worst_cycles") or m.get("worst_frame_cycles")
        else:
            name, cycles = "opening_cutscene", m.get("worst_cutscene_cycles")
        if cycles:
            worst[name] = max(cycles, worst.get(name, 0))
    # Fades and menus are measured between displayed frames, which sit at about 100% when paced.
    print(f"Frames from {WATCH_FRACTION:.0%} of the {FRAME_BUDGET:,}-cycle budget:")
    for name, cycles in sorted(worst.items(), key=lambda row: -row[1]):
        if cycles >= WATCH_FRACTION * FRAME_BUDGET:
            print(f"  {cycles:>9,}  {cycles / FRAME_BUDGET:6.1%}  {name}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sdk", type=Path, required=True)
    parser.add_argument("--build", type=Path, required=True)
    parser.add_argument(
        "--full", action="store_true",
        help="On-demand measurement run: exhaustive guest QA, every device scenario and "
        "8-second profiles. It is not part of the test suite and takes minutes.",
    )
    args = parser.parse_args()
    sdk = args.sdk.resolve()
    build = args.build.resolve()
    artifacts = build / "artifacts"
    work = Path(tempfile.mkdtemp(prefix="verification-", dir=build))
    started = time.monotonic()
    print(f"Verification artifacts: {work}", flush=True)
    profiler = sdk / "bin" / ("avm-prof.exe" if sys.platform == "win32" else "avm-prof")
    # Fail before running expensive guests if the installed tools cannot load.
    if args.full:
        run([profiler, "--help"], work / "profiler-preflight.log")
    lldb(sdk, artifacts / "m0_proof.elf", ["version"], work / "lldb-preflight.log")
    maps, _, names = load_world(ROOT)
    device = build / (
        "rpg_device_tests.exe" if sys.platform == "win32" else "rpg_device_tests"
    )
    cases = (FULL_CASES if args.full else QUICK_CASES) if device.exists() else []

    # Each job is its own emulator process, so they run side by side.
    with ThreadPoolExecutor(max_workers=os.cpu_count() or 1) as pool:
        device_runs = [
            pool.submit(device_case, device, artifacts, work, *case) for case in cases
        ]
        probes = {
            name: pool.submit(probe_check, sdk, artifacts, work, maps, name, minimum,
                              args.full and name == "m15_probe")
            for name, minimum in [("m15_probe", 32), ("m16_probe", 1000)]
        }
        checks = [
            pool.submit(sdk_input_check, sdk, artifacts, work, maps, names),
            pool.submit(m0_check, sdk, artifacts, work),
        ]
        if args.full:
            checks += [
                pool.submit(profile, profiler, artifacts, work, name)
                for name in ["m0_proof", "rpg"]
            ]
    # Every job has ended; the first failure is raised here.
    for job in checks:
        job.result()
    guest_checks = {name: job.result() for name, job in probes.items()}
    measurements = [measurement for job in device_runs for measurement in job.result()]
    if device.exists():
        (work / "measurements.json").write_text(
            json.dumps(measurements, indent=2) + "\n"
        )
    else:
        print(
            "Full-device restart/persistence and per-frame metrics SKIPPED: configure AVM_SOURCE_ROOT/AVM_BUILD_ROOT."
        )
    elapsed = round(time.monotonic() - started, 3)
    report = {
        "result": "PASS",
        "suite": "full" if args.full else "fast",
        "sdk_input": True,
        "procedural_screen_calls": True,
        "m0_execution_and_drawing": True,
        "device_smoke": device.exists(),
        "device_smoke_fxc": device.exists(),
        "full_device": device.exists() and args.full,
        "full_device_fxc": device.exists() and args.full,
        "guest_checks": guest_checks,
        "measurements": measurements,
        "timings_seconds": TIMINGS,
        "elapsed_seconds": elapsed,
        "elf_sha256": {
            name: hashlib.sha256((artifacts / f"{name}.elf").read_bytes()).hexdigest()
            for name in ["m0_proof", "rpg", "m15_probe", "m16_probe"]
        },
    }
    (work / "results.json").write_text(json.dumps(report, indent=2) + "\n")
    (build / "latest-verification.txt").write_text(str(work) + "\n")
    if args.full:
        (build / "latest-full-verification.txt").write_text(str(work) + "\n")
    print_budget_watch(measurements)
    print(f"PASS {report['suite']} suite in {elapsed:.1f} s; details in {work / 'results.json'}")
    if not args.full and elapsed > SUITE_LIMIT_SECONDS:
        print(
            f"WARNING: the suite took {elapsed:.1f} s. It must finish within "
            f"{SUITE_LIMIT_SECONDS} s: prune or optimize it (see AGENTS.md).",
            file=sys.stderr,
        )


if __name__ == "__main__":
    main()
