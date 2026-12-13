#include "fbs/match_context.hpp"
#include "fbs/match_engine.hpp"
#include "fbs/team_config.hpp"
#include "fbs/team_stats.hpp"
#include "fbs/tuning.hpp"

#include <gtest/gtest.h>

namespace
{
  fbs::TeamStats MakeTeam(std::string name)
  {
    fbs::TeamStats stats{};
    stats.name = std::move(name);
    stats.attack = 65;
    stats.defense = 60;
    stats.midfield = 62;
    stats.form = 1;
    stats.stamina = 85;
    stats.discipline = 55;
    stats.morale = 65;
    return stats;
  }

  fbs::TeamConfig MakeConfig(fbs::TeamStats stats)
  {
    return fbs::TeamConfig{ .stats = std::make_shared<fbs::TeamStats>(std::move(stats)) };
  }

  double EvenDuel(double effectiveAttacker, double effectiveDefender)
  {
    return fbs::DuelProbability(effectiveAttacker,
                                effectiveDefender,
                                fbs::tuning::ZONE_DUEL_STEEPNESS,
                                0.0);
  }

  // ---- Effective stats ------------------------------------------------------

  TEST(EffectiveStatsTest, HigherAttackStatYieldsHigherEffectiveAttack)
  {
    fbs::TeamStats weak{};
    weak.attack = 40;
    weak.form = 0;
    fbs::TeamStats strong{ weak };
    strong.attack = 80;

    const double eff_weak{ fbs::EffectiveAttack(weak, fbs::AttackFactors{}) };
    const double eff_strong{ fbs::EffectiveAttack(strong, fbs::AttackFactors{}) };

    EXPECT_GT(eff_strong, eff_weak);
  }

  TEST(EffectiveStatsTest, StaminaDecayReducesEffectiveStatsOverTheMatch)
  {
    fbs::TeamStats stats{};
    stats.attack = 70;
    stats.form = 0;

    const double early{ fbs::StaminaDecayFactor(stats.stamina, /*minute=*/5) };
    const double late{ fbs::StaminaDecayFactor(stats.stamina, /*minute=*/90) };
    const double eff_early{ fbs::EffectiveAttack(stats, fbs::AttackFactors{ .stamina = early }) };
    const double eff_late{ fbs::EffectiveAttack(stats, fbs::AttackFactors{ .stamina = late }) };

    EXPECT_LE(late, early);
    EXPECT_LE(eff_late, eff_early);
  }

  TEST(EffectiveStatsTest, PoorStaminaTeamsDecayFasterThanFitTeams)
  {
    const double fit_decay{ fbs::StaminaDecayFactor(/*baseStamina=*/95.0, /*minute=*/90) };
    const double tired_decay{ fbs::StaminaDecayFactor(/*baseStamina=*/40.0, /*minute=*/90) };

    EXPECT_LT(tired_decay, fit_decay);
  }

  TEST(EffectiveStatsTest, HomeAdvantageMultiplierIncreasesEffectiveAttack)
  {
    fbs::TeamStats stats{};
    stats.attack = 60;
    stats.form = 0;

    const double neutral{ fbs::EffectiveAttack(stats, fbs::AttackFactors{ .home = 1.0 }) };
    const double boosted{ fbs::EffectiveAttack(stats, fbs::AttackFactors{ .home = 1.15 }) };

    EXPECT_GT(boosted, neutral);
  }

  TEST(EffectiveStatsTest, WeatherPenaltyReducesEffectiveAttackButNotBelowFloor)
  {
    fbs::TeamStats stats{};
    stats.attack = 50;
    stats.form = 0;

    const double clear{ fbs::EffectiveAttack(stats, fbs::AttackFactors{ .weather = 1.0 }) };
    const double stormy{ fbs::EffectiveAttack(stats, fbs::AttackFactors{ .weather = 0.8 }) };

    EXPECT_LT(stormy, clear);
    EXPECT_GE(stormy, 1.0); // floor enforced by std::max in EffectiveAttack
  }

  TEST(EffectiveStatsTest, NeutralAggressionLeavesBothFactorsUnchanged)
  {
    EXPECT_DOUBLE_EQ(fbs::AggressionAttackFactor(50.0), 1.0);
    EXPECT_DOUBLE_EQ(fbs::AggressionDefenseFactor(50.0), 1.0);
  }

  TEST(EffectiveStatsTest, AttackingAggressionBoostsAttackButWeakensDefense)
  {
    EXPECT_GT(fbs::AggressionAttackFactor(100.0), 1.0);
    EXPECT_LT(fbs::AggressionDefenseFactor(100.0), 1.0);
  }

  TEST(EffectiveStatsTest, DefensiveAggressionWeakensAttackButBoostsDefense)
  {
    EXPECT_LT(fbs::AggressionAttackFactor(0.0), 1.0);
    EXPECT_GT(fbs::AggressionDefenseFactor(0.0), 1.0);
  }

