#include "fbs/tc/team_csv.hpp"

#include <gtest/gtest.h>

namespace
{
  constexpr std::string_view HEADER{
    "name,tla,matches,wins,draws,losses,goals_for,goals_against,shots,shots_on_target,"
    "shots_against,shots_on_target_against,possession_pct,pass_accuracy_pct,fouls,corners,"
    "yellow_cards,red_cards,expected_goals,expected_goals_against,league_offset,city,state,region"
  };
  constexpr std::string_view ROW{
    "Grêmio,GRE,38,15,10,13,50,45,400,140,410,150,52.5,85.1,420,180,70,3,48.25,44.5,-8,Porto "
    "Alegre,RS,South"
  };

  std::vector<fbs::tc::TeamRow> Read(const std::string& csv)
  {
    std::istringstream in{ csv };
    return fbs::tc::ReadTeamRows(in);
  }

  TEST(TeamCsvTest, ReadsEveryRequiredColumn)
  {
    const std::vector<fbs::tc::TeamRow> rows{ Read(std::format("{}\n{}\n", HEADER, ROW)) };

    ASSERT_EQ(rows.size(), 1U);
    const fbs::tc::TeamRawStats& t{ rows.at(0).stats };
    EXPECT_EQ(t.name, "Grêmio");
    EXPECT_EQ(t.tla, "GRE");
    EXPECT_EQ(t.matches, 38);
    EXPECT_EQ(t.wins, 15);
    EXPECT_EQ(t.draws, 10);
    EXPECT_EQ(t.losses, 13);
    EXPECT_EQ(t.goals_for, 50);
    EXPECT_EQ(t.goals_against, 45);
    EXPECT_EQ(t.shots, 400);
    EXPECT_EQ(t.shots_on_target, 140);
    EXPECT_EQ(t.shots_against, 410);
    EXPECT_EQ(t.shots_on_target_against, 150);
    EXPECT_DOUBLE_EQ(t.possession_pct, 52.5);
    EXPECT_DOUBLE_EQ(t.pass_accuracy_pct, 85.1);
    EXPECT_EQ(t.fouls, 420);
    EXPECT_EQ(t.corners, 180);
    EXPECT_EQ(t.yellow_cards, 70);
    EXPECT_EQ(t.red_cards, 3);
    EXPECT_DOUBLE_EQ(t.expected_goals, 48.25);
    EXPECT_DOUBLE_EQ(t.expected_goals_against, 44.5);
    EXPECT_EQ(t.city, "Porto Alegre");
    EXPECT_EQ(t.state, "RS");
    EXPECT_EQ(t.region, "South");
    EXPECT_DOUBLE_EQ(rows.at(0).league_offset, -8.0);
  }

  TEST(TeamCsvTest, MatchesColumnsByNameAndIgnoresExtraColumns)
  {
    const std::string csv{ std::format("points,{},big_chances\n99,{},12\n", HEADER, ROW) };

    const std::vector<fbs::tc::TeamRow> rows{ Read(csv) };

    ASSERT_EQ(rows.size(), 1U);
    EXPECT_EQ(rows.at(0).stats.name, "Grêmio");
    EXPECT_EQ(rows.at(0).stats.matches, 38);
  }

  TEST(TeamCsvTest, SkipsBlankLines)
  {
    const std::vector<fbs::tc::TeamRow> rows{ Read(
      std::format("\n{}\n\n{}\n\n{}\n", HEADER, ROW, ROW)) };

    EXPECT_EQ(rows.size(), 2U);
  }

  TEST(TeamCsvTest, HeaderOnlyGivesNoRows)
  {
    const std::vector<fbs::tc::TeamRow> rows{ Read(std::string{ HEADER }) };

    EXPECT_TRUE(rows.empty());
  }

  TEST(TeamCsvTest, EmptyInputGivesNoRows)
  {
    EXPECT_TRUE(Read("").empty());
  }

  TEST(TeamCsvTest, MissingColumnThrows)
  {
    const std::string header{ std::string{ HEADER }.substr(std::string_view{ "name," }.size()) };

    EXPECT_THROW(std::ignore = Read(header), std::runtime_error);
  }

  TEST(TeamCsvTest, RowWithWrongFieldCountThrows)
  {
    EXPECT_THROW(std::ignore = Read(std::format("{}\n{},extra\n", HEADER, ROW)),
                 std::runtime_error);
  }

  TEST(TeamCsvTest, NonNumericFieldThrows)
  {
    std::string row{ ROW };
    row.replace(row.find(",38,"), 4, ",xx,");

    EXPECT_THROW(std::ignore = Read(std::format("{}\n{}\n", HEADER, row)), std::invalid_argument);
  }

  TEST(TeamCsvTest, LoadMissingFileThrows)
  {
    EXPECT_THROW(std::ignore = fbs::tc::LoadTeamRows("/nonexistent/footbsim/teams.csv"),
                 std::runtime_error);
  }
} // namespace
