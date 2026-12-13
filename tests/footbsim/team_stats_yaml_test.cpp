#include "fbs/team_stats_yaml.hpp"

#include <gtest/gtest.h>

namespace
{
  constexpr std::string_view FULL_TEAM_YAML{ "name: São Paulo\n"
                                             "tla: SPA\n"
                                             "city: São Paulo\n"
                                             "state: SP\n"
                                             "region: Southeast\n"
                                             "attack: 61.25\n"
                                             "defense: 58.5\n"
                                             "midfield: 55\n"
                                             "discipline: 47.75\n"
                                             "aggression: 52.1\n"
                                             "form: -1.5\n"
                                             "stamina: 100\n"
                                             "morale: 50\n" };

  fbs::TeamStats MakeTeam(std::string name)
  {
    fbs::TeamStats team;
    team.name = std::move(name);
    team.tla = "GRE";
    team.city = "Porto Alegre";
    team.state = "RS";
    team.region = "South";
    team.attack = 61.25;
    team.defense = 58.5;
    team.midfield = 55.0;
    team.discipline = 47.75;
    team.aggression = 52.1;
    team.form = -1.5;
    team.stamina = 99.0;
    team.morale = 51.33;
    return team;
  }

  // Each test gets its own empty directory, so tests never share files.
  class TeamStatsYamlTest : public testing::Test
  {
  protected:
    void SetUp() override
    {
      const testing::TestInfo* info{ testing::UnitTest::GetInstance()->current_test_info() };
      m_dir = std::filesystem::path{ testing::TempDir() } /
              std::format("footbsim_{}_{}", info->test_suite_name(), info->name());
      std::filesystem::remove_all(m_dir);
      std::filesystem::create_directories(m_dir);
    }

    void TearDown() override { std::filesystem::remove_all(m_dir); }

    [[nodiscard]] const std::filesystem::path& Dir() const { return m_dir; }

    [[nodiscard]] std::filesystem::path WriteFile(const std::string& fileName,
                                                  std::string_view content) const
    {
      const std::filesystem::path path{ m_dir / fileName };
      std::ofstream file{ path };
      file << content;
      return path;
    }

  private:
    std::filesystem::path m_dir;
  };

  // Rebuilds FULL_TEAM_YAML without the line of `key`.
  std::string WithoutKey(std::string_view key)
  {
    std::string result;
    std::string_view rest{ FULL_TEAM_YAML };
    while (!rest.empty())
    {
      const std::size_t end{ rest.find('\n') + 1 };
      const std::string_view line{ rest.substr(0, end) };
      if (!line.starts_with(std::format("{}:", key)))
      {
        result += line;
      }
      rest.remove_prefix(end);
    }
    return result;
  }

  TEST_F(TeamStatsYamlTest, LoadReadsEveryField)
  {
    const std::filesystem::path path{ WriteFile("sao_paulo.yaml", FULL_TEAM_YAML) };

    const std::expected<fbs::TeamStats, fbs::TeamYamlError> team{ fbs::LoadTeamStats(path) };

    ASSERT_TRUE(team.has_value());
    EXPECT_EQ(team->name, "São Paulo");
    EXPECT_EQ(team->tla, "SPA");
    EXPECT_EQ(team->city, "São Paulo");
    EXPECT_EQ(team->state, "SP");
    EXPECT_EQ(team->region, "Southeast");
    EXPECT_DOUBLE_EQ(team->attack, 61.25);
    EXPECT_DOUBLE_EQ(team->defense, 58.5);
    EXPECT_DOUBLE_EQ(team->midfield, 55.0);
    EXPECT_DOUBLE_EQ(team->discipline, 47.75);
    EXPECT_DOUBLE_EQ(team->aggression, 52.1);
    EXPECT_DOUBLE_EQ(team->form, -1.5);
    EXPECT_DOUBLE_EQ(team->stamina, 100.0);
    EXPECT_DOUBLE_EQ(team->morale, 50.0);
  }

