#include "fbs/championship.hpp"

#include <gtest/gtest.h>

namespace
{
  std::vector<fbs::TeamConfig> MakeTeams(int count)
  {
    std::vector<fbs::TeamConfig> teams;
    for (int i{ 0 }; i < count; ++i)
    {
      fbs::TeamStats stats{};
      stats.name = "Team " + std::to_string(i);
      stats.attack = 45.0 + (4.0 * i);
      stats.defense = 45.0 + (4.0 * i);
      stats.midfield = 45.0 + (4.0 * i);
      teams.push_back(fbs::TeamConfig{ .stats = std::make_shared<fbs::TeamStats>(stats) });
    }
    return teams;
  }

  fbs::ChampionshipOptions Seeded(bool doubleRoundRobin)
  {
    fbs::ChampionshipOptions options{};
    options.seed = 7;
    options.double_round_robin = doubleRoundRobin;
    return options;
  }

  int CountGoalsBy(const std::vector<fbs::MatchEvent>& log, const std::string& team)
  {
    int goals{ 0 };
    for (const fbs::MatchEvent& event : log)
    {
      if (event.type == fbs::EventType::GOAL && event.team == team)
      {
        ++goals;
      }
    }
    return goals;
  }

  TEST(ChampionshipTest, NeedsAtLeastTwoTeams)
  {
    EXPECT_THROW(fbs::Championship(MakeTeams(0), fbs::ChampionshipOptions{}),
                 std::invalid_argument);
    EXPECT_THROW(fbs::Championship(MakeTeams(1), fbs::ChampionshipOptions{}),
                 std::invalid_argument);
    EXPECT_NO_THROW(fbs::Championship(MakeTeams(2), fbs::ChampionshipOptions{}));
  }

  TEST(ChampionshipTest, TeamWithoutStatsIsRejected)
  {
    std::vector<fbs::TeamConfig> teams{ MakeTeams(4) };
    teams.at(2).stats = nullptr;

    EXPECT_THROW(fbs::Championship(teams, fbs::ChampionshipOptions{}), std::invalid_argument);
  }

  TEST(ChampionshipTest, TeamsSharingStatsSeeEachOthersPostMatchUpdates)
  {
    const std::vector<fbs::TeamConfig> teams{ MakeTeams(4) };
    fbs::Championship championship{ teams, Seeded(true) };

    championship.SimulateSeason();

    for (std::size_t i{ 0 }; i < teams.size(); ++i)
    {
      EXPECT_EQ(teams.at(i).stats, championship.Teams().at(i).stats);
    }
  }

  TEST(ChampionshipTest, RoundCountFollowsTeamCountAndRoundRobinMode)
  {
    const fbs::Championship double_four{ MakeTeams(4), Seeded(true) };
    const fbs::Championship single_four{ MakeTeams(4), Seeded(false) };
    const fbs::Championship single_five{ MakeTeams(5), Seeded(false) };

    EXPECT_EQ(double_four.RoundCount(), 6);
    EXPECT_EQ(single_four.RoundCount(), 3);
    // An odd count adds a bye slot, so 5 teams need 5 rounds per leg.
    EXPECT_EQ(single_five.RoundCount(), 5);
  }

  TEST(ChampionshipTest, DoubleRoundRobinPlaysEveryOrderedPairExactlyOnce)
  {
    fbs::Championship championship{ MakeTeams(6), Seeded(true) };

    championship.SimulateSeason();

    std::multiset<std::pair<std::string, std::string>> fixtures;
    for (const fbs::MatchRecord& record : championship.Results())
    {
      fixtures.insert({ record.home, record.away });
    }
    EXPECT_EQ(fixtures.size(), 30U);
    for (const fbs::TeamConfig& home : championship.Teams())
    {
      for (const fbs::TeamConfig& away : championship.Teams())
      {
        if (home.stats->name != away.stats->name)
        {
          EXPECT_EQ(fixtures.count({ home.stats->name, away.stats->name }), 1U);
        }
      }
    }
  }

