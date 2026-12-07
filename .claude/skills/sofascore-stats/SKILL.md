---
name: sofascore-stats
description: Collect season team statistics from Sofascore (Brasileirão Série A/B/C or any league) into a teams CSV, by opening Sofascore API URLs in Zen browser and reading the JSON back from Zen's HTTP cache. Use when the user asks to get, scrape or update match/season stats from Sofascore, build a teams_<x>_<year>.csv, or turn Sofascore URLs or JSON into the data/ CSV format.
argument-hint: "<tournament page URL or division> [year]"
---

# Sofascore season stats

Scripts live in `.claude/skills/sofascore-stats/scripts/` (`$S` below). Run Python with `-I`.

| Script | Does |
|---|---|
| `sofascore.py round-urls / stats-urls` | builds API URL lists |
| `open_in_zen.sh <urls-file> [delay]` | opens a URL list in Zen, one tab per URL (default 0.1 s apart) |
| `sofascore.py cache-get / cache-rounds / cache-stats` | reads responses from Zen's cache into JSON files |
| `build_teams_csv.py` | sums the match JSONs into the per-team CSV |

## Why Zen + cache (don't retry the other ways)

Sofascore is behind Cloudflare. **curl, the web-fetch agent and headless Chromium
(`--dump-dom`) all fail**: 403 on the API, a JS-only shell page, or a "Verifying you are human"
CAPTCHA. The user's own Zen browser passes. So: open URLs in Zen, then read the JSON from Zen's
disk cache. Never try to get around the CAPTCHA/bot check (fake user agents, stolen cookies,
CAPTCHA solvers).

Opening hundreds of tabs is fine: 0.1 s apart worked for 380 stats URLs with no blocks. The
cache keeps responses after the tabs are closed.

## API URLs

```
https://www.sofascore.com/api/v1/unique-tournament/<tid>/seasons                       season ids
https://www.sofascore.com/api/v1/unique-tournament/<tid>/season/<sid>/rounds           round list
https://www.sofascore.com/api/v1/unique-tournament/<tid>/season/<sid>/events/round/<n> matches of a round
https://www.sofascore.com/api/v1/event/<event id>/statistics                           match stats
```

A tournament page URL holds both ids: `.../tournament/brazil/<slug>/<tid>#id:<sid>`.
A match page URL is `.../match/<slug>/<customId>#id:<event id>` (`,tab:statistics` opens the
stats tab). Event ids are not sequential, so always take them from the round JSONs.

Known ids (2026):

| Division | tid | sid | Rounds used | league_offset |
|---|---|---|---|---|
| Série A | 325 | 87678 | 1–38 | 0 |
| Série B | 390 | 89840 | 1–38 | -8 |
| Série C | 1281 | 90642 | 1–19 (first phase only) | -16 |

For a new season or league: open the `seasons` URL, then `cache-get` it to find the season id,
and open the `rounds` URL to see the round structure before assuming 38 rounds.

## Workflow

Use `matches/<division>/rounds` and `matches/<division>/stats` for the raw JSON. Zen must be
running. When the CSV is done, archive `matches/` into `assets/` as a `.tar.xz` and delete the
folder. A solid archive is ~5× smaller than a zip for these many similar JSONs:
`tar -cf - matches | xz -9e -T0 > assets/sofascore_matches_<year>.tar.xz`. The 2026 data is in
`assets/sofascore_matches_2026.tar.xz`: Série A in `matches/rounds` and `matches/stats`, B and C
in `matches/serie_b/...` and `matches/serie_c/...`. To rebuild a 2026 CSV, run
`tar -xf assets/sofascore_matches_2026.tar.xz` from the project root, then step 4.

1. **Rounds**
   ```bash
   python3 -I $S/sofascore.py round-urls <tid> <sid> <rounds> > /tmp/.../round_urls.txt
   $S/open_in_zen.sh /tmp/.../round_urls.txt
   python3 -I $S/sofascore.py cache-rounds <tid> <sid> matches/<division>/rounds
   ```
   Check every round is there and the tournament/season names in the events are the right ones.
2. **Stats URLs.** Only finished matches. Postponed matches are skipped because they reappear,
   finished, under a new id. Group-stage events (`"..., Group B"`) are dropped.
   ```bash
   python3 -I $S/sofascore.py stats-urls matches/<division>/rounds > stats_urls_<division>.txt
   ```
   Check the count: 380 for 20 teams over 38 rounds, 190 for one round-robin. No home/away
   pairing should repeat (no pairing at all in a single round-robin).
