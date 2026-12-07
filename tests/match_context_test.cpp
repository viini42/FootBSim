#include "fbs/match_context.hpp"
#include "fbs/team_stats.hpp"

#include <gtest/gtest.h>

namespace
{
  fbs::TeamStats MakeLocatedTeam(std::string city, std::string state, std::string region)
  {
    fbs::TeamStats stats{};
    stats.city = std::move(city);
    stats.state = std::move(state);
    stats.region = std::move(region);
    return stats;
  }

  TEST(MatchContextTest, HomeAdvantageNoneAppliesNoBoost)
  {
    EXPECT_DOUBLE_EQ(fbs::HomeAdvantageMultiplier(fbs::HomeAdvantageLevel::NONE), 1.0);
  }

  TEST(MatchContextTest, HomeAdvantageMultiplierIncreasesWithLevel)
  {
    const double none{ fbs::HomeAdvantageMultiplier(fbs::HomeAdvantageLevel::NONE) };
    const double slight{ fbs::HomeAdvantageMultiplier(fbs::HomeAdvantageLevel::SLIGHT) };
    const double moderate{ fbs::HomeAdvantageMultiplier(fbs::HomeAdvantageLevel::MODERATE) };
    const double strong{ fbs::HomeAdvantageMultiplier(fbs::HomeAdvantageLevel::STRONG) };
    const double maximum{ fbs::HomeAdvantageMultiplier(fbs::HomeAdvantageLevel::MAXIMUM) };

    EXPECT_LT(none, slight);
    EXPECT_LT(slight, moderate);
    EXPECT_LT(moderate, strong);
    EXPECT_LT(strong, maximum);
  }

  TEST(MatchContextTest, RefereeStyleBalancedAppliesNoAdjustment)
  {
    EXPECT_DOUBLE_EQ(fbs::RefereeStrictnessMultiplier(fbs::RefereeStyle::BALANCED), 1.0);
  }

  TEST(MatchContextTest, RefereeStrictnessMultiplierIncreasesWithStyle)
  {
    const double lenient{ fbs::RefereeStrictnessMultiplier(fbs::RefereeStyle::LENIENT) };
    const double balanced{ fbs::RefereeStrictnessMultiplier(fbs::RefereeStyle::BALANCED) };
    const double strict{ fbs::RefereeStrictnessMultiplier(fbs::RefereeStyle::STRICT) };
    const double very_strict{ fbs::RefereeStrictnessMultiplier(fbs::RefereeStyle::VERY_STRICT) };

    EXPECT_LT(lenient, balanced);
    EXPECT_LT(balanced, strict);
    EXPECT_LT(strict, very_strict);
  }

  TEST(MatchContextTest, TravelFatigueSameCityAppliesNoPenalty)
  {
    EXPECT_DOUBLE_EQ(fbs::TravelFatiguePenalty(fbs::TravelFatigueLevel::SAME_CITY), 0.0);
  }

  TEST(MatchContextTest, TravelFatiguePenaltyIncreasesWithDistance)
  {
    // A different state (a neighboring state, same region) is a shorter trip
    // than a different region (which spans multiple states), so the penalty
    // ordering is city < state < region here, not alphabetical/declaration
    // order.
    const double same_city{ fbs::TravelFatiguePenalty(fbs::TravelFatigueLevel::SAME_CITY) };
    const double city{ fbs::TravelFatiguePenalty(fbs::TravelFatigueLevel::DIFFERENT_CITY) };
    const double state{ fbs::TravelFatiguePenalty(fbs::TravelFatigueLevel::DIFFERENT_STATE) };
    const double region{ fbs::TravelFatiguePenalty(fbs::TravelFatigueLevel::DIFFERENT_REGION) };
    const double country{ fbs::TravelFatiguePenalty(fbs::TravelFatigueLevel::DIFFERENT_COUNTRY) };

    EXPECT_LT(same_city, city);
    EXPECT_LT(city, state);
    EXPECT_LT(state, region);
    EXPECT_LT(region, country);
  }

  TEST(MatchContextTest, TravelFatigueStaysSmallNudgeEvenAtItsLargest)
  {
    // This is meant as light seasoning on the simulation, not a dominant
    // factor -- guard against it creeping up into something that swings
    // matches on its own.
    const double country{ fbs::TravelFatiguePenalty(fbs::TravelFatigueLevel::DIFFERENT_COUNTRY) };

    EXPECT_LE(country, 15.0);
  }

  TEST(MatchContextTest, DerivesSameCityForSameCityDerby)
  {
    const fbs::TeamStats home{ MakeLocatedTeam("Rio de Janeiro", "RJ", "Southeast") };
    const fbs::TeamStats away{ MakeLocatedTeam("Rio de Janeiro", "RJ", "Southeast") };

    const fbs::MatchContext context{ home, away };

    EXPECT_EQ(context.travel_fatigue, fbs::TravelFatigueLevel::SAME_CITY);
  }

  TEST(MatchContextTest, DerivesDifferentCityForSameStateDifferentCityTrip)
  {
    const fbs::TeamStats home{ MakeLocatedTeam("São Paulo", "SP", "Southeast") };
    const fbs::TeamStats away{ MakeLocatedTeam("Santos", "SP", "Southeast") };

    const fbs::MatchContext context{ home, away };

    EXPECT_EQ(context.travel_fatigue, fbs::TravelFatigueLevel::DIFFERENT_CITY);
  }

  TEST(MatchContextTest, DerivesDifferentStateForSameRegionDifferentStateTrip)
  {
    const fbs::TeamStats home{ MakeLocatedTeam("Rio de Janeiro", "RJ", "Southeast") };
    const fbs::TeamStats away{ MakeLocatedTeam("São Paulo", "SP", "Southeast") };

    const fbs::MatchContext context{ home, away };

    EXPECT_EQ(context.travel_fatigue, fbs::TravelFatigueLevel::DIFFERENT_STATE);
  }

  TEST(MatchContextTest, DerivesDifferentRegionForCrossRegionTrip)
  {
    const fbs::TeamStats home{ MakeLocatedTeam("Rio de Janeiro", "RJ", "Southeast") };
    const fbs::TeamStats away{ MakeLocatedTeam("Porto Alegre", "RS", "South") };

    const fbs::MatchContext context{ home, away };

    EXPECT_EQ(context.travel_fatigue, fbs::TravelFatigueLevel::DIFFERENT_REGION);
  }

  TEST(MatchContextTest, LeavesEveryOtherFieldAtItsNeutralDefault)
  {
    const fbs::TeamStats home{ MakeLocatedTeam("Rio de Janeiro", "RJ", "Southeast") };
    const fbs::TeamStats away{ MakeLocatedTeam("Porto Alegre", "RS", "South") };

    const fbs::MatchContext context{ home, away };

    EXPECT_EQ(context.home_advantage, fbs::HomeAdvantageLevel::MODERATE);
    EXPECT_EQ(context.weather, fbs::Weather::CLEAR);
    EXPECT_DOUBLE_EQ(context.weather_severity, 0.0);
    EXPECT_EQ(context.referee_strictness, fbs::RefereeStyle::BALANCED);
    EXPECT_EQ(context.stakes, fbs::Stakes::NORMAL);
  }
} // namespace
