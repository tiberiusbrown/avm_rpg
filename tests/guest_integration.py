"""Run genuine SDK-emulated guests and device QA.

The suite must finish within SUITE_LIMIT_SECONDS. It watches the workloads that run closest to the
frame budget and checks what only an emulated device can show; the native CTest suites own game
rules. Keep it that way: before adding to it, make room.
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

# The device scenarios as (guest, package variant, scenario), the longest first. `boot` is the one
# scenario that watches the opening cutscene; the others start past it.
CASES = [
    ("rpg_qa", "", "wilderness"),  # The creatures of the wild in view of the whole party.
    ("rpg_qa", "", "breach"),  # Playable seal, defense, and finale.
    ("rpg_qa", "", "scenes"),  # Story cutscenes and boss transitions.
    ("rpg_qa", "", "unbeatable"),  # The Unbeatable Sir Bertram: the inn, three boards, and his falls.
    ("rpg_qa", "", "battle-classes"),  # Battle entry and every attack animation.
    ("rpg_qa", "", "companions"),  # Navigation and drawing with all three follower slots filled.
    ("rpg_qa", ".fxc", "companions"),
    ("rpg_qa", "", "vanishing"),  # The Vanishing Act: scenes, the field's fight, and its boards.
    ("rpg_qa", "", "beast"),  # The Unbeatable Sir Bertram: the shore, the strand, and the Beast.
    ("rpg_qa", "", "burglar"),  # The Backward Burglar: the watch, the handcart, tea, and the rounds.
    ("rpg_qa", "", "stores"),  # The Backward Burglar: four locks, the flood winter, and Osbert.
    ("rpg_qa", "", "battle"),  # Victory, the battle menu, Game Over, Load and New Game.
    ("rpg_qa", "", "gatehouse"),  # The Black Knight, The Stolen Hour and The Ghost Ship: scenes, fights, farewells.
    ("rpg_qa", "", "practice"),  # Malrec's practice sessions: their mishaps and mark cuts.
    ("rpg_qa", "", "smoke"),  # Input, menus, save and restart.
    ("rpg_qa", "", "boot"),  # Title, audio and every frame of the opening.
    ("rpg_qa", ".fxc", "smoke"),  # The same on the FX-C chip and its interpreter.
    ("rpg_qa", "", "graveyard"),  # The Bell of the Dead: scene, fight and farewell, sound on and off.
    ("rpg_qa", "", "lowland"),  # The ford and the orchard: both scenes and the fights that follow.
    ("rpg_qa", "", "chains"),  # The Chains Below scenes, with the cage, goblins, and a pair in it.
    ("rpg_qa", "", "moon"),  # The Moon Hunt: the wagon scene and the fight that follows it.
    ("rpg_qa", "", "finale"),  # The Vanishing Act: the green, the showman's fight, and the end.
    ("rpg_qa", "", "explorer"),  # Bridge and cell exploration at full party size.
    ("rpg_qa", "", "village"),  # Site cues, the drawing and Bram's full watch.
    ("rpg_qa", "", "mirror"),  # The Hungry Mirror: the glass, the room's beams, and the girl's scene.
    ("rpg_qa", "", "gate"),  # The longest exploration frames.
    ("rpg_qa", "", "isolde"),  # Isolde's offer, her place in the party and her words in the hall.
    ("rpg_qa", "", "doorway"),  # Rat sighting into the class chooser.
    ("rpg_qa", "", "transitions"),  # Fades, pause, load and Journal, all near the budget.
    ("rpg_journal_probe", "", "journal-scaling"),  # Open, scroll and track with 200 listed quests.
    ("rpg_journal_probe", ".fxc", "journal-scaling"),
    ("rpg_qa", "", "runic-cave"),  # A three-part slide with simultaneous movement and scrolling.
    ("m0_proof", "", "proof"),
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


def probe_check(sdk, artifacts, work, maps, name, minimum):
    """Runs a guest rules probe and returns the number of checks that it passed."""
    commands = ["breakpoint set --name probe_done", "run"]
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
        "dialog_panel_open", "runtime_workspace", "qa_frame_busy",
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


def print_budget_watch(measurements):
    """The workloads whose longest frames come closest to the budget."""
    worst = {}
    transitions = []
    for m in measurements:
        if "workload" in m:
            name = m["workload"]
            worst[name] = max(m["worst_cycles"], worst.get(name, 0))
        elif "transition_frame_cycles" in m:
            transitions.append(m["transition_frame_cycles"])
    print(f"Frames from {WATCH_FRACTION:.0%} of the {FRAME_BUDGET:,}-cycle budget:")
    for name, cycles in sorted(worst.items(), key=lambda row: -row[1]):
        if cycles >= WATCH_FRACTION * FRAME_BUDGET:
            print(f"  {cycles:>9,}  {cycles / FRAME_BUDGET:6.1%}  {name}")
    if transitions:
        print(
            f"Allowed over budget: {len(transitions)} one-off transition frames between game "
            f"states, up to {max(transitions):,} cycles."
        )


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sdk", type=Path, required=True)
    parser.add_argument("--build", type=Path, required=True)
    args = parser.parse_args()
    sdk = args.sdk.resolve()
    build = args.build.resolve()
    artifacts = build / "artifacts"
    work = Path(tempfile.mkdtemp(prefix="verification-", dir=build))
    started = time.monotonic()
    print(f"Verification artifacts: {work}", flush=True)
    # Fail before running expensive guests if the installed tools cannot load.
    lldb(sdk, artifacts / "m0_proof.elf", ["version"], work / "lldb-preflight.log")
    maps, _, names = load_world(ROOT)
    device = build / (
        "rpg_device_tests.exe" if sys.platform == "win32" else "rpg_device_tests"
    )
    cases = CASES if device.exists() else []

    # Each job is its own emulator process, so they run side by side.
    with ThreadPoolExecutor(max_workers=os.cpu_count() or 1) as pool:
        # The first probe takes as long as the longest scenario, so both start at once.
        probes = {
            name: pool.submit(probe_check, sdk, artifacts, work, maps, name, minimum)
            for name, minimum in [("m15_probe", 32), ("m16_probe", 1000)]
        }
        device_runs = [
            pool.submit(device_case, device, artifacts, work, *case) for case in cases
        ]
        checks = [
            pool.submit(sdk_input_check, sdk, artifacts, work, maps, names),
            pool.submit(m0_check, sdk, artifacts, work),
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
        "sdk_input": True,
        "procedural_screen_calls": True,
        "m0_execution_and_drawing": True,
        "device": device.exists(),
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
    print_budget_watch(measurements)
    print(f"PASS in {elapsed:.1f} s; details in {work / 'results.json'}")
    if elapsed > SUITE_LIMIT_SECONDS:
        print(
            f"WARNING: the suite took {elapsed:.1f} s. It must finish within "
            f"{SUITE_LIMIT_SECONDS} s: prune or optimize it (see AGENTS.md).",
            file=sys.stderr,
        )


if __name__ == "__main__":
    main()
