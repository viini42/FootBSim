add_executable(footbsim_app main.cpp)
target_link_libraries(footbsim_app PRIVATE footbsim::core)
set_target_properties(footbsim_app PROPERTIES OUTPUT_NAME footbsim_team_stats_tool)

target_precompile_headers(footbsim_app PRIVATE pch.hpp)

footbsim_configure_target(footbsim_app)
