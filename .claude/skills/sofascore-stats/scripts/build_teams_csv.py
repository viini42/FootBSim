"""Builds season totals per team from Sofascore round and match-statistics JSONs.

Usage (from the project root):
    python3 -I .claude/skills/sofascore-stats/scripts/build_teams_csv.py <rounds dir> <stats dir> <reference csv> <output csv> <league offset>
e.g.
    python3 -I .claude/skills/sofascore-stats/scripts/build_teams_csv.py matches/rounds matches/stats data/teams_a_b_c.csv data/teams_a_2026.csv 0
    python3 -I .claude/skills/sofascore-stats/scripts/build_teams_csv.py matches/serie_b/rounds matches/serie_b/stats data/teams_a_b_c.csv \
        data/teams_b_2026.csv -8
    python3 -I .claude/skills/sofascore-stats/scripts/build_teams_csv.py matches/serie_c/rounds matches/serie_c/stats data/teams_a_b_c.csv \
        data/teams_c_2026.csv -16

<rounds dir> holds <round>.json event lists, <stats dir> holds <event id>.json statistics.
The first 21 columns match teams_a_b_c.csv; extra columns follow. The team stats tool reads
columns by header name and also needs expected_goals and expected_goals_against. City/state/region come from the reference CSV; league_offset is the last
argument (0 for Série A, -8 for Série B, -16 for Série C, as in teams_a_b_c.csv).
"""
import csv
import json
import pathlib
import sys
from collections import defaultdict

# Sofascore team name -> name used in teams_a_b_c.csv
NAME_MAP = {
    'Athletico': 'Athletico-PR',
    'Atlético Mineiro': 'Atlético-MG',
    'Red Bull Bragantino': 'Bragantino',
    'Vitória': 'EC Vitória',
    'América Mineiro': 'América-MG',
    'Atlético Goianiense': 'Atlético-GO',
    'Ceará': 'Ceará SC',
    'Grêmio Novorizontino': 'Novorizontino',
    'Vila Nova FC': 'Vila Nova',
    'AO Itabaiana': 'Itabaiana',
    'Amazonas FC': 'Amazonas',
    'Anápolis FC': 'Anápolis',
    'Maringá FC': 'Maringá',
    'Paysandu SC': 'Paysandu',
    'Ypiranga FC': 'Ypiranga',
    'Barra FC': 'Barra',
    'Maranhão AC': 'Maranhão',
}

# Teams missing from teams_a_b_c.csv (it predates their arrival in these divisions).
EXTRA_PLACES = {
    'Barra': {'city': 'Balneário Camboriú', 'state': 'SC', 'region': 'South'},
    'Inter de Limeira': {'city': 'Limeira', 'state': 'SP', 'region': 'Southeast'},
    'Maranhão': {'city': 'São Luís', 'state': 'MA', 'region': 'Northeast'},
    'Santa Cruz': {'city': 'Recife', 'state': 'PE', 'region': 'Northeast'},
}

# Sofascore omits a counting stat when it is zero, so a missing key counts as 0.
COUNT_KEYS = {
    'shots': 'totalShotsOnGoal',
    'shots_on_target': 'shotsOnGoal',
    'passes': 'passes',
    'accurate_passes': 'accuratePasses',
    'fouls': 'fouls',
    'corners': 'cornerKicks',
    'yellow_cards': 'yellowCards',
    'red_cards': 'redCards',
    'big_chances': 'bigChanceCreated',
    'shots_inside_box': 'totalShotsInsideBox',
    'offsides': 'offsides',
    'tackles': 'totalTackle',
    'interceptions': 'interceptionWon',
    'clearances': 'totalClearance',
    'saves': 'goalkeeperSaves',
}
CARD_KEYS = ('yellow_cards', 'red_cards')
# Stats given as won/total; both parts are summed.
RATIO_KEYS = {
    'ground_duels': 'groundDuelsPercentage',
    'aerial_duels': 'aerialDuelsPercentage',
}

BASE_COLUMNS = [
    'name', 'matches', 'wins', 'draws', 'losses', 'goals_for', 'goals_against', 'shots',
    'shots_on_target', 'shots_against', 'shots_on_target_against', 'possession_pct',
    'pass_accuracy_pct', 'fouls', 'corners', 'yellow_cards', 'red_cards', 'league_offset', 'city',
    'state', 'region',
]
EXTRA_COLUMNS = [
    'points', 'clean_sheets', 'expected_goals', 'expected_goals_against', 'big_chances',
    'big_chances_against', 'shots_inside_box', 'offsides', 'tackles', 'interceptions',
    'clearances', 'saves', 'duels_won_pct', 'aerial_duels_won_pct',
]


def match_stats(path: pathlib.Path) -> dict:
    """Returns {key: (home item, away item)} for the full-match period, first occurrence wins."""
    items = {}
    for period in json.loads(path.read_text(encoding='utf-8'))['statistics']:
        if period['period'] != 'ALL':
            continue
        for group in period['groups']:
            for item in group['statisticsItems']:
                items.setdefault(item['key'], item)
    return items


