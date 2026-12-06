add_executable(
  footbsim_tests
  championship_test.cpp
  core/assert_test.cpp
  match_context_test.cpp
  match_engine_test.cpp
  post_match_test.cpp
  team_config_test.cpp
  team_stats_deriver_test.cpp)
target_link_libraries(footbsim_tests PRIVATE footbsim::core GTest::gtest_main GTest::gmock)

target_precompile_headers(footbsim_tests PRIVATE pch.hpp)

footbsim_configure_target(footbsim_tests)

gtest_discover_tests(footbsim_tests DISCOVERY_MODE PRE_TEST)
