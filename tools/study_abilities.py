"""Measure focal ability use and paired win lift in the native class balance simulator."""

import argparse
import csv
import gzip
import itertools
from collections import defaultdict
from dataclasses import replace
from pathlib import Path

from study_class_balance import (ATTACKS, METRICS, PAIR_COUNT, POLICIES, REFERENCE, Build,
                                 Member, campaign_cases, execute, gear_for, load_calibration,
                                 standard_member, synthetic_cases, tokens)

ABILITY_NAMES = (
    ('Power Strike', 'Opening Shot', 'Driving Thrust', 'Crushing Bash', 'Wound Hunter',
     'Crescent Cut', 'Siphon', 'Spring Blow', 'Pincer Strike', 'Detonation'),
    ('Breach Cut', 'Split Shot', 'Hooking Thrust', 'Wall Slam', 'Feeding Frenzy',
     'Whirlwind', 'Life Channel', 'Backsweep', 'Combined Arms', 'Implosion'),
)
FOCAL = tuple(f'{kind}_{metric}' for kind in ('starter', 'signature')
              for metric in ('position', 'legal', 'uses'))
TRIALS = ('complete', 'no_starter', 'no_signature')
COMPANIONS = ((REFERENCE, 26, 49), (0, 31, 28), (23, 19, 11), (46, 4, 32), (REFERENCE, 8, 21))
CONTEXT = ('level', 'size', 'pair', 'movement_rank', 'attack_rank', 'ap', 'formation', 'suite',
           'matchup', 'field', 'enemies', 'roster', 'party_hp_pct', 'enemy_hp_pct', 'policy', 'seed')