  TEST_F(TeamStatsYamlTest, LoadIgnoresUnknownKeys)
  {
    const std::filesystem::path path{
      WriteFile("team.yaml", std::string{ FULL_TEAM_YAML } + "nickname: Tricolor\n")
    };

    const std::expected<fbs::TeamStats, fbs::TeamYamlError> team{ fbs::LoadTeamStats(path) };

    ASSERT_TRUE(team.has_value());
    EXPECT_EQ(team->name, "São Paulo");
  }

  TEST_F(TeamStatsYamlTest, SaveThenLoadGivesTheSameTeam)
  {
    const fbs::TeamStats original{ MakeTeam("Grêmio") };
    const std::filesystem::path path{ Dir() / "gremio.yaml" };

    const std::expected<void, fbs::TeamYamlError> saved{ fbs::SaveTeamStats(original, path) };
    const std::expected<fbs::TeamStats, fbs::TeamYamlError> loaded{ fbs::LoadTeamStats(path) };

    ASSERT_TRUE(saved.has_value());
    ASSERT_TRUE(loaded.has_value());
    EXPECT_EQ(loaded->name, original.name);
    EXPECT_EQ(loaded->tla, original.tla);
    EXPECT_EQ(loaded->city, original.city);
    EXPECT_EQ(loaded->state, original.state);
    EXPECT_EQ(loaded->region, original.region);
    EXPECT_DOUBLE_EQ(loaded->attack, original.attack);
    EXPECT_DOUBLE_EQ(loaded->defense, original.defense);
    EXPECT_DOUBLE_EQ(loaded->midfield, original.midfield);
    EXPECT_DOUBLE_EQ(loaded->discipline, original.discipline);
    EXPECT_DOUBLE_EQ(loaded->aggression, original.aggression);
    EXPECT_DOUBLE_EQ(loaded->form, original.form);
    EXPECT_DOUBLE_EQ(loaded->stamina, original.stamina);
    EXPECT_DOUBLE_EQ(loaded->morale, original.morale);
  }

  TEST_F(TeamStatsYamlTest, SaveReplacesAnExistingFile)
  {
    const std::filesystem::path path{ WriteFile("team.yaml", "old content that is not YAML: [") };

    const std::expected<void, fbs::TeamYamlError> saved{ fbs::SaveTeamStats(MakeTeam("New FC"),
                                                                            path) };
    const std::expected<fbs::TeamStats, fbs::TeamYamlError> loaded{ fbs::LoadTeamStats(path) };

    ASSERT_TRUE(saved.has_value());
    ASSERT_TRUE(loaded.has_value());
    EXPECT_EQ(loaded->name, "New FC");
  }

  TEST_F(TeamStatsYamlTest, SaveIntoMissingDirectoryReportsCannotWriteFile)
  {
    const std::filesystem::path path{ Dir() / "missing" / "team.yaml" };

    const std::expected<void, fbs::TeamYamlError> saved{ fbs::SaveTeamStats(MakeTeam("A"), path) };

    ASSERT_FALSE(saved.has_value());
    EXPECT_EQ(saved.error(), fbs::TeamYamlError::CANNOT_WRITE_FILE);
  }

  TEST_F(TeamStatsYamlTest, LoadMissingFileReportsCannotOpenFile)
  {
    const std::expected<fbs::TeamStats, fbs::TeamYamlError> team{ fbs::LoadTeamStats(
      Dir() / "missing.yaml") };

    ASSERT_FALSE(team.has_value());
    EXPECT_EQ(team.error(), fbs::TeamYamlError::CANNOT_OPEN_FILE);
  }

  TEST_F(TeamStatsYamlTest, LoadMalformedYamlReportsInvalidYaml)
  {
    const std::filesystem::path path{ WriteFile("team.yaml", "name: [unclosed\n") };

    const std::expected<fbs::TeamStats, fbs::TeamYamlError> team{ fbs::LoadTeamStats(path) };

    ASSERT_FALSE(team.has_value());
    EXPECT_EQ(team.error(), fbs::TeamYamlError::INVALID_YAML);
  }