def side_values(items: dict, side: str) -> dict:
    """Extracts one team's numbers ('home' or 'away') from a match's statistics items."""
    values = {name: items[key][f'{side}Value'] if key in items else 0
              for name, key in COUNT_KEYS.items()}
    values['possession'] = items['ballPossession'][f'{side}Value']
    values['xg'] = items['expectedGoals'][f'{side}Value']
    for name, key in RATIO_KEYS.items():
        values[f'{name}_won'] = items[key][f'{side}Value'] if key in items else 0
        values[f'{name}_total'] = items[key][f'{side}Total'] if key in items else 0
    return values


def load_events(rounds_dir: pathlib.Path) -> list:
    events = {}
    for path in sorted(rounds_dir.glob('*.json')):
        for event in json.loads(path.read_text(encoding='utf-8'))['events']:
            # Série C lists its later group stage ("..., Group B") under the same round numbers.
            if event['status']['type'] == 'finished' and ', Group ' not in event['tournament']['name']:
                events[event['id']] = event
    return list(events.values())


def accumulate(events: list, stats_dir: pathlib.Path) -> dict:
    teams = defaultdict(lambda: defaultdict(float))
    for event in events:
        items = match_stats(stats_dir / f'{event["id"]}.json')
        home_goals, away_goals = event['homeScore']['current'], event['awayScore']['current']
        sides = (
            ('home', event['homeTeam']['name'], home_goals, away_goals, 'away'),
            ('away', event['awayTeam']['name'], away_goals, home_goals, 'home'),
        )
        # Some lower-division matches only have cards; their other stats are scaled in to_row.
        detailed = 'ballPossession' in items
        for side, name, scored, conceded, other in sides:
            t = teams[NAME_MAP.get(name, name)]
            t['matches'] += 1
            t['wins'] += scored > conceded
            t['draws'] += scored == conceded
            t['losses'] += scored < conceded
            t['goals_for'] += scored
            t['goals_against'] += conceded
            t['clean_sheets'] += conceded == 0
            for card in CARD_KEYS:
                t[card] += items[COUNT_KEYS[card]][f'{side}Value'] if COUNT_KEYS[card] in items else 0
            if not detailed:
                continue
            own, opp = side_values(items, side), side_values(items, other)
            t['detailed_matches'] += 1
            for key, value in own.items():
                if key not in CARD_KEYS:
                    t[key] += value
            t['shots_against'] += opp['shots']
            t['shots_on_target_against'] += opp['shots_on_target']
            t['xg_against'] += opp['xg']
            t['big_chances_against'] += opp['big_chances']
    return teams


def pct(part: float, whole: float) -> str:
    return f'{100 * part / whole:.1f}' if whole else '0.0'


def to_row(name: str, t: dict, place: dict, league_offset: str) -> list:
    duels_won = t['ground_duels_won'] + t['aerial_duels_won']
    duels_total = t['ground_duels_total'] + t['aerial_duels_total']
    # Stats other than results and cards are extrapolated from the matches that have them.
    scale = t['matches'] / t['detailed_matches']
    as_int = lambda key: str(int(t[key]))  # noqa: E731
    scaled = lambda key: str(round(t[key] * scale))  # noqa: E731
    return [
        name, as_int('matches'), as_int('wins'), as_int('draws'), as_int('losses'),
        as_int('goals_for'), as_int('goals_against'), scaled('shots'), scaled('shots_on_target'),
        scaled('shots_against'), scaled('shots_on_target_against'),
        f'{t["possession"] / t["detailed_matches"]:.1f}', pct(t['accurate_passes'], t['passes']),
        scaled('fouls'), scaled('corners'), as_int('yellow_cards'), as_int('red_cards'),
        league_offset, place['city'], place['state'], place['region'],
        str(int(3 * t['wins'] + t['draws'])), as_int('clean_sheets'),
        f'{t["xg"] * scale:.2f}', f'{t["xg_against"] * scale:.2f}', scaled('big_chances'),
        scaled('big_chances_against'), scaled('shots_inside_box'), scaled('offsides'),
        scaled('tackles'), scaled('interceptions'), scaled('clearances'), scaled('saves'),
        pct(duels_won, duels_total), pct(t['aerial_duels_won'], t['aerial_duels_total']),
    ]


def main():
    if len(sys.argv) != 6:
        sys.exit(__doc__)
    rounds_dir, stats_dir, reference, output = map(pathlib.Path, sys.argv[1:5])
    league_offset = str(int(sys.argv[5]))
    with reference.open(encoding='utf-8', newline='') as f:
        places = EXTRA_PLACES | {row['name']: row for row in csv.DictReader(f)}

    events = load_events(rounds_dir)
    missing = [e['id'] for e in events if not (stats_dir / f'{e["id"]}.json').exists()]
    if missing:
        sys.exit(f'missing statistics for events: {missing}')
    teams = accumulate(events, stats_dir)
    unknown = sorted(set(teams) - set(places))
    if unknown:
        sys.exit(f'teams not in {reference}: {unknown} (add them to NAME_MAP or EXTRA_PLACES)')

    with output.open('w', encoding='utf-8', newline='') as f:
        writer = csv.writer(f, lineterminator='\n')
        writer.writerow(BASE_COLUMNS + EXTRA_COLUMNS)
        for name in sorted(teams):
            writer.writerow(to_row(name, teams[name], places[name], league_offset))
    print(f'{len(events)} matches, {len(teams)} teams -> {output}')


if __name__ == '__main__':
    main()
