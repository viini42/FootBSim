#include "fbs/team_stats_deriver.hpp"

using fbs::DeriveTeamStats;
using fbs::TeamRawStats;
using fbs::TeamStats;

namespace
{

  // Columns the tool reads, by header name. Any other column (points, clean_sheets,
  // big_chances, ...) is allowed and ignored.
  constexpr std::array<std::string_view, 23> REQUIRED_COLUMNS{
    "name",
    "matches",
    "wins",
    "draws",
    "losses",
    "goals_for",
    "goals_against",
    "shots",
    "shots_on_target",
    "shots_against",
    "shots_on_target_against",
    "possession_pct",
    "pass_accuracy_pct",
    "fouls",
    "corners",
    "yellow_cards",
    "red_cards",
    "expected_goals",
    "expected_goals_against",
    "league_offset",
    "city",
    "state",
    "region",
  };

  using ColumnIndex = std::map<std::string, std::size_t, std::less<>>;

  // One CSV row: a team's raw stats plus which division it belongs to,
  // expressed as that division's league strength offset. Rows sharing the
  // same offset are z-scored together as one division (see LoadTeams).
  struct TeamRow
  {
    TeamRawStats stats;
    double league_offset = 0.0;
  };

  std::vector<std::string> SplitCsvLine(const std::string& line)
  {
    std::vector<std::string> fields;
    std::stringstream ss(line);
    std::string field;
    while (std::getline(ss, field, ','))
    {
      fields.push_back(field);
    }
    return fields;
  }

  ColumnIndex ParseHeader(const std::string& line)
  {
    const std::vector<std::string> names{ SplitCsvLine(line) };
    ColumnIndex columns;
    for (std::size_t i{ 0 }; i < names.size(); ++i)
    {
      columns.emplace(names.at(i), i);
    }
    for (const std::string_view required : REQUIRED_COLUMNS)
    {
      if (!columns.contains(required))
      {
        throw std::runtime_error("missing column '" + std::string{ required } + "' in header");
      }
    }
    return columns;
  }

  TeamRow ParseTeamRow(const std::vector<std::string>& fields, const ColumnIndex& columns)
  {
    const auto field{ [&](std::string_view name) -> const std::string&
                      { return fields.at(columns.find(name)->second); } };

    TeamRow row;
    TeamRawStats& t{ row.stats };
    t.name = field("name");
    t.matches = std::stoi(field("matches"));
    t.wins = std::stoi(field("wins"));
    t.draws = std::stoi(field("draws"));
    t.losses = std::stoi(field("losses"));
    t.goals_for = std::stoi(field("goals_for"));
    t.goals_against = std::stoi(field("goals_against"));
    t.shots = std::stoi(field("shots"));
    t.shots_on_target = std::stoi(field("shots_on_target"));
    t.shots_against = std::stoi(field("shots_against"));
    t.shots_on_target_against = std::stoi(field("shots_on_target_against"));
    t.possession_pct = std::stod(field("possession_pct"));
    t.pass_accuracy_pct = std::stod(field("pass_accuracy_pct"));
    t.fouls = std::stoi(field("fouls"));
    t.corners = std::stoi(field("corners"));
    t.yellow_cards = std::stoi(field("yellow_cards"));
    t.red_cards = std::stoi(field("red_cards"));
    t.expected_goals = std::stod(field("expected_goals"));
    t.expected_goals_against = std::stod(field("expected_goals_against"));
    t.city = field("city");
    t.state = field("state");
    t.region = field("region");
    row.league_offset = std::stod(field("league_offset"));
    return row;
  }

