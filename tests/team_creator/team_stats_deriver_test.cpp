#include "fbs/tc/team_stats_deriver.hpp"

#include <gtest/gtest.h>

namespace
{
  fbs::tc::TeamRawStats MakeRaw(std::string name)
  {
    fbs::tc::TeamRawStats raw{};
    raw.name = std::move(name);
    raw.matches = 38;
    raw.wins = 15;
    raw.draws = 10;
    raw.losses = 13;
    raw.goals_for = 50;
    raw.goals_against = 45;
    raw.shots = 400;
    raw.shots_on_target = 140;
    raw.shots_against = 400;
    raw.shots_on_target_against = 140;
    raw.possession_pct = 50.0;
    raw.pass_accuracy_pct = 85.0;
    raw.fouls = 400;
    raw.corners = 180;
    raw.yellow_cards = 70;
    raw.red_cards = 3;
    return raw;
  }

  // Strong and weak sides differing only in even-valued totals, so a half season keeps
  // exactly the same per-game rates.
  std::vector<fbs::tc::TeamRawStats> MakeStrongAndWeak(int matches)
  {
    const int half{ 38 / matches };
    fbs::tc::TeamRawStats strong{ MakeRaw("Strong FC") };
    strong.matches = matches;
    strong.shots_on_target = 200 / half;
    strong.goals_for = 70 / half;
    strong.wins = 24 / half;
    strong.draws = 8 / half;
    strong.losses = 6 / half;
    fbs::tc::TeamRawStats weak{ MakeRaw("Weak FC") };
    weak.matches = matches;
    weak.shots_on_target = 100 / half;
    weak.goals_for = 30 / half;
    weak.wins = 6 / half;
    weak.draws = 8 / half;
    weak.losses = 24 / half;
    return { strong, weak };
  }

  TEST(TeamStatsDeriverTest, SingleTeamOnItsOwnComesBackExactlyAverage)
  {
    const std::vector<fbs::tc::TeamRawStats> teams{ MakeRaw("Solo FC") };

    const std::vector<fbs::TeamStats> derived{ fbs::tc::DeriveTeamStats(teams, 0.0) };

    ASSERT_EQ(derived.size(), 1U);
    EXPECT_EQ(derived.at(0).name, "Solo FC");
    EXPECT_DOUBLE_EQ(derived.at(0).attack, 50.0);
    EXPECT_DOUBLE_EQ(derived.at(0).defense, 50.0);
    EXPECT_DOUBLE_EQ(derived.at(0).midfield, 50.0);
    EXPECT_DOUBLE_EQ(derived.at(0).discipline, 50.0);
    EXPECT_DOUBLE_EQ(derived.at(0).aggression, 50.0);
  }

  TEST(TeamStatsDeriverTest, IdentityFieldsArePassedThrough)
  {
    fbs::tc::TeamRawStats raw{ MakeRaw("Grêmio") };
    raw.tla = "GRE";
    raw.city = "Porto Alegre";
    raw.state = "RS";
    raw.region = "South";

    const std::vector<fbs::TeamStats> derived{ fbs::tc::DeriveTeamStats({ raw }, 0.0) };

    ASSERT_EQ(derived.size(), 1U);
    EXPECT_EQ(derived.at(0).tla, "GRE");
    EXPECT_EQ(derived.at(0).city, "Porto Alegre");
    EXPECT_EQ(derived.at(0).state, "RS");
    EXPECT_EQ(derived.at(0).region, "South");
  }

  TEST(TeamStatsDeriverTest, BetterAttackingOutputAndResultsScoreHigherOnAttack)
  {
    fbs::tc::TeamRawStats strong{ MakeRaw("Strong FC") };
    strong.shots_on_target = 220;
    strong.goals_for = 80;
    strong.wins = 28;
    strong.draws = 5;
    strong.losses = 5;
    fbs::tc::TeamRawStats weak{ MakeRaw("Weak FC") };
    weak.shots_on_target = 90;
    weak.goals_for = 30;
    weak.wins = 5;
    weak.draws = 5;
    weak.losses = 28;

    const std::vector<fbs::TeamStats> derived{ fbs::tc::DeriveTeamStats({ strong, weak }, 0.0) };

    ASSERT_EQ(derived.size(), 2U);
    EXPECT_GT(derived.at(0).attack, derived.at(1).attack);
  }

