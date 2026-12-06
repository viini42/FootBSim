#include "fbs/team_stats_deriver.hpp"

#include <gtest/gtest.h>

namespace
{
  fbs::TeamRawStats MakeRaw(std::string name)
  {
    fbs::TeamRawStats raw{};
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

  TEST(TeamStatsDeriverTest, SingleTeamOnItsOwnComesBackExactlyAverage)
  {
    const std::vector<fbs::TeamRawStats> teams{ MakeRaw("Solo FC") };

    const std::vector<fbs::TeamStats> derived{ fbs::DeriveTeamStats(teams, 0.0) };

    ASSERT_EQ(derived.size(), 1U);
    EXPECT_EQ(derived.at(0).name, "Solo FC");
    EXPECT_DOUBLE_EQ(derived.at(0).attack, 50.0);
    EXPECT_DOUBLE_EQ(derived.at(0).defense, 50.0);
    EXPECT_DOUBLE_EQ(derived.at(0).midfield, 50.0);
    EXPECT_DOUBLE_EQ(derived.at(0).discipline, 50.0);
    EXPECT_DOUBLE_EQ(derived.at(0).aggression, 50.0);
  }

  TEST(TeamStatsDeriverTest, BetterAttackingOutputAndResultsScoreHigherOnAttack)
  {
    fbs::TeamRawStats strong{ MakeRaw("Strong FC") };
    strong.shots_on_target = 220;
    strong.goals_for = 80;
    strong.wins = 28;
    strong.draws = 5;
    strong.losses = 5;
    fbs::TeamRawStats weak{ MakeRaw("Weak FC") };
    weak.shots_on_target = 90;
    weak.goals_for = 30;
    weak.wins = 5;
    weak.draws = 5;
    weak.losses = 28;

    const std::vector<fbs::TeamStats> derived{ fbs::DeriveTeamStats({ strong, weak }, 0.0) };

    ASSERT_EQ(derived.size(), 2U);
    EXPECT_GT(derived.at(0).attack, derived.at(1).attack);
  }

  TEST(TeamStatsDeriverTest, ConcedingFarMoreShotsOnTargetScoresLowerOnDefense)
  {
    fbs::TeamRawStats solid{ MakeRaw("Solid FC") };
    solid.shots_on_target_against = 80;
    solid.goals_against = 20;
    fbs::TeamRawStats leaky{ MakeRaw("Leaky FC") };
    leaky.shots_on_target_against = 220;
    leaky.goals_against = 70;

    const std::vector<fbs::TeamStats> derived{ fbs::DeriveTeamStats({ solid, leaky }, 0.0) };

    ASSERT_EQ(derived.size(), 2U);
    EXPECT_GT(derived.at(0).defense, derived.at(1).defense);
  }

  TEST(TeamStatsDeriverTest, MoreCardsAndFoulsPerGameScoreLowerOnDiscipline)
  {
    fbs::TeamRawStats clean{ MakeRaw("Clean FC") };
    clean.yellow_cards = 40;
    clean.red_cards = 1;
    clean.fouls = 300;
    fbs::TeamRawStats dirty{ MakeRaw("Dirty FC") };
    dirty.yellow_cards = 100;
    dirty.red_cards = 8;
    dirty.fouls = 550;

    const std::vector<fbs::TeamStats> derived{ fbs::DeriveTeamStats({ clean, dirty }, 0.0) };

    ASSERT_EQ(derived.size(), 2U);
    EXPECT_GT(derived.at(0).discipline, derived.at(1).discipline);
  }

  TEST(TeamStatsDeriverTest, DerivedStatsStayWithinBandEvenForExtremeInputs)
  {
    fbs::TeamRawStats dominant{ MakeRaw("Dominant FC") };
    dominant.shots_on_target = 400;
    dominant.goals_for = 150;
    dominant.wins = 38;
    dominant.draws = 0;
    dominant.losses = 0;
    dominant.shots_on_target_against = 5;
    dominant.goals_against = 2;
    fbs::TeamRawStats hopeless{ MakeRaw("Hopeless FC") };
    hopeless.shots_on_target = 10;
    hopeless.goals_for = 5;
    hopeless.wins = 0;
    hopeless.draws = 0;
    hopeless.losses = 38;
    hopeless.shots_on_target_against = 400;
    hopeless.goals_against = 150;

    const std::vector<fbs::TeamStats> derived{ fbs::DeriveTeamStats({ dominant, hopeless }, 0.0) };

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
    const std::vector<fbs::TeamRawStats> teams{ MakeRaw("Team A"), MakeRaw("Team B") };

    const std::vector<fbs::TeamStats> baseline{ fbs::DeriveTeamStats(teams, 0.0) };
    const std::vector<fbs::TeamStats> shifted{ fbs::DeriveTeamStats(teams, -8.0) };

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
    const std::vector<fbs::TeamRawStats> teams{ MakeRaw("Team A"), MakeRaw("Team B") };

    const std::vector<fbs::TeamStats> pushed_down{ fbs::DeriveTeamStats(teams, -100.0) };
    const std::vector<fbs::TeamStats> pushed_up{ fbs::DeriveTeamStats(teams, 100.0) };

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

  TEST(TeamStatsDeriverTest, FormStaminaAndMoraleAreLeftAtNeutralDefaults)
  {
    const std::vector<fbs::TeamRawStats> teams{ MakeRaw("Team A"), MakeRaw("Team B") };

    const std::vector<fbs::TeamStats> derived{ fbs::DeriveTeamStats(teams, 0.0) };

    for (const fbs::TeamStats& stats : derived)
    {
      EXPECT_DOUBLE_EQ(stats.form, 0.0);
      EXPECT_DOUBLE_EQ(stats.stamina, 100.0);
      EXPECT_DOUBLE_EQ(stats.morale, 50.0);
    }
  }
} // namespace