  std::vector<TeamRow> LoadTeams(const std::string& path)
  {
    std::ifstream in(path);
    if (!in)
    {
      throw std::runtime_error("could not open input file: " + path);
    }

    std::vector<TeamRow> rows;
    std::optional<ColumnIndex> columns;
    std::string line;
    int line_number{ 0 };
    while (std::getline(in, line))
    {
      ++line_number;
      if (line.empty())
      {
        continue;
      }
      if (!columns)
      {
        columns = ParseHeader(line);
        continue;
      }

      const std::vector<std::string> fields{ SplitCsvLine(line) };
      if (fields.size() != columns->size())
      {
        throw std::runtime_error("line " + std::to_string(line_number) + ": expected " +
                                 std::to_string(columns->size()) + " columns, got " +
                                 std::to_string(fields.size()));
      }
      rows.push_back(ParseTeamRow(fields, *columns));
    }

    return rows;
  }

  // Derives every row, z-scoring each division (rows sharing a
  // league_offset) only against its own division-mates -- mixing divisions
  // into one DeriveTeamStats() call would defeat its within-batch z-score.
  // Returns results in the same order as `rows`.
  std::vector<TeamStats> DeriveByDivision(const std::vector<TeamRow>& rows)
  {
    std::map<double, std::vector<std::size_t>> divisions;
    for (std::size_t i = 0; i < rows.size(); ++i)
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

      const std::vector<TeamStats> division_derived = DeriveTeamStats(division_stats, offset);
      for (std::size_t j = 0; j < indices.size(); ++j)
      {
        derived.at(indices.at(j)) = division_derived.at(j);
      }
    }
    return derived;
  }

  std::string CapitalizeWord(const std::string& word)
  {
    const bool is_all_upper = std::ranges::all_of(
      word,
      [](unsigned char c) { return std::isalpha(c) == 0 || std::isupper(c) != 0; });
    if (is_all_upper)
    {
      return word;
    }

    std::string result = word;
    if (!result.empty())
    {
      result.at(0) = static_cast<char>(std::toupper(static_cast<unsigned char>(result.at(0))));
    }
    for (std::size_t i = 1; i < result.size(); ++i)
    {
      result.at(i) = static_cast<char>(std::tolower(static_cast<unsigned char>(result.at(i))));
    }
    return result;
  }

  // Strips common accented Latin characters (UTF-8 encoded) and any other
  // non-alphanumeric bytes, keeping spaces as word separators. Not
  // exhaustive -- unrecognized multi-byte characters are dropped rather
  // than crashing.
  std::string StripAccentsAndPunctuation(const std::string& input)
  {
    std::string out;
    for (std::size_t i = 0; i < input.size(); ++i)
    {
      const auto c = static_cast<unsigned char>(input.at(i));
      if (c == 0xC3 && i + 1 < input.size())
      {
        const auto next = static_cast<unsigned char>(input.at(i + 1));
        switch (next)
        {
        case 0xA1:
        case 0xA3:
        case 0xA2:
        case 0xA0:
          out += 'a';
          break; // á ã â à
        case 0x81:
        case 0x83:
        case 0x82:
        case 0x80:
          out += 'A';
          break; // Á Ã Â À
        case 0xA9:
        case 0xAA:
          out += 'e';
          break; // é ê
        case 0x89:
        case 0x8A:
          out += 'E';
          break; // É Ê
        case 0xAD:
          out += 'i';
          break; // í
        case 0x8D:
          out += 'I';
          break; // Í
        case 0xB3:
        case 0xB4:
        case 0xB5:
          out += 'o';
          break; // ó ô õ
        case 0x93:
        case 0x94:
        case 0x95:
          out += 'O';
          break; // Ó Ô Õ
        case 0xBA:
          out += 'u';
          break; // ú
        case 0x9A:
          out += 'U';
          break; // Ú
        case 0xA7:
          out += 'c';
          break; // ç
        case 0x87:
          out += 'C';
          break; // Ç
        default:
          break; // unmapped, drop it
        }
        ++i; // consumed the second byte too
        continue;
      }
      if (std::isalnum(c) != 0 || c == ' ')
      {
        out += static_cast<char>(c);
      }
    }
    return out;
  }

  // Turns a team name into a PascalCase C++ identifier, e.g.
  // "São Paulo" -> "SaoPaulo", "EC Vitória" -> "ECVitoria".
  std::string MakeIdentifier(const std::string& teamName)
  {
    const std::string cleaned = StripAccentsAndPunctuation(teamName);
    std::istringstream words(cleaned);
    std::string word;
    std::string identifier;
    while (words >> word)
    {
      identifier += CapitalizeWord(word);
    }
    return identifier;
  }

  enum class OutputFormat : std::uint8_t
  {
    CPP,
    CSV,
  };

  OutputFormat ParseOutputFormat(const std::string& value)
  {
    if (value == "cpp")
    {
      return OutputFormat::CPP;
    }
    if (value == "csv")
    {
      return OutputFormat::CSV;
    }
    throw std::runtime_error("unknown output format '" + value + "' (expected cpp or csv)");
  }

  void PrintCppRoster(const std::vector<TeamStats>& derived)
  {
    std::cout << "// Paste into a roster header:\n\n";
    for (const TeamStats& stat : derived)
    {
      std::cout << "  inline TeamStats " << MakeIdentifier(stat.name) << "()\n";
      std::cout << "  {\n";
      std::cout << "    TeamStats s;\n";
      std::cout << "    s.name = \"" << stat.name << "\";\n";
      std::cout << "    s.city = \"" << stat.city << "\";\n";
      std::cout << "    s.state = \"" << stat.state << "\";\n";
      std::cout << "    s.region = \"" << stat.region << "\";\n";
      std::cout << std::fixed << std::setprecision(1);
      std::cout << "    s.attack = " << stat.attack << ";\n";
      std::cout << "    s.defense = " << stat.defense << ";\n";
      std::cout << "    s.midfield = " << stat.midfield << ";\n";
      std::cout << "    s.discipline = " << stat.discipline << ";\n";
      std::cout << "    s.aggression = " << stat.aggression << ";\n";
      std::cout << "    s.form = " << stat.form << ";\n";
      std::cout << "    s.stamina = " << stat.stamina << ";\n";
      std::cout << "    s.morale = " << stat.morale << ";\n";
      std::cout << "    return s;\n";
      std::cout << "  }\n\n";
    }
  }

  void PrintCsvRoster(const std::vector<TeamStats>& derived)
  {
    std::cout << "name,attack,defense,midfield,discipline,aggression,form,stamina,morale,city,"
                 "state,region\n";
    std::cout << std::fixed << std::setprecision(1);
    for (const TeamStats& stat : derived)
    {
      std::cout << stat.name << ',' << stat.attack << ',' << stat.defense << ',' << stat.midfield
                << ',' << stat.discipline << ',' << stat.aggression << ',' << stat.form << ','
                << stat.stamina << ',' << stat.morale << ',' << stat.city << ',' << stat.state
                << ',' << stat.region << '\n';
    }
  }

  void PrintSummary(const std::vector<TeamStats>& derived)
  {
    std::cerr << std::left << std::setw(20) << "Team" << std::right << std::setw(6) << "ATT"
              << std::setw(6) << "DEF" << std::setw(6) << "MID" << std::setw(6) << "DISC"
              << std::setw(6) << "AGG" << "\n";
    for (const TeamStats& stat : derived)
    {
      std::cerr << std::left << std::setw(20) << stat.name << std::right << std::fixed
                << std::setprecision(1) << std::setw(6) << stat.attack << std::setw(6)
                << stat.defense << std::setw(6) << stat.midfield << std::setw(6) << stat.discipline
                << std::setw(6) << stat.aggression << "\n";
    }
    std::cerr << "\n";
  }

  void PrintUsage()
  {
    std::cerr << "usage: footbsim_team_stats_tool <input.csv> [output_format]\n\n"
              << "output_format is 'cpp' (default) or 'csv' -- selects how the\n"
              << "derived roster is printed: 'cpp' pastes TeamStats factory\n"
              << "functions ready for a roster header, 'csv' prints\n"
              << "name,attack,defense,midfield,discipline,aggression,form,stamina,\n"
              << "morale,city,state,region rows ready to feed back into another tool\n"
              << "or load at runtime.\n\n"
              << "CSV columns of the INPUT file (one header row, then one row per team):\n"
              << "  name,matches,wins,draws,losses,goals_for,goals_against,shots,\n"
              << "  shots_on_target,shots_against,shots_on_target_against,\n"
              << "  possession_pct,pass_accuracy_pct,fouls,corners,yellow_cards,\n"
              << "  red_cards,expected_goals,expected_goals_against,league_offset,\n"
              << "  city,state,region\n"
              << "Columns are matched by header name, in any order. Other columns\n"
              << "are ignored.\n\n"
              << "All counting stats (expected goals included) are SEASON TOTALS,\n"
              << "except possession_pct and pass_accuracy_pct, which are the team's\n"
              << "season AVERAGE percentage.\n"
              << "shots_against/shots_on_target_against are totals faced (i.e. what\n"
              << "opponents managed against this team), not this team's own shots.\n"
              << "city/state/region are identity/metadata (state as its 2-letter\n"
              << "Brazilian abbreviation, region as one of North/Northeast/\n"
              << "Central-West/Southeast/South), passed straight through to the\n"
              << "output untouched -- they play no part in deriving stats.\n\n"
              << "Rows are ranked relative to other rows sharing the same\n"
              << "league_offset -- that's how multiple divisions can live in one\n"
              << "file: each distinct league_offset value is z-scored only against\n"
              << "its own rows (mixing divisions into one z-score would defeat the\n"
              << "within-batch ranking), then that division's resulting\n"
              << "attack/defense/midfield is shifted by its league_offset and\n"
              << "re-clamped to [5,95] -- e.g. 0.0 for a reference division and a\n"
              << "negative offset for a weaker one, so both land on one shared\n"
              << "absolute scale. discipline/aggression are style, not competitive\n"
              << "strength, so they're unaffected by the offset. A division with\n"
              << "only one row (or an unpaired league_offset) comes back exactly\n"
              << "50 on everything, since it can only be compared to itself.\n\n"
              << "Teams with fewer than 38 matches (e.g. a 19-round first phase) are\n"
              << "pulled toward 50 before the offset is applied, since over fewer\n"
              << "games more of the spread between teams is luck.\n\n"
              << "attack/defense/midfield/discipline/aggression are derived; form,\n"
              << "stamina and morale can't be (they're dynamic, not season constants),\n"
              << "so they come back at the engine's TeamStats defaults (0 / 100 / 50). Edit\n"
              << "those by hand afterward if you want non-neutral values.\n\n"
              << "See data/teams_a_2026.csv for a filled-in example.\n";
  }

  int Run(const std::vector<std::string>& args)
  {
    if (args.size() < 2)
    {
      PrintUsage();
      return EXIT_FAILURE;
    }

    const std::string& input_path{ args.at(1) };
    const std::vector<TeamRow> rows = LoadTeams(input_path);
    if (rows.empty())
    {
      std::cerr << "error: no teams found in " << input_path << "\n";
      return EXIT_FAILURE;
    }

    const OutputFormat format =
      args.size() >= 3 ? ParseOutputFormat(args.at(2)) : OutputFormat::CPP;

    const std::vector<TeamStats> derived = DeriveByDivision(rows);

    // The human-readable summary always goes to stderr, not stdout, so
    // stdout stays clean for whichever export format was requested (e.g.
    // `footbsim_team_stats_tool in.csv csv > roster.csv` should produce a
    // valid CSV file, not that file with a table pasted above it).
    PrintSummary(derived);

    switch (format)
    {
    case OutputFormat::CPP:
      PrintCppRoster(derived);
      break;
    case OutputFormat::CSV:
      PrintCsvRoster(derived);
      break;
    }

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