  TEST(EffectiveStatsTest, AggressionFactorsStayBoundedForOutOfRangeInput)
  {
    EXPECT_DOUBLE_EQ(fbs::AggressionAttackFactor(-50.0), fbs::AggressionAttackFactor(0.0));
    EXPECT_DOUBLE_EQ(fbs::AggressionAttackFactor(200.0), fbs::AggressionAttackFactor(100.0));
  }

  TEST(EffectiveStatsTest, AggressionPressureFactorIncreasesWithAggression)
  {
    EXPECT_DOUBLE_EQ(fbs::AggressionPressureFactor(50.0), 1.0);
    EXPECT_GT(fbs::AggressionPressureFactor(100.0), fbs::AggressionPressureFactor(50.0));
    EXPECT_LT(fbs::AggressionPressureFactor(0.0), fbs::AggressionPressureFactor(50.0));
  }

  TEST(EffectiveStatsTest, EffectiveAggressionAppliesFormationOffset)
  {
    fbs::TeamStats stats{};
    stats.aggression = 50.0;
    const fbs::TeamConfig balanced{ .stats = std::make_shared<fbs::TeamStats>(stats),
                                    .formation = fbs::Formation::FOUR_FOUR_TWO };
    const fbs::TeamConfig attacking{ .stats = std::make_shared<fbs::TeamStats>(stats),
                                     .formation = fbs::Formation::FOUR_THREE_THREE };
    const fbs::TeamConfig defensive{ .stats = std::make_shared<fbs::TeamStats>(stats),
                                     .formation = fbs::Formation::FIVE_THREE_TWO };

    EXPECT_DOUBLE_EQ(fbs::EffectiveAggression(balanced), 50.0);
    EXPECT_GT(fbs::EffectiveAggression(attacking), 50.0);
    EXPECT_LT(fbs::EffectiveAggression(defensive), 50.0);
  }

  TEST(EffectiveStatsTest, EffectiveAggressionClampsToHundred)
  {
    fbs::TeamStats extreme{};
    extreme.aggression = 95.0;
    const fbs::TeamConfig extreme_attacking{ .stats = std::make_shared<fbs::TeamStats>(extreme),
                                             .formation = fbs::Formation::FOUR_THREE_THREE };

    EXPECT_DOUBLE_EQ(fbs::EffectiveAggression(extreme_attacking), 100.0); // clamped, not 110
  }

  // ---- Probabilities --------------------------------------------------------

  TEST(DuelProbabilityTest, SigmoidStaysWithinOpenUnitInterval)
  {
    // Values far enough out to saturate, but small enough that
    // 1 +/- std::exp(...) stays distinguishable from 1.0 in double
    // precision (which would make the bound exact, not just close).
    EXPECT_GT(fbs::Sigmoid(-30.0), 0.0);
    EXPECT_LT(fbs::Sigmoid(-30.0), 0.001);
    EXPECT_LT(fbs::Sigmoid(30.0), 1.0);
    EXPECT_GT(fbs::Sigmoid(30.0), 0.999);
    EXPECT_DOUBLE_EQ(fbs::Sigmoid(0.0), 0.5);
  }

  TEST(DuelProbabilityTest, FavorsTheStrongerSide)
  {
    const double even{ EvenDuel(50.0, 50.0) };
    const double attacker_favored{ EvenDuel(80.0, 40.0) };
    const double defender_favored{ EvenDuel(30.0, 70.0) };

    EXPECT_DOUBLE_EQ(even, 0.5);
    EXPECT_GT(attacker_favored, 0.5);
    EXPECT_LT(defender_favored, 0.5);
  }

  TEST(DuelProbabilityTest, IsMonotonicInTheStatGap)
  {
    const double small_gap{ EvenDuel(55.0, 50.0) };
    const double large_gap{ EvenDuel(90.0, 50.0) };

    EXPECT_GT(large_gap, small_gap);
  }

  TEST(DuelProbabilityTest, NeverLeavesTheUnitInterval)
  {
    const double p{ EvenDuel(500.0, 0.0) };

    EXPECT_GT(p, 0.0);
    EXPECT_LT(p, 1.0);
  }

  // ---- Engine smoke tests ---------------------------------------------------

