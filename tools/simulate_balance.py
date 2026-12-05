"""Win rates of an encounter for every class pair of the traveler, from rpg_balance_sim.

The enemies choose with the game's search and the party with a far deeper one, so the numbers
describe a careful player. Build the simulator first (cmake --build build --target rpg_balance_sim).

    python tools/simulate_balance.py --enemies golem
    python tools/simulate_balance.py --enemies goblin+goblin --fields mine_gallery+mine_chamber
    python tools/simulate_balance.py --enemies golem --party "alden:level=4:items=leather_jerkin"
    python tools/simulate_balance.py --enemies golem \
        --party "alden:level=3 garrick:level=1"
"""

import argparse
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
# The simulator keeps historical pair numbers for archived results.
MOVEMENTS = ("step", "leap", "charge", "vault", "glide")
ATTACKS = ("strike", "shoot", "reach", "impact", "rend", "arc", "drain", "recoil", "flank", "blast")

# The states of preparation that the Stone Guardian was balanced against: what the traveler can
# have earned by the time the countryside is open. See docs/game_logic.md.
PRESETS = (
    "alden:level=3",
    "alden:level=3:items=hunters_blade",
    "alden:level=3:items=hunters_blade+leather_jerkin",
    "alden:level=3:items=hunters_blade+leather_jerkin+moon_shard",
    "alden:level=4",
    "alden:level=4:items=hunters_blade",
    "alden:level=4:items=hunters_blade+leather_jerkin",
    "alden:level=4:items=hunters_blade+leather_jerkin+moon_shard",
    "alden:level=3 garrick:level=1",
    "alden:level=4 garrick:level=1",
    "alden:level=4:items=hunters_blade+leather_jerkin garrick:level=1",
)


def simulate(binary, enemies, party, games, nodes, jobs, fields=None):
    """The wins of each class pair, as {pair: (wins, games, perks)}."""
    def run(pair):
        command = [str(binary), "--enemies", enemies, "--games", str(games), "--nodes", str(nodes),
                   "--pairs", str(pair)]
        if fields:
            command += ["--fields", fields]
        for member in party.split():
            command += ["--member", member]
        result = subprocess.run(command, capture_output=True, text=True)
        if result.returncode:
            sys.exit(result.stderr.strip() or f"the simulator failed on pair {pair}")
        _, _, wins, played, perks = result.stdout.split()
        return pair, (int(wins), int(played), perks)

    with ThreadPoolExecutor(jobs) as pool:
        return dict(pool.map(run, range(len(MOVEMENTS) * len(ATTACKS))))


def pair_name(pair):
    return f"{MOVEMENTS[pair // len(ATTACKS)]}/{ATTACKS[pair % len(ATTACKS)]}"


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--enemies", required=True, help="enemy names joined by '+'")
    parser.add_argument("--party", action="append",
                        help="members separated by spaces; repeat to compare parties. Without it "
                             "the preset states of preparation are run")
    parser.add_argument("--fields", help="battlefields joined by '+', as the simulator names them. "
                                         "The default is the world boards")
    parser.add_argument("--games", type=int, default=20, help="battles for each class pair")
    parser.add_argument("--nodes", type=int, default=60000, help="positions for each party choice")
    parser.add_argument("--jobs", type=int, default=os.cpu_count() or 1)
    parser.add_argument("--build", type=Path, default=ROOT / "build")
    parser.add_argument("--pairs", action="store_true", help="list every class pair's win rate")
    args = parser.parse_args()
    binary = args.build / ("rpg_balance_sim.exe" if sys.platform == "win32" else "rpg_balance_sim")
    if not binary.exists():
        sys.exit(f"build the rpg_balance_sim target first: {binary} is missing")

    print(f"{args.enemies}: {args.games} battles a class pair, {args.nodes:,} positions a choice")
    print(f"{'mean':>6} {'median':>6} {'worst':>6} {'best':>6} {'>=50%':>6}  party")
    for party in args.party or PRESETS:
        rows = simulate(binary, args.enemies, party, args.games, args.nodes, args.jobs, args.fields)
        rates = sorted(wins / played for wins, played, _ in rows.values())
        mean = sum(rates) / len(rates)
        median = (rates[(len(rates) - 1) // 2] + rates[len(rates) // 2]) / 2
        likely = sum(rate >= 0.5 for rate in rates)
        print(f"{mean:6.0%} {median:6.0%} {rates[0]:6.0%} {rates[-1]:6.0%} {likely:3}/{len(rates)}"
              f"  {party}", flush=True)
        if args.pairs:
            for pair, (wins, played, perks) in sorted(rows.items()):
                print(f"        {pair_name(pair):<16} {wins:3}/{played}  movement ranks {perks}")


if __name__ == "__main__":
    main()
