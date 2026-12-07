add_executable(
  footbsim_lib_tests
  championship_test.cpp
  core/assert_test.cpp
  match_context_test.cpp
  match_engine_test.cpp
  post_match_test.cpp
  team_config_test.cpp
  team_stats_yaml_test.cpp)
target_link_libraries(footbsim_lib_tests PRIVATE footbsim::lib GTest::gtest_main GTest::gmock)

target_precompile_headers(footbsim_lib_tests PRIVATE pch.hpp)

footbsim_configure_target(footbsim_lib_tests)

gtest_discover_tests(footbsim_lib_tests DISCOVERY_MODE PRE_TEST)
