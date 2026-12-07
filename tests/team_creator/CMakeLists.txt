add_executable(footbsim_team_creator_tests team_csv_test.cpp team_file_name_test.cpp
                                           team_stats_deriver_test.cpp)
target_link_libraries(footbsim_team_creator_tests PRIVATE footbsim::team_creator_lib
                                                          GTest::gtest_main GTest::gmock)

target_precompile_headers(footbsim_team_creator_tests PRIVATE pch.hpp)

footbsim_configure_target(footbsim_team_creator_tests)

gtest_discover_tests(footbsim_team_creator_tests DISCOVERY_MODE PRE_TEST)