def scenarios(seed, replicas, calibration, sizes):
    for level, size in itertools.product((3, 5, 8, 10), sizes):
        cases = itertools.chain(synthetic_cases(level, size, seed, replicas, calibration),
                                campaign_cases(level, seed, replicas))
        for case in cases:
            # All 50 focal builds see the same companions, terrain, equipment, and AP budget.
            campaign = case.suite == 'campaign'
            items = gear_for(level) if campaign else (-1, -1, -1)
            companions = tuple(replace(standard_member(pair, level), items=items) for pair in
                               COMPANIONS[case.seed % len(COMPANIONS)][:size - 1])
            ap = (2 if level == 3 else 3) if case.seed % 4 == 1 else -1
            formation = 2 if case.seed % 2 == 0 else 0
            for pair, policy in itertools.product(range(PAIR_COUNT), POLICIES):
                attack_rank = min(4, level // 2)
                if case.seed % 2:
                    attack_rank = standard_member(pair, level).attack_rank
                movement_rank = level // 2 - attack_rank
                member = Member(pair, level, movement_rank, attack_rank, items)
                build = Build('ability', (member, *companions), ap=ap, gear=campaign,
                              formation=formation)
                key = (level, size, pair, movement_rank, attack_rank, ap, formation, case.suite,
                       case.matchup, case.field, '+'.join(map(str, case.enemies)), build.row()[-1],
                       case.party_hp, case.enemy_hp, policy, case.seed)
                yield key, build, case, policy


def simulate(args):
    calibration = load_calibration(args.calibration)
    target = args.output / 'battles.csv.gz'
    temporary = target.with_suffix('.tmp')
    lines, descriptors = [], []
    with gzip.open(temporary, 'wt', newline='', compresslevel=2) as stream:
        writer = csv.writer(stream)
        writer.writerow((*CONTEXT, 'trial', *METRICS, *FOCAL))
        count = 0

        def flush():
            nonlocal count
            for i, result in enumerate(execute(args.binary, lines, len(FOCAL))):
                if result[:2] != (i, descriptors[i][-2]):
                    raise ValueError('simulation returned the wrong case')
                writer.writerow((*descriptors[i], *result[2:]))
            count += len(lines)
            lines.clear()
            descriptors.clear()
            print(f'{count:,} battles', flush=True)

        for key, build, case, policy in scenarios(args.seed, args.replicas, calibration, args.sizes):
            for i, trial in enumerate(TRIALS[:2] if build.stage == 3 else TRIALS):
                variant = replace(build, specials=2 + i)
                lines.append(tokens(len(lines), variant, case, policy, args.nodes, args.depth, 2))
                descriptors.append((*key, trial))
            if len(lines) >= args.batch:
                flush()
        if lines:
            flush()
    temporary.replace(target)
    return target


def value(row, field):
    return int(row[field])


def percent(num, denom):
    return round(100 * num / denom, 3) if denom else ''


def summarize(path, output):
    abilities, classes = defaultdict(lambda: [0] * 10), defaultdict(lambda: [0, 0, 0])
    with gzip.open(path, 'rt', newline='') as stream:
        rows = csv.DictReader(stream)
        for _, group in itertools.groupby(rows, lambda row: tuple(row[k] for k in CONTEXT)):
            trials = {row['trial']: row for row in group}
            complete = trials['complete']
            level, size, pair = (value(complete, field) for field in ('level', 'size', 'pair'))
            attack = ATTACKS[pair % len(ATTACKS)]
            suite, policy = complete['suite'], value(complete, 'policy')
            win = value(complete, 'win')
            for key in (('all', 0, 0, -1), (suite, 0, 0, -1), (suite, level, size, -1),
                        (suite, 0, size, policy)):
                total = classes[(*key, attack)]
                total[0] += 1
                total[1] += win
                total[2] += value(complete, 'turns')
            for kind, trial in enumerate(TRIALS[1:]):
                if trial not in trials:
                    continue
                masked = trials[trial]
                name = ABILITY_NAMES[kind][pair % len(ATTACKS)]
                prefix = 'starter' if kind == 0 else 'signature'
                position, legal, uses = (value(complete, f'{prefix}_{metric}')
                                         for metric in ('position', 'legal', 'uses'))
                delta = win - value(masked, 'win')
                for key in (('all', 0, 0, -1), (suite, 0, 0, -1), ('all', 0, size, -1),
                            (suite, level, size, -1), (suite, 0, size, policy),
                            (complete['matchup'], 0, size, -1)):
                    rates = abilities[(*key, attack, name, prefix)]
                    for i, n in enumerate((1, position > 0, legal > 0, uses > 0, position,
                                          legal, uses, win, delta > 0, delta < 0)):
                        rates[i] += n
    with (output / 'ability-rates.csv').open('w', newline='') as stream:
        writer = csv.writer(stream)
        writer.writerow(('suite', 'level', 'size', 'policy', 'attack', 'ability', 'kind', 'battles',
                         'positional_battles_pct', 'legal_battles_pct', 'used_battles_pct',
                         'positional_turns', 'legal_turns', 'uses', 'used_legal_turns_pct',
                         'win_pct', 'win_gains', 'win_losses', 'win_lift_pp'))
        for key, (n, p_battles, l_battles, u_battles, pos, legal, used, wins, gains, losses) in sorted(
                abilities.items()):
            writer.writerow((*key, n, percent(p_battles, n), percent(l_battles, n),
                             percent(u_battles, n), pos, legal, used, percent(used, legal),
                             percent(wins, n), gains, losses, percent(gains - losses, n)))
    with (output / 'class-rates.csv').open('w', newline='') as stream:
        writer = csv.writer(stream)
        writer.writerow(('suite', 'level', 'size', 'policy', 'attack', 'battles', 'win_pct',
                         'turns_per_battle'))
        for key, (n, wins, turns) in sorted(classes.items()):
            writer.writerow((*key, n, percent(wins, n), round(turns / n, 3)))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--binary', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--calibration', type=Path, required=True)
    parser.add_argument('--seed', type=int, default=940_000)
    parser.add_argument('--replicas', type=int, default=2)
    parser.add_argument('--sizes', type=int, choices=(1, 2, 3, 4), nargs='+', default=(1, 2, 3))
    parser.add_argument('--nodes', type=int, default=320)
    parser.add_argument('--depth', type=int, default=4)
    parser.add_argument('--batch', type=int, default=3000)
    args = parser.parse_args()
    args.binary = args.binary.resolve()
    args.output.mkdir(parents=True, exist_ok=True)
    summarize(simulate(args), args.output)


if __name__ == '__main__':
    main()
