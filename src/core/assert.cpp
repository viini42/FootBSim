#include "fbs/core/assert.hpp"

void fbs::core::detail::ReportAssertion(AssertSite site, std::string_view message) noexcept
{
  try
  {
    std::println(stderr,
                 "{}:{}: assertion '{}' failed in {}: {}",
                 site.location.file_name(),
                 site.location.line(),
                 site.condition,
                 site.location.function_name(),
                 message);
  }
  catch (...)
  {
    std::fputs("assertion failed (details could not be printed)\n", stderr);
  }
  std::abort();
}
