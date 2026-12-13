#pragma once

#include "fbs/championship.hpp"


class BrazilianChamp
{
public:
  BrazilianChamp();

  void PlayFirstRound();

private:
  std::map<std::string, fbs::Ptr<fbs::TeamStats>> m_teams;
  fbs::Championship m_championship_a;
  fbs::Championship m_championship_b;
  fbs::Championship m_championship_c;
  // fbs::Cup m_cup;
};