  TEST_F(TeamStatsYamlTest, LoadNonMapDocumentReportsInvalidYaml)
  {
    const std::filesystem::path path{ WriteFile("team.yaml", "- just\n- a list\n") };

    const std::expected<fbs::TeamStats, fbs::TeamYamlError> team{ fbs::LoadTeamStats(path) };

    ASSERT_FALSE(team.has_value());
    EXPECT_EQ(team.error(), fbs::TeamYamlError::INVALID_YAML);
  }

  TEST_F(TeamStatsYamlTest, LoadEmptyFileReportsInvalidYaml)
  {
    const std::filesystem::path path{ WriteFile("team.yaml", "") };

    const std::expected<fbs::TeamStats, fbs::TeamYamlError> team{ fbs::LoadTeamStats(path) };

    ASSERT_FALSE(team.has_value());
    EXPECT_EQ(team.error(), fbs::TeamYamlError::INVALID_YAML);
  }

  class TeamStatsYamlMissingFieldTest : public TeamStatsYamlTest,
                                        public testing::WithParamInterface<std::string_view>
  {
  };

  TEST_P(TeamStatsYamlMissingFieldTest, LoadWithoutTheFieldReportsMissingField)
  {
    const std::filesystem::path path{ WriteFile("team.yaml", WithoutKey(GetParam())) };

    const std::expected<fbs::TeamStats, fbs::TeamYamlError> team{ fbs::LoadTeamStats(path) };

    ASSERT_FALSE(team.has_value());
    EXPECT_EQ(team.error(), fbs::TeamYamlError::MISSING_FIELD);
  }

  INSTANTIATE_TEST_SUITE_P(EveryField,
                           TeamStatsYamlMissingFieldTest,
                           testing::Values("name",
                                           "tla",
                                           "city",
                                           "state",
                                           "region",
                                           "attack",
                                           "defense",
                                           "midfield",
                                           "discipline",
                                           "aggression",
                                           "form",
                                           "stamina",
                                           "morale"));

  TEST_F(TeamStatsYamlTest, LoadNonNumericStatReportsInvalidValue)
  {
    const std::filesystem::path path{ WriteFile("team.yaml",
                                                WithoutKey("attack") + "attack: strong\n") };

    const std::expected<fbs::TeamStats, fbs::TeamYamlError> team{ fbs::LoadTeamStats(path) };

    ASSERT_FALSE(team.has_value());
    EXPECT_EQ(team.error(), fbs::TeamYamlError::INVALID_VALUE);
  }

  TEST_F(TeamStatsYamlTest, LoadNestedValueReportsInvalidValue)
  {
    const std::filesystem::path path{ WriteFile("team.yaml",
                                                WithoutKey("city") + "city: [a, b]\n") };

    const std::expected<fbs::TeamStats, fbs::TeamYamlError> team{ fbs::LoadTeamStats(path) };

    ASSERT_FALSE(team.has_value());
    EXPECT_EQ(team.error(), fbs::TeamYamlError::INVALID_VALUE);
  }

  TEST_F(TeamStatsYamlTest, LoadEmptyNameReportsInvalidValue)
  {
    const std::filesystem::path path{ WriteFile("team.yaml", WithoutKey("name") + "name: ''\n") };

    const std::expected<fbs::TeamStats, fbs::TeamYamlError> team{ fbs::LoadTeamStats(path) };

    ASSERT_FALSE(team.has_value());
    EXPECT_EQ(team.error(), fbs::TeamYamlError::INVALID_VALUE);
  }

  class TeamStatsYamlInvalidTlaTest : public TeamStatsYamlTest,
                                      public testing::WithParamInterface<std::string_view>
  {
  };

  TEST_P(TeamStatsYamlInvalidTlaTest, LoadReportsInvalidValue)
  {
    const std::filesystem::path path{
      WriteFile("team.yaml", WithoutKey("tla") + std::format("tla: '{}'\n", GetParam()))
    };

    const std::expected<fbs::TeamStats, fbs::TeamYamlError> team{ fbs::LoadTeamStats(path) };

    ASSERT_FALSE(team.has_value());
    EXPECT_EQ(team.error(), fbs::TeamYamlError::INVALID_VALUE);
  }

