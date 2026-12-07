# Team stats derivation

How `DeriveTeamStats` (`apps/team_creator/include/fbs/tc/team_stats_deriver.hpp`, namespace `fbs::tc`) turns
season totals into TeamStats. The method was validated against the full
380-match log of the 2025 Campeonato Brasileiro Série A (per-match shots, shots
on target, possession, pass accuracy, fouls, corners, cards and results).

Each of attack/defense/midfield blends a process-stat composite (how the team
actually played) with a results composite (points per game -- whether it
actually worked). Both are independently z-scored across the teams as
50 + 8*z (clamped to [5,95]), then blended 75% process / 25% results.
discipline and aggression are style measures, not blended with results, since
neither is "quality":

```
attack_process   = 0.7 * SOT/game + 0.3 * goals/game
defense_process  = 0.7 * SOT allowed/game + 0.3 * goals allowed/game (inverted)
midfield_process = 0.7 * possession% + 0.3 * pass accuracy%
results          = points per game
attack | defense | midfield = 0.75 * <process> + 0.25 * results

discipline = 0.6 * (yellows + 3*reds)/game + 0.4 * fouls/game (inverted)
aggression = 0.7 * shots/game + 0.3 * corners/game
```

The results blend was added after validating against every one of the 380 real
fixtures with the tuned engine: process stats alone missed finishing quality and
game management that results capture, and blending them in raised
result-direction prediction accuracy from 44.7% to 48.2% without moving the
aggregate goals/cards/etc. targets the engine itself was tuned against.

## Short seasons

Over fewer matches, more of the spread between teams is luck. With n matches,
the share of the spread that reflects real quality is about `n / (n + 20)`.
The 20 was estimated from points per game in the full 2026 Série A and Série B
seasons: the spread in the table, minus the spread an average team's per-match
points variance alone would produce over 38 games, leaves about two thirds as
signal. Every derived stat (before the league offset) is pulled toward 50:

```
reliability(n) = n / (n + 20)
shrink         = min(1, reliability(matches) / reliability(38))
stat           = 50 + shrink * (stat - 50)
```

A full 38-match season gets `shrink = 1`, so the full-season weights above are
unchanged. The 19-match Série C first phase gets 0.74. In the 2026 Série C first
phase, the spread of points per game was no wider than luck alone would produce,
so its ratings say less than a full season's.

## Inputs

The tool reads columns by header name (see `data/teams_a_2026.csv`). Besides
the stats used above it requires `expected_goals` and
`expected_goals_against` (season totals). They are kept for future checks but
not used in the formulas: the out-of-sample check below found no consistent
gain from xG.

## Out-of-sample check (2026)

Ratings were derived from the first part of each 2026 season (rounds 1-19 of
Série A and B, rounds 1-10 of the 19-round Série C first phase), and every
remaining match was simulated 400 times with the engine (190 matches each in A
and B, 90 in C). Predictions were scored with the Brier score of the simulated
home/draw/away probabilities (lower is better). Differences are paired
match by match, shown as mean ± 2 standard errors.

Brier difference against the current formula (negative = better):

| Variant | Série A | Série B | Série C |
|---|---|---|---|
| attack/defense = 0.6·xG + 0.2·SOT + 0.2·goals | −0.006 ± 0.005 | −0.000 ± 0.007 | +0.009 ± 0.008 |
| attack/defense = xG only | −0.004 ± 0.010 | +0.003 ± 0.012 | +0.007 ± 0.013 |
| attack/defense = goals only | +0.006 ± 0.016 | +0.013 ± 0.019 | +0.011 ± 0.019 |
| current formula, no short-season shrink | −0.002 ± 0.012 | +0.002 ± 0.011 | +0.026 ± 0.025 |

- xG helps slightly in Série A, ties in B and hurts slightly in C: too small
  and inconsistent to change the formula, so shots on target stay.
- The short-season shrink makes no measurable difference in A and B and
  clearly helps in C. Constants from 10 to 160 matches instead of 20 barely
  changed A and B and improved C only slowly, so 20 stays.
- In A and B the ratings beat predicting the test matches' own home/draw/away
  rates (Brier ≈ 0.60 against 0.63), and the most likely simulated result is
  right 52-53% of the time in A against 48% for always picking the home team.
- In C the ratings still do worse than those base rates (0.665 against 0.640),
  even with heavy shrinking. Likely causes are the 10 training matches, Série C
  stats partly extrapolated from matches with incomplete data, or the engine's
  home/draw rates not fitting that division.
- A single simulation picks the real result about 41% of the time. This is not
  comparable with the 48.2% above, which was measured on the same season the
  ratings came from.

form, stamina and morale have no season-aggregate equivalent (form and morale
are inherently dynamic, match-to-match values; stamina reflects matchday
fitness), so they are not derived and come back at neutral defaults.
