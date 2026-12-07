#include "fbs/post_match.hpp"

#include <gtest/gtest.h>

namespace
{
  TEST(PostMatchTest, OutcomeForReadsScoreFromTeamPointOfView)
  {
    EXPECT_EQ(fbs::OutcomeFor(2, 1), fbs::MatchOutcome::WIN);
    EXPECT_EQ(fbs::OutcomeFor(1, 1), fbs::MatchOutcome::DRAW);
    EXPECT_EQ(fbs::OutcomeFor(0, 3), fbs::MatchOutcome::LOSS);
  }

  TEST(PostMatchTest, WinRaisesFormAndMorale)
  {
    fbs::TeamStats won{};

    fbs::ApplyMatchOutcome(won, fbs::MatchOutcome::WIN);

    EXPECT_GT(won.form, 0.0);
    EXPECT_GT(won.morale, 50.0);
  }

  TEST(PostMatchTest, LossLowersFormAndMorale)
  {
    fbs::TeamStats lost{};

    fbs::ApplyMatchOutcome(lost, fbs::MatchOutcome::LOSS);

    EXPECT_LT(lost.form, 0.0);
    EXPECT_LT(lost.morale, 50.0);
  }

  TEST(PostMatchTest, DrawPullsTowardNeutral)
  {
    fbs::TeamStats hot{};
    hot.form = 8.0;
    hot.morale = 90.0;

    fbs::ApplyMatchOutcome(hot, fbs::MatchOutcome::DRAW);

    EXPECT_LT(hot.form, 8.0);
    EXPECT_GT(hot.form, 0.0);
    EXPECT_LT(hot.morale, 90.0);
    EXPECT_GT(hot.morale, 50.0);
  }

  TEST(PostMatchTest, OnlyFormAndMoraleChange)
  {
    fbs::TeamStats stats{};
    stats.name = "Team";
    stats.attack = 61.0;
    stats.defense = 62.0;
    stats.midfield = 63.0;
    stats.stamina = 84.0;
    stats.discipline = 55.0;
    stats.aggression = 45.0;

    fbs::ApplyMatchOutcome(stats, fbs::MatchOutcome::WIN);

    EXPECT_EQ(stats.name, "Team");
    EXPECT_DOUBLE_EQ(stats.attack, 61.0);
    EXPECT_DOUBLE_EQ(stats.defense, 62.0);
    EXPECT_DOUBLE_EQ(stats.midfield, 63.0);
    EXPECT_DOUBLE_EQ(stats.stamina, 84.0);
    EXPECT_DOUBLE_EQ(stats.discipline, 55.0);
    EXPECT_DOUBLE_EQ(stats.aggression, 45.0);
  }

  TEST(PostMatchTest, StreaksConvergeInsideDocumentedRangesWithoutOvershooting)
  {
    fbs::TeamStats winning{};
    fbs::TeamStats losing{};

    for (int i{ 0 }; i < 200; ++i)
    {
      fbs::ApplyMatchOutcome(winning, fbs::MatchOutcome::WIN);
      fbs::ApplyMatchOutcome(losing, fbs::MatchOutcome::LOSS);
    }

    EXPECT_LE(winning.form, 10.0);
    EXPECT_GT(winning.form, 9.9);
    EXPECT_GE(losing.form, -10.0);
    EXPECT_LT(losing.form, -9.9);
    EXPECT_LE(winning.morale, 100.0);
    EXPECT_GE(losing.morale, 0.0);
  }

  TEST(PostMatchTest, ApplyMatchResultCreditsEachSideWithItsOwnResult)
  {
    fbs::TeamStats home{};
    fbs::TeamStats away{};
    fbs::MatchResult result{};
    result.home_goals = 3;
    result.away_goals = 1;

    fbs::ApplyMatchResult(home, away, result);

    EXPECT_GT(home.form, 0.0);
    EXPECT_LT(away.form, 0.0);
    EXPECT_GT(home.morale, away.morale);
  }
} // namespace
