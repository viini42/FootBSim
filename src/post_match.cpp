#include "fbs/post_match.hpp"

#include "fbs/tuning.hpp"

#include <algorithm>

namespace
{

  double FormTarget(fbs::MatchOutcome outcome)
  {
    switch (outcome)
    {
    case fbs::MatchOutcome::WIN:
      return fbs::tuning::FORM_TARGET_WIN;
    case fbs::MatchOutcome::DRAW:
      return fbs::tuning::FORM_TARGET_DRAW;
    case fbs::MatchOutcome::LOSS:
      return fbs::tuning::FORM_TARGET_LOSS;
    }
    return fbs::tuning::FORM_TARGET_DRAW;
  }

  double MoraleTarget(fbs::MatchOutcome outcome)
  {
    switch (outcome)
    {
    case fbs::MatchOutcome::WIN:
      return fbs::tuning::MORALE_TARGET_WIN;
    case fbs::MatchOutcome::DRAW:
      return fbs::tuning::MORALE_TARGET_DRAW;
    case fbs::MatchOutcome::LOSS:
      return fbs::tuning::MORALE_TARGET_LOSS;
    }
    return fbs::tuning::MORALE_TARGET_DRAW;
  }

  double MoveToward(double current, double target, double rate)
  {
    return current + (target - current) * rate;
  }

} // namespace

fbs::MatchOutcome fbs::OutcomeFor(int goalsFor, int goalsAgainst)
{
  if (goalsFor > goalsAgainst)
  {
    return MatchOutcome::WIN;
  }
  return goalsFor == goalsAgainst ? MatchOutcome::DRAW : MatchOutcome::LOSS;
}

void fbs::ApplyMatchOutcome(TeamStats& stats, MatchOutcome outcome)
{
  stats.form = std::clamp(MoveToward(stats.form, FormTarget(outcome), tuning::FORM_UPDATE_RATE),
                          tuning::FORM_TARGET_LOSS,
                          tuning::FORM_TARGET_WIN);
  stats.morale =
    std::clamp(MoveToward(stats.morale, MoraleTarget(outcome), tuning::MORALE_UPDATE_RATE),
               0.0,
               100.0);
}

void fbs::ApplyMatchResult(TeamStats& home, TeamStats& away, const MatchResult& result)
{
  ApplyMatchOutcome(home, OutcomeFor(result.home_goals, result.away_goals));
  ApplyMatchOutcome(away, OutcomeFor(result.away_goals, result.home_goals));
}
