"""Summarize the paired runs from study_class_balance.py."""

import argparse
import csv
import gzip
import itertools
import math
from collections import defaultdict
from pathlib import Path
from typing import NamedTuple

from study_class_balance import ATTACKS, METRICS, MOVEMENTS, REFERENCE, pair_name, standard_member

DESCRIPTORS = ('cohort', 'level', 'specials', 'ap', 'gear', 'formation', 'roster')
MATCHUP = ('suite', 'matchup', 'field', 'enemies', 'policy', 'seed')


class Build(NamedTuple):
    cohort: str
    level: int
    specials: int
    ap: int
    gear: int
    formation: int
    roster: tuple

    @classmethod
    def from_row(cls, row):
        return cls(row['cohort'], *(int(row[k]) for k in DESCRIPTORS[1:-1]),
                   tuple(tuple(map(int, unit.split('/'))) for unit in row['roster'].split('+')))

    def with_member(self, slot, member):
        roster = list(self.roster)
        roster[slot] = member
        return self._replace(roster=tuple(roster))

    def description(self):
        return (*self[:-1], '+'.join('/'.join(map(str, unit)) for unit in self.roster))


class Stats:
    def __init__(self):
        self.count = 0
        self.sums = [0 for _ in METRICS]
        self.wins = 0

    def add(self, values):
        self.wins |= values[0] << self.count
        self.count += 1
        for i, v in enumerate(values):
            self.sums[i] += v

    def output(self):
        return (self.count, *(round(v / self.count, 6) for v in self.sums))


def raw_rows(path):
    with gzip.open(path, 'rt', newline='') as stream:
        yield from csv.DictReader(stream)


def write(path, header, rows):
    with path.open('w', newline='') as stream:
        writer = csv.writer(stream)
        writer.writerow(header)
        writer.writerows(rows)


