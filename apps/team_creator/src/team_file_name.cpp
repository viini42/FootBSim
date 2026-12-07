#include "fbs/tc/team_file_name.hpp"

namespace
{

  constexpr unsigned char LATIN1_LEAD_BYTE{ 0xC3 };
  constexpr unsigned char FIRST_NON_ASCII_BYTE{ 0x80 };
  constexpr unsigned char UPPER_TO_LOWER_BIT{ 0x20 };
  constexpr unsigned char SHARP_S{ 0x9F };

  // Base letter of the Latin-1 letter encoded as 0xC3 `second` in UTF-8, or '\0' when it has
  // none. Upper and lower case differ only by bit 0x20 in this block (except ß and ÿ).
  char Unaccent(unsigned char second) noexcept
  {
    if (second == SHARP_S)
    {
      return '\0';
    }
    const auto lower{ static_cast<unsigned char>(second | UPPER_TO_LOWER_BIT) };
    if (lower >= 0xA0 && lower <= 0xA5)
    {
      return 'a';
    }
    if (lower == 0xA7)
    {
      return 'c';
    }
    if (lower >= 0xA8 && lower <= 0xAB)
    {
      return 'e';
    }
    if (lower >= 0xAC && lower <= 0xAF)
    {
      return 'i';
    }
    if (lower == 0xB1)
    {
      return 'n';
    }
    if ((lower >= 0xB2 && lower <= 0xB6) || lower == 0xB8)
    {
      return 'o';
    }
    if (lower >= 0xB9 && lower <= 0xBC)
    {
      return 'u';
    }
    if (lower == 0xBD || lower == 0xBF)
    {
      return 'y';
    }
    return '\0';
  }

} // namespace

std::string fbs::tc::TeamFileStem(std::string_view teamName)
{
  std::string stem;
  bool separator_pending{ false };
  for (std::size_t i{ 0 }; i < teamName.size(); ++i)
  {
    const auto byte{ static_cast<unsigned char>(teamName.at(i)) };
    char letter{ '\0' };
    if (byte == LATIN1_LEAD_BYTE && i + 1 < teamName.size())
    {
      ++i;
      letter = Unaccent(static_cast<unsigned char>(teamName.at(i)));
    }
    else if (byte < FIRST_NON_ASCII_BYTE && std::isalnum(byte) != 0)
    {
      letter = static_cast<char>(std::tolower(byte));
    }
    else if (byte < FIRST_NON_ASCII_BYTE)
    {
      separator_pending = true;
    }

    if (letter == '\0')
    {
      continue;
    }
    if (separator_pending && !stem.empty())
    {
      stem += '_';
    }
    separator_pending = false;
    stem += letter;
  }
  return stem;
}
