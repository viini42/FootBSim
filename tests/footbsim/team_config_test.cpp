#include "fbs/team_config.hpp"

#include <gtest/gtest.h>

namespace
{
  TEST(TeamConfigTest, FormationAggressionOffsetEscalatesFromDefensiveToAttacking)
  {
    const double defensive{ fbs::FormationAggressionOffset(fbs::Formation::FIVE_THREE_TWO) };
    const double balanced{ fbs::FormationAggressionOffset(fbs::Formation::FOUR_FOUR_TWO) };
    const double possession{ fbs::FormationAggressionOffset(fbs::Formation::THREE_FIVE_TWO) };
    const double attacking{ fbs::FormationAggressionOffset(fbs::Formation::FOUR_THREE_THREE) };

    EXPECT_DOUBLE_EQ(balanced, 0.0);
    EXPECT_LT(defensive, balanced);
    EXPECT_LT(balanced, possession);
    EXPECT_LT(possession, attacking);
  }

  TEST(TeamConfigTest, PressIntensityStaminaCostIncreasesWithIntensityAndMediumIsNoOp)
  {
    const double low{ fbs::PressIntensityStaminaCost(fbs::PressIntensity::LOW_BLOCK) };
    const double medium{ fbs::PressIntensityStaminaCost(fbs::PressIntensity::MEDIUM) };
    const double high{ fbs::PressIntensityStaminaCost(fbs::PressIntensity::HIGH_PRESS) };

    EXPECT_DOUBLE_EQ(medium, 0.0);
    EXPECT_LT(low, medium);
    EXPECT_LT(medium, high);
  }

  TEST(TeamConfigTest, PressIntensityFoulMultiplierIncreasesWithIntensity)
  {
    const double low{ fbs::PressIntensityFoulMultiplier(fbs::PressIntensity::LOW_BLOCK) };
    const double medium{ fbs::PressIntensityFoulMultiplier(fbs::PressIntensity::MEDIUM) };
    const double high{ fbs::PressIntensityFoulMultiplier(fbs::PressIntensity::HIGH_PRESS) };

    EXPECT_DOUBLE_EQ(medium, 1.0);
    EXPECT_LT(low, medium);
    EXPECT_LT(medium, high);
  }

  TEST(TeamConfigTest, TempoAdvanceMultiplierIncreasesFromPatientToDirect)
  {
    const double patient{ fbs::TempoAdvanceMultiplier(fbs::Tempo::PATIENT) };
    const double balanced{ fbs::TempoAdvanceMultiplier(fbs::Tempo::BALANCED) };
    const double direct{ fbs::TempoAdvanceMultiplier(fbs::Tempo::DIRECT) };

    EXPECT_DOUBLE_EQ(balanced, 1.0);
    EXPECT_LT(patient, balanced);
    EXPECT_LT(balanced, direct);
  }
} // namespace