  TEST(ChampionshipTest, SingleRoundRobinWithOddTeamCountPlaysEachPairOnceWithOneByePerRound)
  {
    fbs::Championship championship{ MakeTeams(5), Seeded(false) };
    std::set<std::set<std::string>> pairs;

    while (!championship.IsFinished())
    {
      const std::vector<fbs::MatchRecord> round{ championship.SimulateNextRound() };
      EXPECT_EQ(round.size(), 2U);

      std::set<std::string> busy;
      for (const fbs::MatchRecord& record : round)
      {
        busy.insert(record.home);
        busy.insert(record.away);
        pairs.insert({ record.home, record.away });
      }
      EXPECT_EQ(busy.size(), 4U); // nobody plays twice in a round
    }

    EXPECT_EQ(pairs.size(), 10U);
  }

  TEST(ChampionshipTest, SimulateNextRoundAdvancesOneRoundAndIsNoOpOnceFinished)
  {
    fbs::Championship championship{ MakeTeams(4), Seeded(false) };

    EXPECT_EQ(championship.RoundsPlayed(), 0);
    EXPECT_EQ(championship.SimulateNextRound().size(), 2U);
    EXPECT_EQ(championship.RoundsPlayed(), 1);

    championship.SimulateSeason();

    EXPECT_TRUE(championship.IsFinished());
    EXPECT_TRUE(championship.SimulateNextRound().empty());
    EXPECT_EQ(championship.RoundsPlayed(), championship.RoundCount());
  }

  std::map<std::string, fbs::StandingsEntry>
  TallyResults(const std::vector<fbs::MatchRecord>& results)
  {
    std::map<std::string, fbs::StandingsEntry> tally;
    for (const fbs::MatchRecord& record : results)
    {
      fbs::StandingsEntry& home = tally[record.home];
      fbs::StandingsEntry& away = tally[record.away];
      home.goals_for += record.home_goals;
      home.goals_against += record.away_goals;
      away.goals_for += record.away_goals;
      away.goals_against += record.home_goals;
      if (record.home_goals == record.away_goals)
      {
        home.points += 1;
        away.points += 1;
      }
      else
      {
        (record.home_goals > record.away_goals ? home : away).points += 3;
      }
    }
    return tally;
  }

  TEST(ChampionshipTest, StandingsAddUpFromMatchResults)
  {
    fbs::Championship championship{ MakeTeams(6), Seeded(true) };

    championship.SimulateSeason();

    std::map<std::string, fbs::StandingsEntry> expected{ TallyResults(championship.Results()) };
    int total_wins{ 0 };
    int total_losses{ 0 };
    for (const fbs::StandingsEntry& entry : championship.Standings())
    {
      EXPECT_EQ(entry.played, 10);
      EXPECT_EQ(entry.wins + entry.draws + entry.losses, entry.played);
      EXPECT_EQ(entry.points, (entry.wins * 3) + entry.draws);
      EXPECT_EQ(entry.points, expected[entry.team].points);
      EXPECT_EQ(entry.goals_for, expected[entry.team].goals_for);
      EXPECT_EQ(entry.goals_against, expected[entry.team].goals_against);
      total_wins += entry.wins;
      total_losses += entry.losses;
    }
    EXPECT_EQ(total_wins, total_losses);
  }

  TEST(ChampionshipTest, StandingsAreSortedBestFirst)
  {
    fbs::Championship championship{ MakeTeams(8), Seeded(true) };

    championship.SimulateSeason();

    const std::vector<fbs::StandingsEntry> table{ championship.Standings() };
    for (std::size_t i{ 1 }; i < table.size(); ++i)
    {
      EXPECT_GE(table.at(i - 1).points, table.at(i).points);
    }
  }

  TEST(ChampionshipTest, SeededChampionshipReplaysIdentically)
  {
    fbs::Championship first{ MakeTeams(6), Seeded(true) };
    fbs::Championship second{ MakeTeams(6), Seeded(true) };

    first.SimulateSeason();
    second.SimulateSeason();

    ASSERT_EQ(first.Results().size(), second.Results().size());
    for (std::size_t i{ 0 }; i < first.Results().size(); ++i)
    {
      EXPECT_EQ(first.Results().at(i).home, second.Results().at(i).home);
      EXPECT_EQ(first.Results().at(i).home_goals, second.Results().at(i).home_goals);
      EXPECT_EQ(first.Results().at(i).away_goals, second.Results().at(i).away_goals);
    }
  }