def collect(path):
    by_build, by_class, by_matchup = defaultdict(Stats), defaultdict(Stats), defaultdict(Stats)
    for _, group in itertools.groupby(raw_rows(path), key=lambda row: row['build']):
        group = iter(group)
        first = next(group)
        build = Build.from_row(first)
        pair, level, m, a = build.roster[0]
        unit = standard_member(pair, level)
        allocation = 'spent' if m + a == level // 2 else 'banked'
        standard = (m, a) == (unit.movement_rank, unit.attack_rank)
        classes = ('movement', MOVEMENTS[pair // len(ATTACKS)]), ('attack', ATTACKS[pair % len(ATTACKS)])
        for row in itertools.chain((first,), group):
            values = tuple(int(row[k]) for k in METRICS)
            suite, policy = row['suite'], row['policy']
            for bucket in ('all', suite):
                by_build[build, bucket, policy].add(values)
                if build.cohort not in ('solo', 'confirm', 'garrick', 'formation', 'anchor'):
                    continue
                allocations = ('all', allocation, 'standard') if standard else ('all', allocation)
                for label, name in classes:
                    for split in allocations:
                        by_class[build.cohort, level, bucket, policy, split, label, name].add(values)
                    if allocation == 'spent':
                        if bucket == suite:
                            by_matchup[build.cohort, level, suite, row['matchup'], policy, label,
                                       name].add(values)
    return by_build, by_class, by_matchup


def paired(before, after):
    if before.count != after.count:
        raise ValueError('incomparable battle counts')
    gained = (after.wins & ~before.wins).bit_count()
    lost = (before.wins & ~after.wins).bit_count()
    n = before.count
    delta = (gained - lost) / n
    # Each paired outcome difference is -1, 0, or 1.
    se = math.sqrt(max(0, (gained + lost) / n - delta * delta) / max(1, n - 1))
    return (n, gained, lost, round(delta, 6), round(se, 6),
            round((after.sums[1] - before.sums[1]) / n, 6),
            round((after.sums[3] - before.sums[3]) / n, 6))


def perk_deltas(builds):
    for (build, suite, policy), after in builds.items():
        if build.cohort != 'solo':
            continue
        pair, level, m, a = build.roster[0]
        for track, rank, old in (('movement', m, (pair, level, m - 1, a)),
                                 ('attack', a, (pair, level, m, a - 1))):
            if rank:
                before = builds[build.with_member(0, old), suite, policy]
                yield (*build.description(), suite, policy, track, rank, *paired(before, after))


def ability_deltas(builds):
    for (build, suite, policy), after in builds.items():
        if build.cohort != 'solo' or build.level not in (3, 5):
            continue
        normal = build._replace(cohort='unlock', specials=0)
        starters = build._replace(cohort='unlock', specials=1)
        if build.level == 3:
            yield (*build.description(), suite, policy, 'starter',
                   *paired(builds[normal, suite, policy], after))
        else:
            starter_stats = builds[starters, suite, policy]
            yield (*build.description(), suite, policy, 'starter',
                   *paired(builds[normal, suite, policy], starter_stats))
            yield (*build.description(), suite, policy, 'signature',
                   *paired(starter_stats, after))


def loadout_deltas(builds):
    for (build, suite, policy), after in builds.items():
        if build.cohort not in ('gear', 'depleted'):
            continue
        before = build._replace(cohort='solo', ap=-1, gear=0)
        yield (*build.description(), suite, policy, *paired(builds[before, suite, policy], after))


def duo_synergies(builds):
    for (build, suite, policy), both in builds.items():
        if build.cohort not in ('duo', 'synergy') or suite == 'all':
            continue
        a, b = build.roster
        reference_a = (REFERENCE, *a[1:])
        reference_b = (REFERENCE, *b[1:])
        first = builds[build.with_member(1, reference_b), suite, policy]
        second = builds[build.with_member(0, reference_a), suite, policy]
        base = builds[build._replace(roster=(reference_a, reference_b)), suite, policy]
        n = both.count
        rates = [stats.sums[0] / n for stats in (base, first, second, both)]
        paired_changes = [
            ((both.wins >> i) & 1) - ((first.wins >> i) & 1)
            - ((second.wins >> i) & 1) + ((base.wins >> i) & 1) for i in range(n)
        ]
        delta = sum(paired_changes) / n
        se = math.sqrt(sum((change - delta) ** 2 for change in paired_changes) / (n * max(n - 1, 1)))
        yield (build.cohort, build.level, pair_name(a[0]), pair_name(b[0]),
               f'{a[2]}/{a[3]}', f'{b[2]}/{b[3]}', suite, policy, n,
               *rates, round(delta, 6), round(se, 6))


def party_classes(builds):
    groups = defaultdict(lambda: [0, 0, 0])
    cohorts = ('duo', 'party3', 'party4', 'duo_finalist', 'party3_finalist', 'party4_finalist')
    for (build, suite, policy), stats in builds.items():
        if build.cohort not in cohorts:
            continue
        pairs = {member[0] for member in build.roster}
        for track, names in (
                ('movement', {MOVEMENTS[p // len(ATTACKS)] for p in pairs}),
                ('attack', {ATTACKS[p % len(ATTACKS)] for p in pairs})):
            for name in names:
                totals = groups[build.cohort, build.level, suite, policy, track, name]
                totals[0] += 1
                totals[1] += stats.count
                totals[2] += stats.sums[0]
    for key, (rosters, battles, wins) in sorted(groups.items()):
        yield (*key, rosters, battles, wins, round(wins / battles, 6))


def stage_profiles(classes):
    levels = defaultdict(lambda: defaultdict(list))
    for (cohort, level, suite, _, allocation, track, name), stats in classes.items():
        if allocation == 'spent':
            levels[cohort, suite, track, name][level].append(stats.sums[0] / stats.count)
    for key, results in sorted(levels.items()):
        by_level = {level: sum(rates) / len(rates) for level, rates in results.items()}
        bands = ([rate for level, rate in by_level.items() if low <= level <= high]
                 for low, high in ((1, 3), (4, 7), (8, 10), (1, 10)))
        yield (*key, '+'.join(map(str, sorted(by_level))),
               *(round(sum(rates) / len(rates), 6) if rates else '' for rates in bands))


PAIR_STATS = ('battles', 'wins_gained', 'wins_lost', 'win_delta', 'standard_error',
              'turn_delta', 'remaining_hp_delta')


def report(path, output):
    builds, classes, matchups = collect(path)
    measures = ('battles', *(f'mean_{name}' for name in METRICS))
    write(output / 'build-rates.csv', (*DESCRIPTORS, 'suite', 'policy', *measures),
          ((*b.description(), s, p, *stats.output()) for (b, s, p), stats in builds.items()))
    write(output / 'class-rates.csv',
          ('cohort', 'level', 'suite', 'policy', 'allocation', 'track', 'class', *measures),
          ((*k, *v.output()) for k, v in sorted(classes.items())))
    write(output / 'stage-profiles.csv',
          ('cohort', 'suite', 'track', 'class', 'levels', 'early', 'middle', 'late', 'overall'),
          stage_profiles(classes))
    write(output / 'matchup-rates.csv',
          ('cohort', 'level', 'suite', 'matchup', 'policy', 'track', 'class', *measures),
          ((*k, *v.output()) for k, v in sorted(matchups.items())))
    if any(key[0].cohort == 'solo' for key in builds):
        write(output / 'perk-deltas.csv', (*DESCRIPTORS, 'suite', 'policy', 'track', 'rank', *PAIR_STATS),
              perk_deltas(builds))
        write(output / 'ability-deltas.csv', (*DESCRIPTORS, 'suite', 'policy', 'ability', *PAIR_STATS),
              ability_deltas(builds))
        write(output / 'loadout-deltas.csv', (*DESCRIPTORS, 'suite', 'policy', *PAIR_STATS),
              loadout_deltas(builds))
    if any(key[0].cohort in ('duo', 'synergy') for key in builds):
        write(output / 'duo-synergy.csv',
              ('cohort', 'level', 'first', 'second', 'first_ranks', 'second_ranks',
               'suite', 'policy', 'battles', 'reference_win',
               'first_swap_win', 'second_swap_win', 'both_swaps_win', 'interaction', 'standard_error'),
              duo_synergies(builds))
        write(output / 'party-class-rates.csv',
              ('cohort', 'level', 'suite', 'policy', 'track', 'class', 'rosters', 'battles',
               'wins', 'win_rate'), party_classes(builds))


def compare(reference, candidate, output):
    # The two files have an identical case order. Compare the same seed before aggregating.
    bins = defaultdict(lambda: (Stats(), Stats()))
    for before, after in zip(raw_rows(reference), raw_rows(candidate), strict=True):
        if any(before[k] != after[k] for k in (*DESCRIPTORS, *MATCHUP)):
            raise ValueError('the simulations used different builds or cases')
        pair, *_ = map(int, before['roster'].split('+')[0].split('/'))
        labels = ('movement', MOVEMENTS[pair // len(ATTACKS)]), ('attack', ATTACKS[pair % len(ATTACKS)])
        for kind, name in (*labels, ('overall', 'all')):
            key = (before['cohort'], int(before['level']), before['suite'], before['policy'],
                   kind, name)
            a, b = bins[key]
            a.add(tuple(int(before[k]) for k in METRICS))
            b.add(tuple(int(after[k]) for k in METRICS))
    write(output, ('cohort', 'level', 'suite', 'policy', 'track', 'class', 'before_win',
                   'after_win', *PAIR_STATS),
          ((*k, a.sums[0] / a.count, b.sums[0] / b.count, *paired(a, b))
           for k, (a, b) in sorted(bins.items())))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('results', type=Path)
    parser.add_argument('output', type=Path)
    parser.add_argument('--reference', type=Path)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    report(args.results, args.output)
    if args.reference:
        compare(args.reference, args.results, args.output / 'changes.csv')


if __name__ == '__main__':
    main()
