#include "fbs/tc/team_csv.hpp"
#include "fbs/tc/team_file_name.hpp"
#include "fbs/tc/team_stats_deriver.hpp"
#include "fbs/team_stats_yaml.hpp"

namespace
{

  constexpr double EXPORT_SCALE{ 100.0 }; // two decimal places

  double RoundForExport(double value)
  {
    return std::round(value * EXPORT_SCALE) / EXPORT_SCALE;
  }

  fbs::TeamStats RoundForExport(fbs::TeamStats stats)
  {
    stats.attack = RoundForExport(stats.attack);
    stats.defense = RoundForExport(stats.defense);
    stats.midfield = RoundForExport(stats.midfield);
    stats.discipline = RoundForExport(stats.discipline);
    stats.aggression = RoundForExport(stats.aggression);
    stats.form = RoundForExport(stats.form);
    stats.stamina = RoundForExport(stats.stamina);
    stats.morale = RoundForExport(stats.morale);
    return stats;
  }

  // One output file per team. Throws when a name gives no usable file name or when two teams
  // would write the same file.
  std::vector<std::filesystem::path> TeamFilePaths(const std::vector<fbs::TeamStats>& teams,
                                                   const std::filesystem::path& outputDir)
  {
    std::map<std::string, std::string, std::less<>> owner_by_stem;
    std::vector<std::filesystem::path> paths;
    paths.reserve(teams.size());
    for (const fbs::TeamStats& team : teams)
    {
      const std::string stem{ fbs::tc::TeamFileStem(team.name) };
      if (stem.empty())
      {
        throw std::runtime_error(std::format("team '{}' gives an empty file name", team.name));
      }
      const auto [it, inserted]{ owner_by_stem.emplace(stem, team.name) };
      if (!inserted)
      {
        throw std::runtime_error(std::format("teams '{}' and '{}' would both be written to {}.yaml",
                                             it->second,
                                             team.name,
                                             stem));
      }
      paths.push_back(outputDir / (stem + ".yaml"));
    }
    return paths;
  }

  void PrintSummary(const std::vector<fbs::TeamStats>& teams)
  {
    std::println(stderr,
                 "{:<20}{:>7}{:>7}{:>7}{:>7}{:>7}",
                 "Team",
                 "ATT",
                 "DEF",
                 "MID",
                 "DISC",
                 "AGG");
    for (const fbs::TeamStats& team : teams)
    {
      std::println(stderr,
                   "{:<20}{:>7.2f}{:>7.2f}{:>7.2f}{:>7.2f}{:>7.2f}",
                   team.name,
                   team.attack,
                   team.defense,
                   team.midfield,
                   team.discipline,
                   team.aggression);
    }
    std::println(stderr, "");
  }