  TEST(MatchEngineTest, SeededMatchCompletesWithSaneScoreline)
  {
    const fbs::TeamStats home{ MakeTeam("Home FC") };
    const fbs::TeamStats away{ MakeTeam("Away FC") };
    fbs::MatchEngine engine{ MakeConfig(home),
                             MakeConfig(away),
                             fbs::MatchContext{ home, away },
                             /*seed=*/42 };

    const fbs::MatchResult result{ engine.Simulate() };

    ASSERT_FALSE(result.log.empty());
    EXPECT_EQ(result.log.front().type, fbs::EventType::KICKOFF);
    EXPECT_EQ(result.log.back().type, fbs::EventType::FULL_TIME);
    EXPECT_GE(result.home_goals, 0);
    EXPECT_GE(result.away_goals, 0);
    EXPECT_LT(result.home_goals, 15); // sanity ceiling, not a real rule
    EXPECT_LT(result.away_goals, 15);
    EXPECT_EQ(result.home_goals, result.home_state.goals);
    EXPECT_EQ(result.away_goals, result.away_state.goals);
  }

  TEST(MatchEngineTest, SameSeedProducesIdenticalResults)
  {
    const fbs::TeamStats home{ MakeTeam("Home FC") };
    const fbs::TeamStats away{ MakeTeam("Away FC") };
    const fbs::MatchContext context{ home, away };
    fbs::MatchEngine engine_a{ MakeConfig(home), MakeConfig(away), context, /*seed=*/1234 };
    fbs::MatchEngine engine_b{ MakeConfig(home), MakeConfig(away), context, /*seed=*/1234 };

    const fbs::MatchResult a{ engine_a.Simulate() };
    const fbs::MatchResult b{ engine_b.Simulate() };

    EXPECT_EQ(a.home_goals, b.home_goals);
    EXPECT_EQ(a.away_goals, b.away_goals);
    EXPECT_EQ(a.log.size(), b.log.size());
  }

  TEST(MatchEngineTest, MuchStrongerTeamWinsMoreOftenAcrossSeveralSeeds)
  {
    fbs::TeamStats strong{ MakeTeam("Strong FC") };
    strong.attack = 90;
    strong.defense = 85;
    strong.midfield = 88;
    fbs::TeamStats weak{ MakeTeam("Weak FC") };
    weak.attack = 35;
    weak.defense = 30;
    weak.midfield = 32;
    const fbs::MatchContext context{ strong, weak };
    constexpr int TRIALS{ 25 };
    int strong_wins{ 0 };

    for (std::uint64_t seed{ 0 }; seed < TRIALS; ++seed)
    {
      fbs::MatchEngine engine{ MakeConfig(strong), MakeConfig(weak), context, seed };
      const fbs::MatchResult result{ engine.Simulate() };
      if (result.home_goals > result.away_goals)
      {
        ++strong_wins;
      }
    }

    EXPECT_GE(strong_wins, TRIALS * 0.7); // should dominate, not win every single time
  }

  TEST(MatchEngineTest, MoreAggressiveTeamTakesMoreShotsOnAverage)
  {
    fbs::TeamStats attacking{ MakeTeam("Attacking FC") };
    attacking.aggression = 90;
    fbs::TeamStats defensive{ MakeTeam("Defensive FC") };
    defensive.aggression = 10;
    const fbs::MatchContext context{ attacking, defensive };
    constexpr int TRIALS{ 25 };
    int attacking_shots{ 0 };
    int defensive_shots{ 0 };

    for (std::uint64_t seed{ 0 }; seed < TRIALS; ++seed)
    {
      fbs::MatchEngine engine{ MakeConfig(attacking), MakeConfig(defensive), context, seed };
      const fbs::MatchResult result{ engine.Simulate() };
      attacking_shots += result.home_state.shots;
      defensive_shots += result.away_state.shots;
    }

    EXPECT_GT(attacking_shots, defensive_shots);
  }

  TEST(MatchEngineTest, AttackingFormationTakesMoreShotsThanDefensiveFormation)
  {
    const fbs::TeamStats base{ MakeTeam("Team") };
    const fbs::MatchContext context{ base, base };
    fbs::TeamConfig attacking{ MakeConfig(base) };
    attacking.formation = fbs::Formation::FOUR_THREE_THREE;
    fbs::TeamConfig defensive{ MakeConfig(base) };
    defensive.formation = fbs::Formation::FIVE_THREE_TWO;
    constexpr int TRIALS{ 25 };
    int attacking_formation_shots{ 0 };
    int defensive_formation_shots{ 0 };

    for (std::uint64_t seed{ 0 }; seed < TRIALS; ++seed)
    {
      fbs::MatchEngine engine{ attacking, defensive, context, seed };
      const fbs::MatchResult result{ engine.Simulate() };
      attacking_formation_shots += result.home_state.shots;
      defensive_formation_shots += result.away_state.shots;
    }

    EXPECT_GT(attacking_formation_shots, defensive_formation_shots);
  }