3. **Stats**
   ```bash
   $S/open_in_zen.sh stats_urls_<division>.txt     # run in the background, ~0.4 s per URL
   python3 -I $S/sofascore.py cache-stats stats_urls_<division>.txt matches/<division>/stats
   ```
   It prints `valid: N / M` and the reason for each missing id. Reopen only the missing URLs.
4. **CSV**
   ```bash
   python3 -I $S/build_teams_csv.py matches/<division>/rounds matches/<division>/stats \
       data/teams_a_b_c.csv data/teams_<division>_<year>.csv <league_offset>
   ```
5. **Validate** (see below) and report to the user.

## CSV format

The first 21 columns are exactly those of `data/teams_a_b_c.csv`, in the same order:
`name, matches, wins, draws, losses, goals_for, goals_against, shots, shots_on_target,
shots_against, shots_on_target_against, possession_pct, pass_accuracy_pct, fouls, corners,
yellow_cards, red_cards, league_offset, city, state, region`. 14 extra columns follow:
`points, clean_sheets, expected_goals, expected_goals_against, big_chances,
big_chances_against, shots_inside_box, offsides, tackles, interceptions, clearances, saves,
duels_won_pct, aerial_duels_won_pct`.

- Counts are season totals. `possession_pct` is the mean per match. `pass_accuracy_pct` is
  Σ accurate passes ÷ Σ passes. Duel percentages are Σ won ÷ Σ total.
- Results and goals come from the round JSONs (`homeScore.current`), not the stats.
- Stat keys: `totalShotsOnGoal` (total shots, not on target), `shotsOnGoal`, `ballPossession`,
  `passes`, `accuratePasses`, `fouls`, `cornerKicks`, `yellowCards`, `redCards`,
  `expectedGoals`, `bigChanceCreated`, `totalShotsInsideBox`, `offsides`, `totalTackle`,
  `interceptionWon`, `totalClearance`, `goalkeeperSaves`, `groundDuelsPercentage` and
  `aerialDuelsPercentage` (`homeValue`/`homeTotal`). Use period `ALL`. A key can appear in two
  groups, so take the first.
- **Sofascore omits a counting stat when it's zero** (cards, offsides, big chances): missing = 0.
- **Lower divisions have gaps.** Some Série C matches have only cards. The builder averages the
  other stats over a team's detailed matches and scales them to the matches played. Results,
  goals and cards always use every match. Série C has no big chances at all, so they're written
  as 0. **Ask the user** if a new kind of gap appears, rather than picking a rule.
- Team names: `NAME_MAP` maps Sofascore names to `teams_a_b_c.csv` names (e.g. `Athletico` →
  `Athletico-PR`, `Paysandu SC` → `Paysandu`). City/state/region come from that CSV, with
  `EXTRA_PLACES` for clubs it lacks. The builder stops on an unknown team. Add it to one of
  the two, and **tell the user** which locations you supplied yourself so they can check them.
- Sofascore's home/away order is authoritative. A saved match page may list the teams in another
  order.

## Validation checklist

- Σ goals_for = Σ goals_against, Σ wins = Σ losses, Σ shots ≈ Σ shots_against,
  Σ xG ≈ Σ xG against (exact unless stats were scaled), mean possession ≈ 50.0.
- Every team has the expected number of matches, and the standings look plausible.
- After changing `build_teams_csv.py`, rebuild the existing CSVs and `cmp` them to prove the
  output didn't change.

## Cache details (for debugging)

- Zen as a Flatpak: `~/.var/app/app.zen_browser.zen/cache/zen/<profile>/cache2/entries`
  (native: `~/.cache/zen/...`). The scripts pick the most recently used profile; pass
  `--cache <dir>` to override.
- Entry format: response body, then metadata. The last 4 bytes (big-endian) are the body length.
  The metadata holds the key `<flags>:<url>\0` and `response-head`, with `content-encoding`
  (usually gzip).
- The folder has too many files for a shell glob (`grep ... entries/*` fails with "argument list
  too long", and reports 0 when the error is hidden). Use `grep -r` or the scripts.
- Responses can take a moment to reach disk after a tab loads.