  void PrintUsage()
  {
    std::print(stderr,
               "usage: team_creator <input.csv> <output_dir>\n\n"
               "Derives each team's stats from its season totals and writes one YAML file\n"
               "per team to output_dir (created if missing), named after the team in\n"
               "snake_case (e.g. 'Sao Paulo' -> sao_paulo.yaml). Existing files are\n"
               "overwritten. The footbsim library loads these files with LoadTeamStats.\n\n"
               "CSV columns of the INPUT file (one header row, then one row per team):\n"
               "  name,tla,matches,wins,draws,losses,goals_for,goals_against,shots,\n"
               "  shots_on_target,shots_against,shots_on_target_against,\n"
               "  possession_pct,pass_accuracy_pct,fouls,corners,yellow_cards,\n"
               "  red_cards,expected_goals,expected_goals_against,league_offset,\n"
               "  city,state,region\n"
               "Columns are matched by header name, in any order. Other columns\n"
               "are ignored.\n\n"
               "All counting stats (expected goals included) are SEASON TOTALS,\n"
               "except possession_pct and pass_accuracy_pct, which are the team's\n"
               "season AVERAGE percentage.\n"
               "shots_against/shots_on_target_against are totals faced (i.e. what\n"
               "opponents managed against this team), not this team's own shots.\n"
               "tla is the team's three-letter abbreviation (e.g. FLA), passed\n"
               "straight through to the output like city/state/region.\n"
               "city/state/region are identity/metadata (state as its 2-letter\n"
               "Brazilian abbreviation, region as one of North/Northeast/\n"
               "Central-West/Southeast/South), passed straight through to the\n"
               "output untouched -- they play no part in deriving stats.\n\n"
               "Rows are ranked relative to other rows sharing the same\n"
               "league_offset -- that's how multiple divisions can live in one\n"
               "file: each distinct league_offset value is z-scored only against\n"
               "its own rows (mixing divisions into one z-score would defeat the\n"
               "within-batch ranking), then that division's resulting\n"
               "attack/defense/midfield is shifted by its league_offset and\n"
               "re-clamped to [5,95] -- e.g. 0.0 for a reference division and a\n"
               "negative offset for a weaker one, so both land on one shared\n"
               "absolute scale. discipline/aggression are style, not competitive\n"
               "strength, so they're unaffected by the offset. A division with\n"
               "only one row (or an unpaired league_offset) comes back exactly\n"
               "50 on everything, since it can only be compared to itself.\n\n"
               "Teams with fewer than 38 matches (e.g. a 19-round first phase) are\n"
               "pulled toward 50 before the offset is applied, since over fewer\n"
               "games more of the spread between teams is luck.\n\n"
               "attack/defense/midfield/discipline/aggression are derived; form,\n"
               "stamina and morale can't be (they're dynamic, not season constants),\n"
               "so they come back at the engine's TeamStats defaults (0 / 100 / 50). Edit\n"
               "those by hand afterward if you want non-neutral values.\n\n"
               "Stats are written with two decimal places.\n\n"
               "See data/teams_a_2026.csv for a filled-in example.\n");
  }

  int Run(const std::vector<std::string>& args)
  {
    if (args.size() != 3)
    {
      PrintUsage();
      return EXIT_FAILURE;
    }

    const std::filesystem::path input_path{ args.at(1) };
    const std::filesystem::path output_dir{ args.at(2) };
    const std::vector<fbs::tc::TeamRow> rows{ fbs::tc::LoadTeamRows(input_path) };
    if (rows.empty())
    {
      std::println(stderr, "error: no teams found in {}", input_path.string());
      return EXIT_FAILURE;
    }

    std::vector<fbs::TeamStats> teams{ fbs::tc::DeriveByDivision(rows) };
    for (fbs::TeamStats& team : teams)
    {
      team = RoundForExport(team);
    }
    const std::vector<std::filesystem::path> paths{ TeamFilePaths(teams, output_dir) };

    PrintSummary(teams);

    std::filesystem::create_directories(output_dir);
    for (std::size_t i{ 0 }; i < teams.size(); ++i)
    {
      const std::expected<void, fbs::TeamYamlError> saved{ fbs::SaveTeamStats(teams.at(i),
                                                                              paths.at(i)) };
      if (!saved)
      {
        std::println(stderr,
                     "error: {}: {}",
                     paths.at(i).string(),
                     fbs::TeamYamlErrorMessage(saved.error()));
        return EXIT_FAILURE;
      }
    }
    std::println(stderr, "wrote {} team files to {}", teams.size(), output_dir.string());
    return EXIT_SUCCESS;
  }

} // namespace

// Boundary: exceptions are caught here and nowhere below.
int main(int argc, char** argv)
{
  try
  {
    const std::span<char*> raw_args{ argv, static_cast<std::size_t>(argc) };
    return Run(std::vector<std::string>(raw_args.begin(), raw_args.end()));
  }
  catch (const std::exception& error)
  {
    // std::cerr could throw again here; fputs cannot.
    std::fputs("error: ", stderr);
    std::fputs(error.what(), stderr);
    std::fputs("\n", stderr);
    return EXIT_FAILURE;
  }
  catch (...)
  {
    std::fputs("error: unknown error\n", stderr);
    return EXIT_FAILURE;
  }
}
