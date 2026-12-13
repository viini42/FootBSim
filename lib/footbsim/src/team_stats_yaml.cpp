#include "fbs/team_stats_yaml.hpp"

#include "fbs/core/assert.hpp"

#include <yaml-cpp/yaml.h>

namespace
{

  constexpr std::string_view NAME_KEY{ "name" };
  constexpr std::string_view TLA_KEY{ "tla" };
  constexpr std::string_view CITY_KEY{ "city" };
  constexpr std::string_view STATE_KEY{ "state" };
  constexpr std::string_view REGION_KEY{ "region" };
  constexpr std::string_view ATTACK_KEY{ "attack" };
  constexpr std::string_view DEFENSE_KEY{ "defense" };
  constexpr std::string_view MIDFIELD_KEY{ "midfield" };
  constexpr std::string_view DISCIPLINE_KEY{ "discipline" };
  constexpr std::string_view AGGRESSION_KEY{ "aggression" };
  constexpr std::string_view FORM_KEY{ "form" };
  constexpr std::string_view STAMINA_KEY{ "stamina" };
  constexpr std::string_view MORALE_KEY{ "morale" };

  constexpr std::string_view TEAM_FILE_EXTENSION{ ".yaml" };
  constexpr std::size_t TLA_LENGTH{ 3 };

  // Reads fields from a YAML map, remembering the first failure so a whole
  // TeamStats can be filled before checking for errors once.
  class FieldReader
  {
  public:
    explicit FieldReader(const YAML::Node& root) : m_root{ root } {}

    std::string String(std::string_view key)
    {
      const std::optional<YAML::Node> node{ Field(key) };
      if (!node)
      {
        return {};
      }
      return node->Scalar();
    }

    double Number(std::string_view key)
    {
      const std::optional<YAML::Node> node{ Field(key) };
      double value{ 0.0 };
      if (node && !YAML::convert<double>::decode(*node, value))
      {
        Fail(fbs::TeamYamlError::INVALID_VALUE);
      }
      return value;
    }

    [[nodiscard]] std::optional<fbs::TeamYamlError> Error() const { return m_error; }

  private:
    std::optional<YAML::Node> Field(std::string_view key)
    {
      for (const std::pair<YAML::Node, YAML::Node>& entry : m_root)
      {
        if (entry.first.Scalar() != key)
        {
          continue;
        }
        if (!entry.second.IsScalar())
        {
          Fail(fbs::TeamYamlError::INVALID_VALUE);
          return std::nullopt;
        }
        return entry.second;
      }
      Fail(fbs::TeamYamlError::MISSING_FIELD);
      return std::nullopt;
    }

    void Fail(fbs::TeamYamlError error)
    {
      if (!m_error)
      {
        m_error = error;
      }
    }

    YAML::Node m_root;
    std::optional<fbs::TeamYamlError> m_error;
  };

  std::expected<std::string, fbs::TeamYamlError> ReadFile(const std::filesystem::path& path)
  {
    const std::ifstream file{ path };
    if (!file)
    {
      return std::unexpected{ fbs::TeamYamlError::CANNOT_OPEN_FILE };
    }
    std::ostringstream text;
    text << file.rdbuf();
    return text.str();
  }

  // yaml-cpp reports syntax errors only by throwing, so this is where its
  // exceptions become the TeamYamlError the public API promises.
  std::expected<YAML::Node, fbs::TeamYamlError> ParseYaml(const std::string& text)
  {
    try
    {
      return YAML::Load(text);
    }
    catch (const YAML::Exception&)
    {
      return std::unexpected{ fbs::TeamYamlError::INVALID_YAML };
    }
  }

  bool IsValidTla(std::string_view tla)
  {
    return tla.size() == TLA_LENGTH &&
           std::ranges::all_of(tla, [](char c) { return c >= 'A' && c <= 'Z'; });
  }

  std::expected<fbs::TeamStats, fbs::TeamYamlError> ReadTeamStats(const YAML::Node& root)
  {
    if (!root.IsMap())
    {
      return std::unexpected{ fbs::TeamYamlError::INVALID_YAML };
    }

    FieldReader reader{ root };
    fbs::TeamStats stats;
    stats.name = reader.String(NAME_KEY);
    stats.tla = reader.String(TLA_KEY);
    stats.city = reader.String(CITY_KEY);
    stats.state = reader.String(STATE_KEY);
    stats.region = reader.String(REGION_KEY);
    stats.attack = reader.Number(ATTACK_KEY);
    stats.defense = reader.Number(DEFENSE_KEY);
    stats.midfield = reader.Number(MIDFIELD_KEY);
    stats.discipline = reader.Number(DISCIPLINE_KEY);
    stats.aggression = reader.Number(AGGRESSION_KEY);
    stats.form = reader.Number(FORM_KEY);
    stats.stamina = reader.Number(STAMINA_KEY);
    stats.morale = reader.Number(MORALE_KEY);

    if (const std::optional<fbs::TeamYamlError> error{ reader.Error() })
    {
      return std::unexpected{ *error };
    }
    if (stats.name.empty() || !IsValidTla(stats.tla))
    {
      return std::unexpected{ fbs::TeamYamlError::INVALID_VALUE };
    }
    return stats;
  }

