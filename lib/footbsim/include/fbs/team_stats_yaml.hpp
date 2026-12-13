#pragma once

#include "fbs/team_stats.hpp"

namespace fbs
{

  enum class TeamYamlError : std::uint8_t
  {
    CANNOT_OPEN_FILE,
    CANNOT_WRITE_FILE,
    NOT_A_DIRECTORY,
    INVALID_YAML,
    MISSING_FIELD,
    INVALID_VALUE,
  };

  [[nodiscard]] std::string_view TeamYamlErrorMessage(TeamYamlError error) noexcept;

  /**
   * Reads one team file: a YAML map holding every TeamStats field, keyed by the field name
   * (name, tla, city, state, region, attack, defense, midfield, discipline, aggression, form,
   * stamina, morale). Every field is required, `name` must not be empty and `tla` must be
   * three upper-case ASCII letters (A-Z); other keys are ignored.
   */
  [[nodiscard]] std::expected<TeamStats, TeamYamlError>
  LoadTeamStats(const std::filesystem::path& path);

  /**
   * Reads every `*.yaml` file directly inside `directory` with LoadTeamStats, ordered by file
   * name. Stops at the first file that fails to load and returns its error. An empty directory
   * gives an empty vector.
   */
  [[nodiscard]] std::expected<std::vector<TeamStats>, TeamYamlError>
  LoadTeamStatsDirectory(const std::filesystem::path& directory);

  // Writes `stats` in the format LoadTeamStats reads, replacing any existing file.
  [[nodiscard]] std::expected<void, TeamYamlError> SaveTeamStats(const TeamStats& stats,
                                                                 const std::filesystem::path& path);

} // namespace fbs