  TEST(ChampionshipTest, MatchRecordKeepsTheFullEventLogOfItsMatch)
  {
    fbs::Championship championship{ MakeTeams(4), Seeded(true) };

    championship.SimulateSeason();

    for (const fbs::MatchRecord& record : championship.Results())
    {
      ASSERT_FALSE(record.log.empty());
      EXPECT_EQ(record.log.front().type, fbs::EventType::KICKOFF);
      EXPECT_EQ(record.log.back().type, fbs::EventType::FULL_TIME);

      EXPECT_EQ(CountGoalsBy(record.log, record.home), record.home_goals);
      EXPECT_EQ(CountGoalsBy(record.log, record.away), record.away_goals);
    }
  }

  TEST(ChampionshipTest, StatsStayFrozenWhenUpdateAfterMatchIsDisabled)
  {
    fbs::ChampionshipOptions options{ Seeded(true) };
    options.update_stats_after_match = false;
    fbs::Championship frozen{ MakeTeams(4), options };

    frozen.SimulateSeason();

    for (const fbs::TeamConfig& team : frozen.Teams())
    {
      EXPECT_DOUBLE_EQ(team.stats->form, 0.0);
      EXPECT_DOUBLE_EQ(team.stats->morale, 50.0);
    }
  }

  TEST(ChampionshipTest, StatsChangeWhenUpdateAfterMatchIsEnabled)
  {
    fbs::Championship live{ MakeTeams(4), Seeded(true) };

    live.SimulateSeason();

    bool any_changed{ false };
    for (const fbs::TeamConfig& team : live.Teams())
    {
      any_changed = any_changed || team.stats->form != 0.0 || team.stats->morale != 50.0;
    }
    EXPECT_TRUE(any_changed);
  }

  TEST(ChampionshipTest, MuchStrongerTeamTopsTheTable)
  {
    std::vector<fbs::TeamConfig> teams{ MakeTeams(6) };
    teams.at(3).stats->attack = 90.0;
    teams.at(3).stats->defense = 90.0;
    teams.at(3).stats->midfield = 90.0;
    fbs::Championship championship{ teams, Seeded(true) };

    championship.SimulateSeason();

    EXPECT_EQ(championship.Standings().front().team, "Team 3");
  }

  TEST(ChampionshipTest, FullTwentyTeamDoubleRoundRobinPlaysWholeLeagueSeason)
  {
    fbs::Championship championship{ MakeTeams(20), Seeded(true) };
    ASSERT_EQ(championship.RoundCount(), 38);

    championship.SimulateSeason();

    EXPECT_TRUE(championship.IsFinished());
    EXPECT_EQ(championship.RoundsPlayed(), 38);
    ASSERT_EQ(championship.Results().size(), 380U);
    int total_goals{ 0 };
    for (const fbs::MatchRecord& record : championship.Results())
    {
      total_goals += record.home_goals + record.away_goals;
    }
    // Real top-flight leagues average roughly 2.5 goals a game; this is only a
    // loose band to catch an engine that has drifted wildly off.
    const double goals_per_game{ static_cast<double>(total_goals) / 380.0 };
    EXPECT_GT(goals_per_game, 1.0);
    EXPECT_LT(goals_per_game, 5.0);
    for (const fbs::StandingsEntry& entry : championship.Standings())
    {
      EXPECT_EQ(entry.played, 38);
    }
  }

  TEST(ChampionshipTest, UnseededChampionshipStillPlaysToCompletion)
  {
    fbs::Championship championship{ MakeTeams(4), fbs::ChampionshipOptions{} };

    championship.SimulateSeason();

    EXPECT_TRUE(championship.IsFinished());
    EXPECT_EQ(championship.Results().size(), 12U);
  }
} // namespace