  TEST(TeamStatsDeriverTest, ConcedingFarMoreShotsOnTargetScoresLowerOnDefense)
  {
    fbs::tc::TeamRawStats solid{ MakeRaw("Solid FC") };
    solid.shots_on_target_against = 80;
    solid.goals_against = 20;
    fbs::tc::TeamRawStats leaky{ MakeRaw("Leaky FC") };
    leaky.shots_on_target_against = 220;
    leaky.goals_against = 70;

    const std::vector<fbs::TeamStats> derived{ fbs::tc::DeriveTeamStats({ solid, leaky }, 0.0) };

    ASSERT_EQ(derived.size(), 2U);
    EXPECT_GT(derived.at(0).defense, derived.at(1).defense);
  }

  TEST(TeamStatsDeriverTest, MoreCardsAndFoulsPerGameScoreLowerOnDiscipline)
  {
    fbs::tc::TeamRawStats clean{ MakeRaw("Clean FC") };
    clean.yellow_cards = 40;
    clean.red_cards = 1;
    clean.fouls = 300;
    fbs::tc::TeamRawStats dirty{ MakeRaw("Dirty FC") };
    dirty.yellow_cards = 100;
    dirty.red_cards = 8;
    dirty.fouls = 550;

    const std::vector<fbs::TeamStats> derived{ fbs::tc::DeriveTeamStats({ clean, dirty }, 0.0) };

    ASSERT_EQ(derived.size(), 2U);
    EXPECT_GT(derived.at(0).discipline, derived.at(1).discipline);
  }

  TEST(TeamStatsDeriverTest, DerivedStatsStayWithinBandEvenForExtremeInputs)
  {
    fbs::tc::TeamRawStats dominant{ MakeRaw("Dominant FC") };
    dominant.shots_on_target = 400;
    dominant.goals_for = 150;
    dominant.wins = 38;
    dominant.draws = 0;
    dominant.losses = 0;
    dominant.shots_on_target_against = 5;
    dominant.goals_against = 2;
    fbs::tc::TeamRawStats hopeless{ MakeRaw("Hopeless FC") };
    hopeless.shots_on_target = 10;
    hopeless.goals_for = 5;
    hopeless.wins = 0;
    hopeless.draws = 0;
    hopeless.losses = 38;
    hopeless.shots_on_target_against = 400;
    hopeless.goals_against = 150;

    const std::vector<fbs::TeamStats> derived{ fbs::tc::DeriveTeamStats({ dominant, hopeless },
                                                                        0.0) };

    for (const fbs::TeamStats& stats : derived)
    {
      EXPECT_GE(stats.attack, 5.0);
      EXPECT_LE(stats.attack, 95.0);
      EXPECT_GE(stats.defense, 5.0);
      EXPECT_LE(stats.defense, 95.0);
    }
  }

  TEST(TeamStatsDeriverTest, LeagueStrengthOffsetShiftsQualityButNotStyle)
  {
    const std::vector<fbs::tc::TeamRawStats> teams{ MakeRaw("Team A"), MakeRaw("Team B") };

    const std::vector<fbs::TeamStats> baseline{ fbs::tc::DeriveTeamStats(teams, 0.0) };
    const std::vector<fbs::TeamStats> shifted{ fbs::tc::DeriveTeamStats(teams, -8.0) };

    ASSERT_EQ(shifted.size(), baseline.size());
    for (std::size_t i{ 0 }; i < baseline.size(); ++i)
    {
      EXPECT_DOUBLE_EQ(shifted.at(i).attack, baseline.at(i).attack - 8.0);
      EXPECT_DOUBLE_EQ(shifted.at(i).defense, baseline.at(i).defense - 8.0);
      EXPECT_DOUBLE_EQ(shifted.at(i).midfield, baseline.at(i).midfield - 8.0);
      EXPECT_DOUBLE_EQ(shifted.at(i).discipline, baseline.at(i).discipline);
      EXPECT_DOUBLE_EQ(shifted.at(i).aggression, baseline.at(i).aggression);
    }
  }

