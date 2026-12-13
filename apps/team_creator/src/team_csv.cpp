#include "fbs/tc/team_csv.hpp"

namespace
{

  constexpr std::array<std::string_view, 24> REQUIRED_COLUMNS{
    "name",           "tla",
    "matches",        "wins",
    "draws",          "losses",
    "goals_for",      "goals_against",
    "shots",          "shots_on_target",
    "shots_against",  "shots_on_target_against",
    "possession_pct", "pass_accuracy_pct",
    "fouls",          "corners",
    "yellow_cards",   "red_cards",
    "expected_goals", "expected_goals_against",
    "league_offset",  "city",
    "state",          "region",
  };

  using ColumnIndex = std::map<std::string, std::size_t, std::less<>>;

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

  fbs::tc::TeamRow ParseTeamRow(const std::vector<std::string>& fields, const ColumnIndex& columns)
  {
    const auto field{ [&](std::string_view name) -> const std::string&
                      { return fields.at(columns.find(name)->second); } };

    fbs::tc::TeamRow row;
    fbs::tc::TeamRawStats& t{ row.stats };
    t.name = field("name");
    t.tla = field("tla");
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

} // namespace

std::vector<fbs::tc::TeamRow> fbs::tc::ReadTeamRows(std::istream& in)
{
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
      throw std::runtime_error(std::format("line {}: expected {} columns, got {}",
                                           line_number,
                                           columns->size(),
                                           fields.size()));
    }
    rows.push_back(ParseTeamRow(fields, *columns));
  }
  return rows;
}

std::vector<fbs::tc::TeamRow> fbs::tc::LoadTeamRows(const std::filesystem::path& path)
{
  std::ifstream in{ path };
  if (!in)
  {
    throw std::runtime_error("could not open input file: " + path.string());
  }
  return ReadTeamRows(in);
}
