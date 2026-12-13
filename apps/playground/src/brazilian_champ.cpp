#include "brazilian_champ.hpp"

#include "fbs/rng.hpp"
#include "fbs/team_stats_yaml.hpp"

using namespace fbs;

namespace
{
  constexpr ChampionshipOptions CHAMPIONSHIP_OPS{ .seed = 0 };

  Formation RandomFormation()
  {
    return static_cast<Formation>(Rng({}).UniformInt(0, 3));
  }

  PressIntensity RandomIntensity()
  {
    return static_cast<PressIntensity>(Rng({}).UniformInt(0, 2));
  }

  Tempo RandomTempo()
  {
    return static_cast<Tempo>(Rng({}).UniformInt(0, 2));
  }

  std::map<std::string, Ptr<TeamStats>> LoadTeams()
  {
    std::expected<std::vector<TeamStats>, TeamYamlError> teams = LoadTeamStatsDirectory("teams/");
    if (!teams.has_value())
    {
      const TeamYamlError& err = teams.error();
      const std::string err_msg = std::format("error: {}", TeamYamlErrorMessage(err));
      std::println(stderr, "{}", err_msg);
      throw std::logic_error{ err_msg };
    }

    std::map<std::string, Ptr<TeamStats>> teams_map;
    for (const TeamStats& t : teams.value())
    {
      teams_map.emplace(t.tla, std::make_shared<TeamStats>(t));
    }

    return teams_map;
  }

  std::vector<TeamConfig> FilterA(const std::map<std::string, Ptr<TeamStats>>& teams)
  {
    return {
      TeamConfig(teams.at("CAP"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("CAM"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("BAH"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("BOT"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("BRA"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("CHA"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("COR"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("CTB"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("CRU"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("VIT"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("FLA"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("FLU"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("GRE"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("INT"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("MIR"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("PAL"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("REM"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("SAN"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("SPA"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("VAS"), RandomFormation(), RandomIntensity(), RandomTempo()),
    };
  }

  std::vector<TeamConfig> FilterB(const std::map<std::string, Ptr<TeamStats>>& teams)
  {
    return {
      TeamConfig(teams.at("AME"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("ATH"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("ACG"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("AVA"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("BSP"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("CRB"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("CEA"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("CRI"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("CUI"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("FOR"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("GOI"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("JUV"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("LON"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("NHO"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("NAU"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("OPE"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("PON"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("SPT"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("SBE"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("VNO"), RandomFormation(), RandomIntensity(), RandomTempo()),
    };
  }

  std::vector<TeamConfig> FilterC(const std::map<std::string, Ptr<TeamStats>>& teams)
  {
    return {
      TeamConfig(teams.at("AMA"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("ANA"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("BAR"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("BPB"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("BRU"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("CAX"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("CON"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("FER"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("FIG"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("FLO"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("GUA"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("ILI"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("ITA"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("ITU"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("MAC"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("MAR"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("PAY"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("SCR"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("VRE"), RandomFormation(), RandomIntensity(), RandomTempo()),
      TeamConfig(teams.at("YPI"), RandomFormation(), RandomIntensity(), RandomTempo()),
    };
  }
}

BrazilianChamp::BrazilianChamp() :
  m_teams(LoadTeams()),
  m_championship_a(FilterA(m_teams), CHAMPIONSHIP_OPS),
  m_championship_b(FilterB(m_teams), CHAMPIONSHIP_OPS),
  m_championship_c(FilterC(m_teams), CHAMPIONSHIP_OPS)
{
}