  TEST(TeamStatsDeriverTest, LeagueStrengthOffsetStaysClampedAtTheExtremes)
  {
    const std::vector<fbs::tc::TeamRawStats> teams{ MakeRaw("Team A"), MakeRaw("Team B") };

    const std::vector<fbs::TeamStats> pushed_down{ fbs::tc::DeriveTeamStats(teams, -100.0) };
    const std::vector<fbs::TeamStats> pushed_up{ fbs::tc::DeriveTeamStats(teams, 100.0) };

    for (const fbs::TeamStats& stats : pushed_down)
    {
      EXPECT_DOUBLE_EQ(stats.attack, 5.0);
      EXPECT_DOUBLE_EQ(stats.defense, 5.0);
      EXPECT_DOUBLE_EQ(stats.midfield, 5.0);
    }
    for (const fbs::TeamStats& stats : pushed_up)
    {
      EXPECT_DOUBLE_EQ(stats.attack, 95.0);
      EXPECT_DOUBLE_EQ(stats.defense, 95.0);
      EXPECT_DOUBLE_EQ(stats.midfield, 95.0);
    }
  }

  TEST(TeamStatsDeriverTest, HalfSeasonIsPulledTowardTheAverage)
  {
    const std::vector<fbs::TeamStats> full{ fbs::tc::DeriveTeamStats(MakeStrongAndWeak(38), 0.0) };

    const std::vector<fbs::TeamStats> half{ fbs::tc::DeriveTeamStats(MakeStrongAndWeak(19), 0.0) };

    // reliability(n) = n / (n + 20), relative to a full 38-match season.
    const double expected_shrink{ (19.0 / 39.0) / (38.0 / 58.0) };
    ASSERT_EQ(half.size(), full.size());
    for (std::size_t i{ 0 }; i < full.size(); ++i)
    {
      EXPECT_NEAR(half.at(i).attack - 50.0, expected_shrink * (full.at(i).attack - 50.0), 1e-9);
      EXPECT_NEAR(half.at(i).defense - 50.0, expected_shrink * (full.at(i).defense - 50.0), 1e-9);
      EXPECT_NEAR(half.at(i).midfield - 50.0, expected_shrink * (full.at(i).midfield - 50.0), 1e-9);
    }
    EXPECT_GT(half.at(0).attack, half.at(1).attack);
  }

  TEST(TeamStatsDeriverTest, HalfSeasonShrinksBeforeTheLeagueOffsetIsApplied)
  {
    const std::vector<fbs::TeamStats> baseline{ fbs::tc::DeriveTeamStats(MakeStrongAndWeak(19),
                                                                         0.0) };

    const std::vector<fbs::TeamStats> shifted{ fbs::tc::DeriveTeamStats(MakeStrongAndWeak(19),
                                                                        -16.0) };

    ASSERT_EQ(shifted.size(), baseline.size());
    for (std::size_t i{ 0 }; i < baseline.size(); ++i)
    {
      EXPECT_DOUBLE_EQ(shifted.at(i).attack, baseline.at(i).attack - 16.0);
    }
  }

