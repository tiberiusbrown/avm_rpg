"""Run paired native battles for classes, perk ranks, abilities and party lineups.

Build rpg_balance_sim in RelWithDebInfo, then run this tool with --build and --output
pointing inside the AVM build directory. Keep the same --seed across rule changes
to reuse the reference calibration and compare identical battles.
"""

import argparse
import csv
import gzip
import itertools
import subprocess
from collections import defaultdict
from dataclasses import astuple, dataclass
from pathlib import Path

from simulate_balance import ATTACKS, MOVEMENTS, pair_name

PAIR_COUNT = len(MOVEMENTS) * len(ATTACKS)
REFERENCE = 22  # Charge/Reach, Garrick's class pair.
POLICIES = (0, 1)  # Live score weights and balanced HP/AP weights.
CAMPAIGN_FIELDS = (0, 1, 2)
HOUSE_FIELDS = (9, 10, 11)
SYNTHETIC = (
    ('duel', (1, 9, 10), (0, 8, 7, 14)),
    ('firing_lane', (0, 3, 6), (4, 11, 11, 15)),
    ('obstacles', (2, 5, 7), (2, 3, 12, 12)),
    ('cluster', (0, 6, 11), (6, 4, 10, 13)),
)
# Enemy IDs from battle.h. Each late pool is a subset of the authored wilderness encounters.
CAMPAIGN = (
    (('rat', HOUSE_FIELDS, (6,)),),
    (('clearing', CAMPAIGN_FIELDS, (2, 6)), ('tower', CAMPAIGN_FIELDS, (4, 2))),
    (('road_wolf', CAMPAIGN_FIELDS, (0,)), ('road_snake', CAMPAIGN_FIELDS, (8,)),
     ('road_slime', CAMPAIGN_FIELDS, (9,)), ('guardian', CAMPAIGN_FIELDS, (14,))),
    (('ridge', CAMPAIGN_FIELDS, (1, 7)), ('quarry', CAMPAIGN_FIELDS, (1, 11)),
     ('lowlands', CAMPAIGN_FIELDS, (13, 9, 6)), ('crag', CAMPAIGN_FIELDS, (4, 10, 2))),
)
ITEM_NONE = (-1, -1, -1)
CAMPAIGN_GEAR = (1, 13, 24)  # Hunter's Blade, Leather Jerkin, Moon Shard.
METRICS = ('win', 'turns', 'starting_hp', 'party_hp', 'enemy_hp', 'survivors', 'ap_spent',
           'damage', 'attacks', 'engagements', 'starter_turns', 'signature_turns', 'starters',
           'signatures', 'movement_perk_effects', 'attack_perk_effects', 'slot0', 'slot1',
           'slot2', 'slot3')


@dataclass(frozen=True)
class Member:
    pair: int
    level: int
    movement_rank: int = 0
    attack_rank: int = 0
    items: tuple = ITEM_NONE

    def tokens(self):
        return (*astuple(self)[:4], *self.items)


@dataclass(frozen=True)
class Build:
    cohort: str
    members: tuple
    specials: int = 2
    ap: int = -1
    gear: bool = False
    formation: int = 0

    @property
    def stage(self):
        return self.members[0].level

    def row(self):
        return (self.cohort, self.stage, self.specials, self.ap, int(self.gear), self.formation,
                '+'.join(f'{m.pair}/{m.level}/{m.movement_rank}/{m.attack_rank}'
                         for m in self.members))


@dataclass(frozen=True)
class Case:
    suite: str
    matchup: str
    field: int
    enemies: tuple
    seed: int
    party_hp: int = 100
    enemy_hp: int = 100


