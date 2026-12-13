#pragma once

#include "fbs/team_stats.hpp"

namespace fbs::tc
{

  // Raw, season-total match statistics for one team -- the numbers you'd
  // read off a standings/stats page or aggregate yourself from a match
  // log. All the counting stats (shots, fouls, cards, ...) are SEASON
  // TOTALS, not per-game averages -- DeriveTeamStats() does that division
  // itself. possession_pct and pass_accuracy_pct are the team's AVERAGE
  // percentage across the season (summing percentages wouldn't mean
  // anything), not totals. shots_against/shots_on_target_against are the
  // season totals of shots the team faced (i.e. opponents' shots in this
  // team's matches), needed to derive defense the same way attack is
  // derived from the team's own shots.
  struct TeamRawStats
  {
    std::string name;
    // Passed straight through to the derived stats, like the location below.
    std::string tla;

    // Home location -- identity/metadata, passed straight through to the
    // derived stats untouched, not used in any derivation formula.
    // See TeamStats::city/state/region for the field conventions.
    std::string city;
    std::string state;
    std::string region;

    int matches = 0;
    int wins = 0;
    int draws = 0;
    int losses = 0;
    int goals_for = 0;
    int goals_against = 0;
    int shots = 0;
    int shots_on_target = 0;
    int shots_against = 0;
    int shots_on_target_against = 0;
    double possession_pct = 0.0;
    double pass_accuracy_pct = 0.0;
    int fouls = 0;
    int corners = 0;
    int yellow_cards = 0;
    int red_cards = 0;
    // Season totals of expected goals created and conceded (Sofascore xG).
    double expected_goals{ 0.0 };
    double expected_goals_against{ 0.0 };
  };

  // Derives attack/defense/midfield/discipline/aggression for
  // every team in `teams`. This is the same methodology validated against
  // the full 2025 Campeonato Brasileiro season log -- see the writeup at
  // docs/team_stats_derivation.md for the reasoning and the
  // prediction-accuracy numbers it was checked against.
  //
  // Every stat is z-scored *across the teams passed in* (50 + 8 standard
  // deviations, clamped to [5,95] -- 50 means "average of this batch"),
  // so meaningful results require a full, comparable set of teams -- e.g.
  // a whole league-season -- not one team on its own (a single team
  // always comes back exactly 50 on everything, since it can only be
  // compared to itself). Don't mix teams from different leagues or
  // seasons into one call: the whole method is a relative ranking within
  // the given batch, not an absolute scale.
  //
  // form, stamina and morale aren't derivable from season aggregates
  // (form and morale are inherently dynamic match-to-match values;
  // stamina reflects matchday fitness) and are left at TeamStats' neutral
  // defaults -- set them yourself afterward if you want non-neutral
  // values.
  //
  // `leagueStrengthOffset` shifts the resulting attack/defense/midfield
  // (re-clamped to [5,95]) by a flat number of points -- use it to place
  // two separately-derived divisions onto one shared absolute scale, e.g.
  // when combining a Campeonato Brasileiro Série A batch with a weaker
  // Série B batch: derive each division with its own call (never mix
  // divisions into one call -- that still defeats the within-batch
  // z-score), passing 0.0 for the reference division and a negative
  // offset for the weaker one, then concatenate the two returned vectors.
  // discipline and aggression are style, not competitive strength, so
  // they're unaffected by the offset.
  //
  // A team with fewer matches than a full 38-game season is pulled toward
  // the batch average (50) before the offset is applied, because over
  // fewer games more of the spread between teams is luck. A full season is
  // left unchanged; see docs/team_stats_derivation.md for the factor.
  std::vector<TeamStats> DeriveTeamStats(const std::vector<TeamRawStats>& teams,
                                         double leagueStrengthOffset);

  // A team's raw stats plus the division it belongs to, expressed as that
  // division's league strength offset.
  struct TeamRow
  {
    TeamRawStats stats;
    double league_offset{ 0.0 };
  };

  // Derives every row, z-scoring each division (rows sharing a league_offset)
  // only against its own division-mates: mixing divisions into one
  // DeriveTeamStats() call would defeat its within-batch z-score. Returns the
  // results in the same order as `rows`.
  [[nodiscard]] std::vector<TeamStats> DeriveByDivision(const std::vector<TeamRow>& rows);

} // namespace fbs::tc