  TEST(TeamStatsDeriverTest, SeasonLongerThanFullIsNotStretched)
  {
    std::vector<fbs::tc::TeamRawStats> long_season{ MakeStrongAndWeak(38) };
    for (fbs::tc::TeamRawStats& raw : long_season)
    {
      raw.matches = 76;
      raw.shots_on_target *= 2;
      raw.goals_for *= 2;
      raw.goals_against *= 2;
      raw.shots_on_target_against *= 2;
      raw.wins *= 2;
      raw.draws *= 2;
      raw.losses *= 2;
      raw.fouls *= 2;
      raw.corners *= 2;
      raw.shots *= 2;
      raw.yellow_cards *= 2;
      raw.red_cards *= 2;
    }
    const std::vector<fbs::TeamStats> full{ fbs::tc::DeriveTeamStats(MakeStrongAndWeak(38), 0.0) };

    const std::vector<fbs::TeamStats> longer{ fbs::tc::DeriveTeamStats(long_season, 0.0) };

    ASSERT_EQ(longer.size(), full.size());
    for (std::size_t i{ 0 }; i < full.size(); ++i)
    {
      EXPECT_NEAR(longer.at(i).attack, full.at(i).attack, 1e-9);
      EXPECT_NEAR(longer.at(i).defense, full.at(i).defense, 1e-9);
    }
  }

  TEST(TeamStatsDeriverTest, FormStaminaAndMoraleAreLeftAtNeutralDefaults)
  {
    const std::vector<fbs::tc::TeamRawStats> teams{ MakeRaw("Team A"), MakeRaw("Team B") };

    const std::vector<fbs::TeamStats> derived{ fbs::tc::DeriveTeamStats(teams, 0.0) };

    for (const fbs::TeamStats& stats : derived)
    {
      EXPECT_DOUBLE_EQ(stats.form, 0.0);
      EXPECT_DOUBLE_EQ(stats.stamina, 100.0);
      EXPECT_DOUBLE_EQ(stats.morale, 50.0);
    }
  }

  TEST(TeamStatsDeriverTest, DeriveByDivisionKeepsRowOrder)
  {
    const std::vector<fbs::tc::TeamRow> rows{
      { .stats = MakeRaw("A1"), .league_offset = 0.0 },
      { .stats = MakeRaw("B1"), .league_offset = -8.0 },
      { .stats = MakeRaw("A2"), .league_offset = 0.0 },
      { .stats = MakeRaw("B2"), .league_offset = -8.0 },
    };

    const std::vector<fbs::TeamStats> derived{ fbs::tc::DeriveByDivision(rows) };

    ASSERT_EQ(derived.size(), 4U);
    EXPECT_EQ(derived.at(0).name, "A1");
    EXPECT_EQ(derived.at(1).name, "B1");
    EXPECT_EQ(derived.at(2).name, "A2");
    EXPECT_EQ(derived.at(3).name, "B2");
  }

  TEST(TeamStatsDeriverTest, DeriveByDivisionRanksEachDivisionOnlyAgainstItself)
  {
    const std::vector<fbs::tc::TeamRawStats> pair{ MakeStrongAndWeak(38) };
    const std::vector<fbs::tc::TeamRow> rows{
      { .stats = pair.at(0), .league_offset = 0.0 },
      { .stats = pair.at(1), .league_offset = 0.0 },
      { .stats = pair.at(0), .league_offset = -8.0 },
      { .stats = pair.at(1), .league_offset = -8.0 },
    };

    const std::vector<fbs::TeamStats> derived{ fbs::tc::DeriveByDivision(rows) };
    const std::vector<fbs::TeamStats> alone{ fbs::tc::DeriveTeamStats(pair, 0.0) };

    ASSERT_EQ(derived.size(), 4U);
    EXPECT_DOUBLE_EQ(derived.at(0).attack, alone.at(0).attack);
    EXPECT_DOUBLE_EQ(derived.at(1).attack, alone.at(1).attack);
    EXPECT_DOUBLE_EQ(derived.at(2).attack, alone.at(0).attack - 8.0);
    EXPECT_DOUBLE_EQ(derived.at(3).attack, alone.at(1).attack - 8.0);
  }

  TEST(TeamStatsDeriverTest, DeriveByDivisionOfNoRowsIsEmpty)
  {
    EXPECT_TRUE(fbs::tc::DeriveByDivision({}).empty());
  }
} // namespace
