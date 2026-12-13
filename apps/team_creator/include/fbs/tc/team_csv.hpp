#pragma once

#include "fbs/tc/team_stats_deriver.hpp"

namespace fbs::tc
{

  /**
   * Reads season totals in CSV form: one header row, then one row per team. Columns are matched
   * by header name, in any order, and columns the tool doesn't use are ignored. Blank lines are
   * skipped. The required columns are name, tla, matches, wins, draws, losses,
   * goals_for, goals_against, shots, shots_on_target, shots_against, shots_on_target_against,
   * possession_pct, pass_accuracy_pct, fouls, corners, yellow_cards, red_cards, expected_goals,
   * expected_goals_against, league_offset, city, state and region.
   *
   * Throws std::runtime_error for a missing column or a row with the wrong number of fields,
   * and std::invalid_argument / std::out_of_range for a field that isn't a number.
   */
  [[nodiscard]] std::vector<TeamRow> ReadTeamRows(std::istream& in);

  // Opens `path` and reads it with ReadTeamRows. Throws std::runtime_error if it can't be opened.
  [[nodiscard]] std::vector<TeamRow> LoadTeamRows(const std::filesystem::path& path);

} // namespace fbs::tc
