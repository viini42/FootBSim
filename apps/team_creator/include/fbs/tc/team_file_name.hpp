#pragma once

namespace fbs::tc
{

  /**
   * Turns a team name into a lower snake_case file stem, e.g. "São Paulo" -> "sao_paulo",
   * "Athletico-PR" -> "athletico_pr". Accented Latin letters lose their accent, other non-ASCII
   * characters are dropped, and every run of ASCII characters that are neither letters nor
   * digits becomes one '_'. Returns an empty string when the name has no usable character.
   */
  [[nodiscard]] std::string TeamFileStem(std::string_view teamName);

} // namespace fbs::tc