def legal_ranks(level):
    return [(m, a) for m in range(5) for a in range(5) if m + a <= level // 2]


def standard_member(pair, level):
    movement = level // 4
    return Member(pair, level, movement, level // 2 - movement)


def gear_for(level):
    return tuple(item if level >= unlock else -1
                 for item, unlock in zip(CAMPAIGN_GEAR, (3, 3, 4), strict=True))


def bands(level):
    return 0 if level <= 2 else 1 if level <= 4 else 2 if level <= 7 else 3


def campaign_cases(level, seed, replicas):
    tier = 0 if level == 1 else 1 if level <= 3 else 2 if level <= 5 else 3
    for group, (label, fields, enemies) in enumerate(CAMPAIGN[tier]):
        for i in range(replicas):
            roll = seed + 1103 * level + 1009 * group + i
            yield Case('campaign', label, fields[(roll + i) % len(fields)], enemies, roll)


def synthetic_cases(level, size, seed, replicas, calibration):
    for group, (name, fields, deck) in enumerate(SYNTHETIC):
        tier = bands(level)
        count = min(4, size + (name == 'cluster'))
        # A cluster of small opponents gives splash classes a target even early in the game.
        enemies = (deck[tier],) if count == 1 else (
            deck[tier], *(SYNTHETIC[(group + i) % len(SYNTHETIC)][2][max(0, tier - 1)]
                           if name != 'cluster' else (6, 2, 9)[i - 1]
                           for i in range(1, count)))
        party_hp, enemy_hp = calibration.get((level, size, name), (100, 100))
        for i in range(replicas):
            roll = seed + 1303 * level + 3191 * size + 1013 * group + i
            yield Case('synthetic', name, fields[(roll + i) % len(fields)], enemies, roll,
                       party_hp, enemy_hp)


def tokens(job, build, case, policy, nodes, depth, telemetry):
    options = (job, case.seed, case.field, len(build.members), len(case.enemies), case.party_hp,
               case.enemy_hp, build.ap, policy, build.specials, depth, build.formation, nodes,
               int(telemetry))
    return ' '.join(map(str, (*options, *case.enemies,
                              *(x for member in build.members for x in member.tokens()))))


def execute(binary, lines, extra_metrics=0):
    process = subprocess.run([binary, '--study'], input='\n'.join(lines) + '\n', text=True,
                             capture_output=True, check=False)
    if process.returncode:
        raise RuntimeError(process.stderr.strip() or f'simulator exited {process.returncode}')
    rows = [tuple(map(int, row.split())) for row in process.stdout.splitlines()]
    width = len(METRICS) + extra_metrics + 2
    if len(rows) != len(lines) or any(len(row) != width for row in rows):
        raise ValueError('incomplete simulator output')
    return rows


def calibrate(binary, path, seed):
    # Estimate difficulty with the same five reference builds for every stratum, on pilot seeds.
    # The sign picks which side's starting HP is reduced. Keep enemies, levels, and AP fixed.
    pairs = (0, 11, REFERENCE, 33, 49)
    checkpoints = tuple(range(1, 11))
    calibration = {}
    lines, keys = [], []
    handicaps = (-60, -40, -20, 0, 20, 40, 60, 75)
    for size in range(1, 5):
        for level in checkpoints if size == 1 else (3, 5, 8, 10):
            cases = list(synthetic_cases(level, size, seed + 900_000, 4, {}))
            for case, handicap, policy in itertools.product(cases, handicaps, POLICIES):
                ref = pairs[case.seed % len(pairs)]
                roster = (standard_member(ref, level),) + tuple(
                    standard_member(REFERENCE, level) for _ in range(size - 1))
                key = (level, size, case.matchup)
                adjusted = Case(case.suite, case.matchup, case.field, case.enemies, case.seed,
                                100 - max(0, handicap), 100 + min(0, handicap))
                lines.append(tokens(len(lines), Build('pilot', roster), adjusted,
                                    policy, 96, 3, False))
                keys.append((key, handicap))
    rates = defaultdict(list)
    for i, row in enumerate(execute(binary, lines)):
        assert row[0] == i
        rates[keys[i]].append(row[2])
    for key, handicap in rates:
        trial = rates[key, handicap]
        win_rate = sum(trial) / len(trial)
        metric = (abs(win_rate - .5), abs(handicap))
        if key not in calibration or metric < calibration[key][0]:
            calibration[key] = metric, handicap, win_rate
    with path.open('w', newline='') as stream:
        writer = csv.writer(stream)
        writer.writerow(('level', 'size', 'matchup', 'party_hp', 'enemy_hp', 'pilot_win_rate'))
        for key, (_, handicap, rate) in sorted(calibration.items()):
            writer.writerow((*key, 100 - max(0, handicap), 100 + min(0, handicap), rate))


def load_calibration(path):
    with path.open(newline='') as stream:
        return {(int(row['level']), int(row['size']), row['matchup']):
                (int(row['party_hp']), int(row['enemy_hp'])) for row in csv.DictReader(stream)}


def solo_builds():
    for level in range(1, 11):
        for pair in range(PAIR_COUNT):
            for m, a in legal_ranks(level):
                members = (Member(pair, level, m, a),)
                yield Build('solo', members)
                if level in (3, 5):
                    yield Build('unlock', members, 0)
                    yield Build('unlock', members, 1, 2)
                    if level == 5:
                        yield Build('unlock', members, 1)
                        yield Build('unlock', members, 2, 3)
                if level in (3, 5, 8, 10) and (m, a) == (
                        standard_member(pair, level).movement_rank,
                        standard_member(pair, level).attack_rank):
                    yield Build('gear', (Member(pair, level, m, a, gear_for(level)),), gear=True)
                    yield Build('depleted', members, ap=0)


def covered_rosters(size):
    """Cover all unordered pairs, including the same class on two slots."""
    remaining = set(itertools.combinations_with_replacement(range(PAIR_COUNT), 2))
    rosters = []
    while remaining:
        roster = min(remaining)
        while len(roster) < size:
            def benefit(member):
                return len({tuple(sorted((old, member))) for old in roster} & remaining)
            member = min(range(PAIR_COUNT), key=lambda m: (-benefit(m), roster.count(m), m))
            roster = (*roster, member)
        remaining.difference_update(tuple(sorted(p)) for p in itertools.combinations(roster, 2))
        rosters.append(tuple(sorted(roster)))
    return rosters


def party_builds():
    triples, quads = covered_rosters(3), covered_rosters(4)
    for level in (3, 5, 8):
        for pair in range(PAIR_COUNT):
            first = standard_member(pair, level)
            first = Member(first.pair, first.level, first.movement_rank, first.attack_rank,
                           gear_for(level))
            yield Build('garrick', (first, standard_member(REFERENCE, max(1, level - 2))),
                        gear=True)
        for first, second in itertools.product(range(PAIR_COUNT), repeat=2):
            yield Build('duo', (standard_member(first, level), standard_member(second, level)))
        for size, rosters in ((3, triples), (4, quads)):
            for roster in rosters:
                yield Build(f'party{size}', tuple(standard_member(pair, level) for pair in roster))


def confirm_builds():
    # Confirm the complete class charts at four milestones, including movement- and
    # attack-heavy allocations. Compare legal formation optimization to random deployment.
    for level, pair in itertools.product((1, 3, 5, 8, 10), range(PAIR_COUNT)):
        ranks = {(0, 0)} if level == 1 else {
            (max(0, level // 2 - 4), min(4, level // 2)),
            (min(4, level // 2), max(0, level // 2 - 4)),
        }
        for m, a in sorted(ranks):
            members = (Member(pair, level, m, a),)
            yield Build('confirm', members)
            if level in (3, 5, 8):
                yield Build('formation', members, formation=2)
    for level, pair in itertools.product((3, 5, 8), range(PAIR_COUNT)):
        yield Build('garrick', (standard_member(pair, level),
                               standard_member(REFERENCE, max(1, level - 2))))


def anchor_builds():
    for level, pair in itertools.product(range(1, 11), range(PAIR_COUNT)):
        yield Build('anchor', (standard_member(pair, level),))


def shortlist_builds(path):
    # Carry high performers, middle performers, and every class into the fresh-seed run.
    rates = defaultdict(lambda: defaultdict(list))
    with path.open(newline='') as stream:
        for row in csv.DictReader(stream):
            cohort = row['cohort']
            if cohort in ('duo', 'party3', 'party4') and row['suite'] == 'synthetic':
                roster = tuple(int(m.split('/')[0]) for m in row['roster'].split('+'))
                rates[cohort, int(row['level'])][roster].append(float(row['mean_win']))

    for (cohort, level), group in sorted(rates.items()):
        ranked = sorted(group, key=lambda r: (-sum(group[r]) / len(group[r]), r))
        middle = len(ranked) // 2
        selected = set(ranked[:6] + ranked[middle - 2:middle + 2])
        for width, class_of in ((5, lambda p: p // len(ATTACKS)), (10, lambda p: p % len(ATTACKS))):
            for cls in range(width):
                selected.add(next(r for r in ranked if any(class_of(p) == cls for p in r)))
        for roster in sorted(selected):
            yield Build(cohort + '_finalist', tuple(standard_member(p, level) for p in roster))
            if level >= 8:
                yield Build(cohort + '_finalist', tuple(Member(p, level, 4, 0) for p in roster))
                yield Build(cohort + '_finalist', tuple(Member(p, level, 0, 4) for p in roster))

    # Sample four-way swaps with explicit perk allocations. The slot's ranks stay fixed through
    # all four versions, so the two swapped pairs are the only inputs that change.
    probes = ((5, 8, 20, (0, 2), (1, 1)),    # Flank and a charging Strike ally
              (8, 2, 0, (0, 4), (4, 0)),    # Through the Ranks through a Step frontliner
              (8, 45, 8, (0, 4), (0, 4)),  # Crosscut/Corner Sweep with Flank
              (8, 49, 23, (0, 4), (4, 0)), # Blast and enemy displacement
              (8, 6, 0, (0, 4), (4, 0)))   # Drain with a damage-absorbing frontliner
    seen = set()
    for level, a, b, ranks_a, ranks_b in probes:
        for first, second in itertools.product((a, REFERENCE), (b, REFERENCE)):
            build = Build('synergy', (Member(first, level, *ranks_a),
                                      Member(second, level, *ranks_b)))
            if build not in seen:
                seen.add(build)
                yield build


def output_rows(args, calibration, builds):
    header = ('build', 'cohort', 'level', 'specials', 'ap', 'gear', 'formation', 'roster',
              'suite', 'matchup', 'field', 'enemies', 'policy', 'seed', *METRICS)
    batches = 0
    target = args.output / f'{args.phase}.csv.gz'
    temporary = target.with_suffix('.tmp')
    with gzip.open(temporary, 'wt', newline='', compresslevel=2) as stream:
        writer = csv.writer(stream)
        writer.writerow(header)
        lines, descriptors = [], []

        def flush():
            nonlocal batches
            for i, result in enumerate(execute(args.binary, lines)):
                if result[0] != i or result[1] != descriptors[i][-1]:
                    raise ValueError('simulation returned the wrong case')
                writer.writerow((*descriptors[i], *result[2:]))
            lines.clear()
            descriptors.clear()
            batches += 1
            if batches % 10 == 0:
                print(f'{args.phase} {batches * args.batch:,} battles', flush=True)

        for i, build in enumerate(builds):
            size = len(build.members)
            arena_stage = 5 if build.cohort == 'anchor' else build.stage
            cases = list(synthetic_cases(arena_stage, size, args.seed, args.replicas, calibration))
            if (size == 1 and build.cohort != 'anchor') or build.cohort == 'garrick':
                cases.extend(campaign_cases(build.stage, args.seed, args.replicas))
            for case, policy in itertools.product(cases, POLICIES):
                lines.append(tokens(len(lines), build, case, policy, args.nodes, args.depth,
                                    args.trace_perks))
                descriptors.append((i, *build.row(), case.suite, case.matchup, case.field,
                                    '+'.join(map(str, case.enemies)), policy, case.seed))
                if len(lines) == args.batch:
                    flush()
        if lines:
            flush()
    temporary.replace(target)
    return target


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--build', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--calibration', type=Path)
    parser.add_argument('--phase', choices=('solo', 'parties', 'confirm', 'anchors', 'shortlist'),
                        default='solo')
    parser.add_argument('--shortlist-from', type=Path)
    parser.add_argument('--nodes', type=int, default=96)
    parser.add_argument('--depth', type=int, default=3)
    parser.add_argument('--seed', type=int, default=220_000)
    parser.add_argument('--replicas', type=int, default=1)
    parser.add_argument('--batch', type=int, default=1000)
    parser.add_argument('--trace-perks', action='store_true')
    args = parser.parse_args()
    args.binary = args.build.resolve() / 'rpg_balance_sim'
    if not args.binary.exists():
        args.binary = args.binary.with_suffix('.exe')
    args.output.mkdir(parents=True, exist_ok=True)
    fixed = args.calibration or args.output / 'calibration.csv'
    if not fixed.exists():
        if args.calibration:
            parser.error('the supplied calibration does not exist')
        calibrate(args.binary, fixed, args.seed)
    calibration = load_calibration(fixed)
    builds = {'solo': solo_builds, 'parties': party_builds, 'confirm': confirm_builds,
              'anchors': anchor_builds}
    if args.phase == 'shortlist':
        if not args.shortlist_from:
            parser.error('--phase shortlist requires --shortlist-from with a parties build-rates.csv')
        trials = shortlist_builds(args.shortlist_from)
    else:
        trials = builds[args.phase]()
    print(output_rows(args, calibration, trials), flush=True)


if __name__ == '__main__':
    main()