  void EmitField(YAML::Emitter& out, std::string_view key, const std::string& value)
  {
    out << YAML::Key << std::string{ key } << YAML::Value << value;
  }

  void EmitField(YAML::Emitter& out, std::string_view key, double value)
  {
    out << YAML::Key << std::string{ key } << YAML::Value << value;
  }

  std::string ToYaml(const fbs::TeamStats& stats)
  {
    YAML::Emitter out;
    out << YAML::BeginMap;
    EmitField(out, NAME_KEY, stats.name);
    EmitField(out, TLA_KEY, stats.tla);
    EmitField(out, CITY_KEY, stats.city);
    EmitField(out, STATE_KEY, stats.state);
    EmitField(out, REGION_KEY, stats.region);
    EmitField(out, ATTACK_KEY, stats.attack);
    EmitField(out, DEFENSE_KEY, stats.defense);
    EmitField(out, MIDFIELD_KEY, stats.midfield);
    EmitField(out, DISCIPLINE_KEY, stats.discipline);
    EmitField(out, AGGRESSION_KEY, stats.aggression);
    EmitField(out, FORM_KEY, stats.form);
    EmitField(out, STAMINA_KEY, stats.stamina);
    EmitField(out, MORALE_KEY, stats.morale);
    out << YAML::EndMap;
    FBS_ASSERT(out.good(), "YAML emitter failed: {}", out.GetLastError());
    return std::string{ out.c_str() } + '\n';
  }

} // namespace

std::string_view fbs::TeamYamlErrorMessage(TeamYamlError error) noexcept
{
  switch (error)
  {
  case TeamYamlError::CANNOT_OPEN_FILE:
    return "cannot open file";
  case TeamYamlError::CANNOT_WRITE_FILE:
    return "cannot write file";
  case TeamYamlError::NOT_A_DIRECTORY:
    return "not a directory";
  case TeamYamlError::INVALID_YAML:
    return "not a valid YAML map";
  case TeamYamlError::MISSING_FIELD:
    return "missing field";
  case TeamYamlError::INVALID_VALUE:
    return "invalid field value";
  }
  return "unknown error";
}

std::expected<fbs::TeamStats, fbs::TeamYamlError>
fbs::LoadTeamStats(const std::filesystem::path& path)
{
  return ReadFile(path).and_then(ParseYaml).and_then(ReadTeamStats);
}

std::expected<std::vector<fbs::TeamStats>, fbs::TeamYamlError>
fbs::LoadTeamStatsDirectory(const std::filesystem::path& directory)
{
  std::error_code error;
  if (!std::filesystem::is_directory(directory, error))
  {
    return std::unexpected{ TeamYamlError::NOT_A_DIRECTORY };
  }

  std::vector<std::filesystem::path> files;
  for (const std::filesystem::directory_entry& entry :
       std::filesystem::directory_iterator{ directory, error })
  {
    if (entry.is_regular_file(error) && entry.path().extension() == TEAM_FILE_EXTENSION)
    {
      files.push_back(entry.path());
    }
  }
  if (error)
  {
    return std::unexpected{ TeamYamlError::CANNOT_OPEN_FILE };
  }
  std::ranges::sort(files);

  std::vector<TeamStats> teams;
  teams.reserve(files.size());
  for (const std::filesystem::path& file : files)
  {
    std::expected<TeamStats, TeamYamlError> team{ LoadTeamStats(file) };
    if (!team)
    {
      return std::unexpected{ team.error() };
    }
    teams.push_back(std::move(*team));
  }
  return teams;
}

std::expected<void, fbs::TeamYamlError> fbs::SaveTeamStats(const TeamStats& stats,
                                                           const std::filesystem::path& path)
{
  std::ofstream file{ path };
  if (!file)
  {
    return std::unexpected{ TeamYamlError::CANNOT_WRITE_FILE };
  }
  file << ToYaml(stats);
  if (!file)
  {
    return std::unexpected{ TeamYamlError::CANNOT_WRITE_FILE };
  }
  return {};
}
