#include "fbs/tc/team_stats_deriver.hpp"

namespace
{

  // ---- Derivation weights ---------------------------------------------
  // See fbs/tc/team_stats_deriver.hpp and docs/team_stats_derivation.md for the
  // methodology writeup and the real-season validation these were tuned
  // against (44.7% -> 48.2% match-result prediction accuracy over all
  // 380 real 2025 Brasileirão fixtures).
  constexpr double ATTACK_SOT_WEIGHT = 0.7;
  constexpr double ATTACK_GOALS_WEIGHT = 0.3;
  constexpr double DEFENSE_SOT_WEIGHT = 0.7;
  constexpr double DEFENSE_GOALS_WEIGHT = 0.3;
  constexpr double MIDFIELD_POSSESSION_WEIGHT = 0.7;
  constexpr double MIDFIELD_PASS_ACCURACY_WEIGHT = 0.3;
  constexpr double DISCIPLINE_CARDS_WEIGHT = 0.6;
  constexpr double DISCIPLINE_FOULS_WEIGHT = 0.4;
  constexpr double DISCIPLINE_RED_CARD_MULTIPLIER = 3.0;
  constexpr double AGGRESSION_SHOTS_WEIGHT = 0.7;
  constexpr double AGGRESSION_CORNERS_WEIGHT = 0.3;

  // Fraction of attack/defense/midfield taken from points-per-game
  // rather than the process-stat composite -- process stats capture how
  // a team played, points capture whether it actually worked.
  constexpr double RESULTS_BLEND_WEIGHT = 0.25;

  constexpr double ZSCORE_SCALE = 8.0; // points on the 0-100 scale per standard deviation
  constexpr double ZSCORE_MIN = 5.0;
  constexpr double ZSCORE_MAX = 95.0;
  constexpr double AVERAGE_SCORE{ 50.0 };

  // Over n matches, the share of the spread between teams that reflects real
  // quality rather than luck is n / (n + HALF_RELIABILITY_MATCHES). 20 was
  // estimated from points per game in the full 2026 Série A and Série B seasons.
  constexpr double HALF_RELIABILITY_MATCHES{ 20.0 };
  constexpr double FULL_SEASON_MATCHES{ 38.0 };

  double Mean(const std::vector<double>& values)
  {
    double sum = 0.0;
    for (const double v : values)
    {
      sum += v;
    }
    return sum / static_cast<double>(values.size());
  }

  double PopulationStdDev(const std::vector<double>& values, double mean)
  {
    double sum_sq = 0.0;
    for (const double v : values)
    {
      sum_sq += (v - mean) * (v - mean);
    }
    return std::sqrt(sum_sq / static_cast<double>(values.size()));
  }

  // z-scores `values` across the batch onto 50 +/- ZSCORE_SCALE per
  // standard deviation, clamped to [ZSCORE_MIN, ZSCORE_MAX]. `invert`
  // flips the direction, for metrics where a lower raw value is better
  // (e.g. goals conceded).
  std::vector<double> ZScoreTo100(const std::vector<double>& values, bool invert)
  {
    const double mean = Mean(values);
    const double stddev = PopulationStdDev(values, mean);

    std::vector<double> result;
    result.reserve(values.size());
    for (const double v : values)
    {
      double z = (stddev == 0.0) ? 0.0 : (v - mean) / stddev;
      if (invert)
      {
        z = -z;
      }
      const double score = 50.0 + (z * ZSCORE_SCALE);
      result.push_back(std::clamp(score, ZSCORE_MIN, ZSCORE_MAX));
    }
    return result;
  }

  double Reliability(double matches)
  {
    return matches / (matches + HALF_RELIABILITY_MATCHES);
  }

  // Factor in (0, 1] that pulls a team's scores toward the batch average when
  // it played fewer matches than a full season. A full season gets exactly 1,
  // so the weights validated on full seasons still apply unchanged.
  double SampleSizeShrink(int matches)
  {
    const double games{ static_cast<double>(std::max(matches, 1)) };
    return std::min(1.0, Reliability(games) / Reliability(FULL_SEASON_MATCHES));
  }

  double ShrinkTowardAverage(double score, double shrink)
  {
    return AVERAGE_SCORE + (shrink * (score - AVERAGE_SCORE));
  }

} // namespace

