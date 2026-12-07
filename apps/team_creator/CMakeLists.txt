# Library holding the testable part of the tool; main.cpp only parses arguments and writes files.
add_library(footbsim_team_creator_lib STATIC)
add_library(footbsim::team_creator_lib ALIAS footbsim_team_creator_lib)

target_sources(
  footbsim_team_creator_lib
  PRIVATE src/team_csv.cpp src/team_file_name.cpp src/team_stats_deriver.cpp
  PUBLIC FILE_SET HEADERS BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/include FILES
         include/fbs/tc/team_csv.hpp include/fbs/tc/team_file_name.hpp
         include/fbs/tc/team_stats_deriver.hpp)
target_link_libraries(footbsim_team_creator_lib PUBLIC footbsim::lib)

target_precompile_headers(footbsim_team_creator_lib PRIVATE src/pch.hpp)

footbsim_configure_target(footbsim_team_creator_lib)

add_executable(footbsim_team_creator main.cpp)
target_link_libraries(footbsim_team_creator PRIVATE footbsim::team_creator_lib)
set_target_properties(footbsim_team_creator PROPERTIES OUTPUT_NAME team_creator)

target_precompile_headers(footbsim_team_creator PRIVATE pch.hpp)

footbsim_configure_target(footbsim_team_creator)