  INSTANTIATE_TEST_SUITE_P(BadTlas,
                           TeamStatsYamlInvalidTlaTest,
                           testing::Values("", "SP", "SPFC", "spa", "S1A", "SÃO"));

  TEST_F(TeamStatsYamlTest, LoadDirectoryReadsYamlFilesInFileNameOrder)
  {
    ASSERT_TRUE(fbs::SaveTeamStats(MakeTeam("Zebra FC"), Dir() / "a_zebra.yaml").has_value());
    ASSERT_TRUE(fbs::SaveTeamStats(MakeTeam("Alpha FC"), Dir() / "b_alpha.yaml").has_value());
    std::ignore = WriteFile("notes.txt", "not a team");
    std::filesystem::create_directory(Dir() / "nested.yaml");

    const std::expected<std::vector<fbs::TeamStats>, fbs::TeamYamlError> teams{
      fbs::LoadTeamStatsDirectory(Dir())
    };

    ASSERT_TRUE(teams.has_value());
    ASSERT_EQ(teams->size(), 2U);
    EXPECT_EQ(teams->at(0).name, "Zebra FC");
    EXPECT_EQ(teams->at(1).name, "Alpha FC");
  }

  TEST_F(TeamStatsYamlTest, LoadEmptyDirectoryGivesNoTeams)
  {
    const std::expected<std::vector<fbs::TeamStats>, fbs::TeamYamlError> teams{
      fbs::LoadTeamStatsDirectory(Dir())
    };

    ASSERT_TRUE(teams.has_value());
    EXPECT_TRUE(teams->empty());
  }

  TEST_F(TeamStatsYamlTest, LoadDirectoryStopsAtFirstBadFile)
  {
    ASSERT_TRUE(fbs::SaveTeamStats(MakeTeam("Good FC"), Dir() / "good.yaml").has_value());
    std::ignore = WriteFile("bad.yaml", WithoutKey("morale"));

    const std::expected<std::vector<fbs::TeamStats>, fbs::TeamYamlError> teams{
      fbs::LoadTeamStatsDirectory(Dir())
    };

    ASSERT_FALSE(teams.has_value());
    EXPECT_EQ(teams.error(), fbs::TeamYamlError::MISSING_FIELD);
  }

  TEST_F(TeamStatsYamlTest, LoadDirectoryOnMissingPathReportsNotADirectory)
  {
    const std::expected<std::vector<fbs::TeamStats>, fbs::TeamYamlError> teams{
      fbs::LoadTeamStatsDirectory(Dir() / "missing")
    };

    ASSERT_FALSE(teams.has_value());
    EXPECT_EQ(teams.error(), fbs::TeamYamlError::NOT_A_DIRECTORY);
  }

  TEST_F(TeamStatsYamlTest, LoadDirectoryOnFileReportsNotADirectory)
  {
    const std::filesystem::path path{ WriteFile("team.yaml", FULL_TEAM_YAML) };

    const std::expected<std::vector<fbs::TeamStats>, fbs::TeamYamlError> teams{
      fbs::LoadTeamStatsDirectory(path)
    };

    ASSERT_FALSE(teams.has_value());
    EXPECT_EQ(teams.error(), fbs::TeamYamlError::NOT_A_DIRECTORY);
  }

  class TeamYamlErrorTest : public testing::TestWithParam<fbs::TeamYamlError>
  {
  };

  TEST_P(TeamYamlErrorTest, ErrorHasAMessage)
  {
    EXPECT_FALSE(fbs::TeamYamlErrorMessage(GetParam()).empty());
  }

  INSTANTIATE_TEST_SUITE_P(EveryError,
                           TeamYamlErrorTest,
                           testing::Values(fbs::TeamYamlError::CANNOT_OPEN_FILE,
                                           fbs::TeamYamlError::CANNOT_WRITE_FILE,
                                           fbs::TeamYamlError::NOT_A_DIRECTORY,
                                           fbs::TeamYamlError::INVALID_YAML,
                                           fbs::TeamYamlError::MISSING_FIELD,
                                           fbs::TeamYamlError::INVALID_VALUE));
} // namespace
