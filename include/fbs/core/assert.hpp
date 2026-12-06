#pragma once

namespace fbs::core::detail
{
  struct AssertSite
  {
    std::string_view condition;
    std::source_location location;
  };

  [[noreturn]] void ReportAssertion(AssertSite site, std::string_view message) noexcept;

  template <typename... Args>
  [[noreturn]] void
  AssertFail(AssertSite site, std::format_string<Args...> format, Args&&... args) noexcept
  {
    try
    {
      ReportAssertion(site, std::format(format, std::forward<Args>(args)...));
    }
    catch (...)
    {
      ReportAssertion(site, "<assertion message could not be formatted>");
    }
  }

  // Declared only: used inside sizeof() to type-check a compiled-out assertion.
  template <typename... Args>
  bool AssertUnevaluated(bool condition, std::format_string<Args...> format, Args&&... args);
} // namespace fbs::core::detail

/**
 * FBS_ASSERT(condition, "format {}", args...)
 *
 * Checks programmer errors and broken invariants. When @p condition is false, it prints the
 * condition, the std::format-style message and the source location to stderr, then aborts.
 *
 * Only active when FBS_DEBUG is defined. In release builds the condition and the
 * arguments are type-checked but NEVER evaluated, so they must not have side effects.
 * Use std::expected for recoverable errors, not this macro.
 */
#ifdef FBS_DEBUG
  #define FBS_ASSERT(condition, ...)                                                               \
    ((condition)                                                                                   \
       ? static_cast<void>(0)                                                                      \
       : ::fbs::core::detail::AssertFail(                                                          \
           ::fbs::core::detail::AssertSite{ #condition, std::source_location::current() },         \
           __VA_ARGS__))
#else
  #define FBS_ASSERT(condition, ...)                                                               \
    static_cast<void>(sizeof(::fbs::core::detail::AssertUnevaluated((condition), __VA_ARGS__)))
#endif
