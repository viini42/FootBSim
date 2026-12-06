#include "fbs/match_engine.hpp"
#include "fbs/team_config.hpp"
#include "fbs/team_stats.hpp"

#include <catch2/catch_test_macros.hpp>

using fbs::AttackFactors;
using fbs::TeamConfig;
using fbs::TeamStats;

TEST_CASE("higher attack stat yields higher effective attack", "[effective_stats]")
{
  TeamStats weak;
  weak.attack = 40;
  weak.form = 0;

  TeamStats strong = weak;
  strong.attack = 80;

  const double eff_weak = fbs::EffectiveAttack(weak, AttackFactors{});
  const double eff_strong = fbs::EffectiveAttack(strong, AttackFactors{});

  CHECK(eff_strong > eff_weak);
}

TEST_CASE("stamina decay reduces effective stats over the match", "[effective_stats][stamina]")
{
  TeamStats stats;
  stats.attack = 70;
  stats.form = 0;

  const double early = fbs::StaminaDecayFactor(stats.stamina, /*minute=*/5);
  const double late = fbs::StaminaDecayFactor(stats.stamina, /*minute=*/90);

  CHECK(late <= early);

  const double eff_early = fbs::EffectiveAttack(stats, AttackFactors{ .stamina = early });
  const double eff_late = fbs::EffectiveAttack(stats, AttackFactors{ .stamina = late });
  CHECK(eff_late <= eff_early);
}

TEST_CASE("poor stamina teams decay faster than fit teams", "[stamina]")
{
  const double fit_decay = fbs::StaminaDecayFactor(/*baseStamina=*/95.0, /*minute=*/90);
  const double tired_decay = fbs::StaminaDecayFactor(/*baseStamina=*/40.0, /*minute=*/90);

  CHECK(tired_decay < fit_decay);
}

TEST_CASE("home advantage multiplier increases effective attack",
          "[effective_stats][home_advantage]")
{
  TeamStats stats;
  stats.attack = 60;
  stats.form = 0;

  const double neutral = fbs::EffectiveAttack(stats, AttackFactors{ .home = 1.0 });
  const double boosted = fbs::EffectiveAttack(stats, AttackFactors{ .home = 1.15 });

  CHECK(boosted > neutral);
}

TEST_CASE("weather penalty reduces effective attack but not below floor",
          "[effective_stats][weather]")
{
  TeamStats stats;
  stats.attack = 50;
  stats.form = 0;

  const double clear = fbs::EffectiveAttack(stats, AttackFactors{ .weather = 1.0 });
  const double stormy = fbs::EffectiveAttack(stats, AttackFactors{ .weather = 0.8 });

  CHECK(stormy < clear);
  CHECK(stormy >= 1.0); // floor enforced by std::max in EffectiveAttack
}

TEST_CASE("aggression trades off attack against defense", "[aggression]")
{
  // Neutral aggression (50) leaves both factors unchanged.
  CHECK(fbs::AggressionAttackFactor(50.0) == 1.0);
  CHECK(fbs::AggressionDefenseFactor(50.0) == 1.0);

  // Attacking tactics (aggression -> 100) boost attack but weaken defense.
  CHECK(fbs::AggressionAttackFactor(100.0) > 1.0);
  CHECK(fbs::AggressionDefenseFactor(100.0) < 1.0);

  // Defensive tactics (aggression -> 0) do the reverse.
  CHECK(fbs::AggressionAttackFactor(0.0) < 1.0);
  CHECK(fbs::AggressionDefenseFactor(0.0) > 1.0);
}

TEST_CASE("aggression factors stay bounded for out-of-range input", "[aggression]")
{
  CHECK(fbs::AggressionAttackFactor(-50.0) == fbs::AggressionAttackFactor(0.0));
  CHECK(fbs::AggressionAttackFactor(200.0) == fbs::AggressionAttackFactor(100.0));
}

TEST_CASE("aggression pressure factor increases with aggression", "[aggression]")
{
  CHECK(fbs::AggressionPressureFactor(50.0) == 1.0);
  CHECK(fbs::AggressionPressureFactor(100.0) > fbs::AggressionPressureFactor(50.0));
  CHECK(fbs::AggressionPressureFactor(0.0) < fbs::AggressionPressureFactor(50.0));
}

TEST_CASE("EffectiveAggression applies the formation offset and clamps to [0,100]",
          "[effective_stats][formation]")
{
  TeamStats stats;
  stats.aggression = 50.0;

  const TeamConfig balanced{ .stats = stats, .formation = fbs::Formation::FOUR_FOUR_TWO };
  const TeamConfig attacking{ .stats = stats, .formation = fbs::Formation::FOUR_THREE_THREE };
  const TeamConfig defensive{ .stats = stats, .formation = fbs::Formation::FIVE_THREE_TWO };

  CHECK(fbs::EffectiveAggression(balanced) == 50.0);
  CHECK(fbs::EffectiveAggression(attacking) > 50.0);
  CHECK(fbs::EffectiveAggression(defensive) < 50.0);

  TeamStats extreme;
  extreme.aggression = 95.0;
  const TeamConfig extreme_attacking{ .stats = extreme,
                                      .formation = fbs::Formation::FOUR_THREE_THREE };
  CHECK(fbs::EffectiveAggression(extreme_attacking) == 100.0); // clamped, not 110
}
