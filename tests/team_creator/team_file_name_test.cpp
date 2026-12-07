#include "fbs/tc/team_file_name.hpp"

#include <gtest/gtest.h>

namespace
{
  TEST(TeamFileNameTest, PlainNameIsLowerCased)
  {
    EXPECT_EQ(fbs::tc::TeamFileStem("Flamengo"), "flamengo");
  }

  TEST(TeamFileNameTest, SpacesBecomeUnderscores)
  {
    EXPECT_EQ(fbs::tc::TeamFileStem("Red Bull Bragantino"), "red_bull_bragantino");
  }

  TEST(TeamFileNameTest, AccentsAreRemoved)
  {
    EXPECT_EQ(fbs::tc::TeamFileStem("São Paulo"), "sao_paulo");
    EXPECT_EQ(fbs::tc::TeamFileStem("Grêmio"), "gremio");
    EXPECT_EQ(fbs::tc::TeamFileStem("CEARÁ"), "ceara");
    EXPECT_EQ(fbs::tc::TeamFileStem("Avaí"), "avai");
    EXPECT_EQ(fbs::tc::TeamFileStem("Goiás"), "goias");
  }

  TEST(TeamFileNameTest, PunctuationRunsBecomeOneUnderscore)
  {
    EXPECT_EQ(fbs::tc::TeamFileStem("Athletico-PR"), "athletico_pr");
    EXPECT_EQ(fbs::tc::TeamFileStem("Vasco da Gama -- RJ"), "vasco_da_gama_rj");
  }

  TEST(TeamFileNameTest, LeadingAndTrailingSeparatorsAreDropped)
  {
    EXPECT_EQ(fbs::tc::TeamFileStem("  (Santos)  "), "santos");
  }

  TEST(TeamFileNameTest, DigitsAreKept)
  {
    EXPECT_EQ(fbs::tc::TeamFileStem("Botafogo 1904"), "botafogo_1904");
  }

  TEST(TeamFileNameTest, UnmappedNonAsciiIsDroppedWithoutSplittingTheWord)
  {
    EXPECT_EQ(fbs::tc::TeamFileStem("Stra\xC3\x9F"
                                    "e FC"),
              "strae_fc");
    EXPECT_EQ(fbs::tc::TeamFileStem("Team \xE2\x98\x85 Star"), "team_star");
  }

  TEST(TeamFileNameTest, NameWithoutUsableCharactersGivesEmptyStem)
  {
    EXPECT_EQ(fbs::tc::TeamFileStem(""), "");
    EXPECT_EQ(fbs::tc::TeamFileStem("-- !"), "");
  }
} // namespace