  TEST(MatchEngineTest, HighPressCommitsMoreFoulsThanLowBlock)
  {
    const fbs::TeamStats base{ MakeTeam("Team") };
    const fbs::MatchContext context{ base, base };
    fbs::TeamConfig high_press{ MakeConfig(base) };
    high_press.press_intensity = fbs::PressIntensity::HIGH_PRESS;
    fbs::TeamConfig low_block{ MakeConfig(base) };
    low_block.press_intensity = fbs::PressIntensity::LOW_BLOCK;
    constexpr int TRIALS{ 25 };
    int high_press_fouls{ 0 };
    int low_block_fouls{ 0 };

    for (std::uint64_t seed{ 0 }; seed < TRIALS; ++seed)
    {
      fbs::MatchEngine engine{ high_press, low_block, context, seed };
      const fbs::MatchResult result{ engine.Simulate() };
      high_press_fouls += result.home_state.fouls;
      low_block_fouls += result.away_state.fouls;
    }

    EXPECT_GT(high_press_fouls, low_block_fouls);
  }

  TEST(MatchEngineTest, DirectTempoTakesMoreShotsThanPatientTempo)
  {
    const fbs::TeamStats base{ MakeTeam("Team") };
    const fbs::MatchContext context{ base, base };
    fbs::TeamConfig direct{ MakeConfig(base) };
    direct.tempo = fbs::Tempo::DIRECT;
    fbs::TeamConfig patient{ MakeConfig(base) };
    patient.tempo = fbs::Tempo::PATIENT;
    constexpr int TRIALS{ 25 };
    int direct_shots{ 0 };
    int patient_shots{ 0 };

    for (std::uint64_t seed{ 0 }; seed < TRIALS; ++seed)
    {
      fbs::MatchEngine engine{ direct, patient, context, seed };
      const fbs::MatchResult result{ engine.Simulate() };
      direct_shots += result.home_state.shots;
      patient_shots += result.away_state.shots;
    }

    EXPECT_GT(direct_shots, patient_shots);
  }

  void ExpectLogMatchesCounters(const fbs::MatchResult& result, const std::string& homeName)
  {
    int home_goal_events{ 0 };
    int away_goal_events{ 0 };
    int last_minute{ 0 };
    bool minutes_in_order{ true };
    for (const fbs::MatchEvent& event : result.log)
    {
      minutes_in_order = minutes_in_order && event.minute >= last_minute;
      last_minute = event.minute;
      if (event.type == fbs::EventType::GOAL)
      {
        (event.team == homeName ? home_goal_events : away_goal_events)++;
      }
    }
    EXPECT_TRUE(minutes_in_order);
    EXPECT_EQ(home_goal_events, result.home_goals);
    EXPECT_EQ(away_goal_events, result.away_goals);
  }

  void ExpectSaneTeamState(const fbs::TeamMatchState& state)
  {
    EXPECT_LE(state.goals, state.shots_on_target);
    EXPECT_LE(state.shots_on_target, state.shots);
    EXPECT_LE(state.red_cards, 11);
    EXPECT_EQ(state.has_red_card, state.red_cards > 0);
  }

  TEST(MatchEngineTest, MatchLogAgreesWithStatCountersAcrossManySeeds)
  {
    const fbs::TeamStats home{ MakeTeam("Home FC") };
    const fbs::TeamStats away{ MakeTeam("Away FC") };
    const fbs::MatchContext context{ home, away };

    for (std::uint64_t seed{ 0 }; seed < 50; ++seed)
    {
      SCOPED_TRACE(seed);
      fbs::MatchEngine engine{ MakeConfig(home), MakeConfig(away), context, seed };
      const fbs::MatchResult result{ engine.Simulate() };

      ExpectLogMatchesCounters(result, home.name);
      ExpectSaneTeamState(result.home_state);
      ExpectSaneTeamState(result.away_state);
    }
  }

  TEST(MatchEngineTest, DifferentSeedsProduceDifferentMatches)
  {
    const fbs::TeamStats home{ MakeTeam("Home FC") };
    const fbs::TeamStats away{ MakeTeam("Away FC") };
    const fbs::MatchContext context{ home, away };
    std::set<std::pair<int, int>> scorelines;

    for (std::uint64_t seed{ 0 }; seed < 30; ++seed)
    {
      fbs::MatchEngine engine{ MakeConfig(home), MakeConfig(away), context, seed };
      const fbs::MatchResult result{ engine.Simulate() };
      scorelines.emplace(result.home_goals, result.away_goals);
    }

    EXPECT_GT(scorelines.size(), 1U);
  }

#ifdef FBS_DEBUG
  TEST(MatchEngineDeathTest, TeamWithoutStatsAborts)
  {
    const fbs::TeamStats base{ MakeTeam("Team") };
    const fbs::MatchContext context{ base, base };
    const fbs::TeamConfig valid{ MakeConfig(base) };
    const fbs::TeamConfig missing{};

    EXPECT_DEATH(fbs::MatchEngine(valid, missing, context, 0), "away team has no stats");
  }
#endif
} // namespace