std::vector<fbs::TeamStats> fbs::tc::DeriveTeamStats(const std::vector<TeamRawStats>& teams,
                                                     double leagueStrengthOffset)
{
  const std::size_t n = teams.size();

  std::vector<double> attack_process_raw(n);
  std::vector<double> defense_process_raw(n);
  std::vector<double> midfield_process_raw(n);
  std::vector<double> discipline_raw(n);
  std::vector<double> aggression_raw(n);
  std::vector<double> results_raw(n);

  for (std::size_t i = 0; i < n; ++i)
  {
    const TeamRawStats& t = teams.at(i);
    const double games = static_cast<double>(std::max(t.matches, 1));

    const double sot_pg = t.shots_on_target / games;
    const double goals_pg = t.goals_for / games;
    const double sot_against_pg = t.shots_on_target_against / games;
    const double goals_against_pg = t.goals_against / games;
    const double yellow_pg = t.yellow_cards / games;
    const double red_pg = t.red_cards / games;
    const double fouls_pg = t.fouls / games;
    const double shots_pg = t.shots / games;
    const double corners_pg = t.corners / games;
    const double points_pg = ((3.0 * t.wins) + t.draws) / games;

    attack_process_raw.at(i) = (ATTACK_SOT_WEIGHT * sot_pg) + (ATTACK_GOALS_WEIGHT * goals_pg);
    defense_process_raw.at(i) =
      (DEFENSE_SOT_WEIGHT * sot_against_pg) + (DEFENSE_GOALS_WEIGHT * goals_against_pg);
    midfield_process_raw.at(i) = (MIDFIELD_POSSESSION_WEIGHT * t.possession_pct) +
                                 (MIDFIELD_PASS_ACCURACY_WEIGHT * t.pass_accuracy_pct);
    discipline_raw.at(i) =
      (DISCIPLINE_CARDS_WEIGHT * (yellow_pg + (DISCIPLINE_RED_CARD_MULTIPLIER * red_pg))) +
      (DISCIPLINE_FOULS_WEIGHT * fouls_pg);
    aggression_raw.at(i) =
      (AGGRESSION_SHOTS_WEIGHT * shots_pg) + (AGGRESSION_CORNERS_WEIGHT * corners_pg);
    results_raw.at(i) = points_pg;
  }

  const std::vector<double> attack_process = ZScoreTo100(attack_process_raw, /*invert=*/false);
  const std::vector<double> defense_process = ZScoreTo100(defense_process_raw, /*invert=*/true);
  const std::vector<double> midfield_process = ZScoreTo100(midfield_process_raw, /*invert=*/false);
  const std::vector<double> discipline = ZScoreTo100(discipline_raw, /*invert=*/true);
  const std::vector<double> aggression = ZScoreTo100(aggression_raw, /*invert=*/false);
  const std::vector<double> results = ZScoreTo100(results_raw, /*invert=*/false);

  std::vector<TeamStats> out;
  out.reserve(n);
  for (std::size_t i = 0; i < n; ++i)
  {
    const double attack_blend = ((1.0 - RESULTS_BLEND_WEIGHT) * attack_process.at(i)) +
                                (RESULTS_BLEND_WEIGHT * results.at(i));
    const double defense_blend = ((1.0 - RESULTS_BLEND_WEIGHT) * defense_process.at(i)) +
                                 (RESULTS_BLEND_WEIGHT * results.at(i));
    const double midfield_blend = ((1.0 - RESULTS_BLEND_WEIGHT) * midfield_process.at(i)) +
                                  (RESULTS_BLEND_WEIGHT * results.at(i));
    const double shrink{ SampleSizeShrink(teams.at(i).matches) };

    TeamStats s;
    s.name = teams.at(i).name;
    s.tla = teams.at(i).tla;
    s.city = teams.at(i).city;
    s.state = teams.at(i).state;
    s.region = teams.at(i).region;
    s.attack = std::clamp(ShrinkTowardAverage(attack_blend, shrink) + leagueStrengthOffset,
                          ZSCORE_MIN,
                          ZSCORE_MAX);
    s.defense = std::clamp(ShrinkTowardAverage(defense_blend, shrink) + leagueStrengthOffset,
                           ZSCORE_MIN,
                           ZSCORE_MAX);
    s.midfield = std::clamp(ShrinkTowardAverage(midfield_blend, shrink) + leagueStrengthOffset,
                            ZSCORE_MIN,
                            ZSCORE_MAX);
    s.discipline = ShrinkTowardAverage(discipline.at(i), shrink);
    s.aggression = ShrinkTowardAverage(aggression.at(i), shrink);
    // form, stamina, morale left at TeamStats' neutral defaults.
    out.push_back(s);
  }
  return out;
}

std::vector<fbs::TeamStats> fbs::tc::DeriveByDivision(const std::vector<TeamRow>& rows)
{
  std::map<double, std::vector<std::size_t>> divisions;
  for (std::size_t i{ 0 }; i < rows.size(); ++i)
  {
    divisions[rows.at(i).league_offset].push_back(i);
  }

  std::vector<TeamStats> derived(rows.size());
  for (const auto& [offset, indices] : divisions)
  {
    std::vector<TeamRawStats> division_stats;
    division_stats.reserve(indices.size());
    for (const std::size_t i : indices)
    {
      division_stats.push_back(rows.at(i).stats);
    }

    const std::vector<TeamStats> division_derived{ DeriveTeamStats(division_stats, offset) };
    for (std::size_t j{ 0 }; j < indices.size(); ++j)
    {
      derived.at(indices.at(j)) = division_derived.at(j);
    }
  }
  return derived;
}
