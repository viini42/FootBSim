add_library(footbsim_lib STATIC)
add_library(footbsim::lib ALIAS footbsim_lib)

target_sources(
  footbsim_lib
  PRIVATE src/championship.cpp
          src/core/assert.cpp
          src/match_context.cpp
          src/match_engine.cpp
          src/match_state.cpp
          src/post_match.cpp
          src/rng.cpp
          src/team_config.cpp
          src/team_stats_yaml.cpp
  PUBLIC FILE_SET HEADERS BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/include FILES
         include/fbs/championship.hpp
         include/fbs/core/aliases.hpp
         include/fbs/core/assert.hpp
         include/fbs/events.hpp
         include/fbs/match_context.hpp
         include/fbs/match_engine.hpp
         include/fbs/match_state.hpp
         include/fbs/messages.hpp
         include/fbs/pitch_zone.hpp
         include/fbs/post_match.hpp
         include/fbs/rng.hpp
         include/fbs/team_config.hpp
         include/fbs/team_stats.hpp
         include/fbs/team_stats_yaml.hpp
         include/fbs/tuning.hpp)
target_link_libraries(footbsim_lib PRIVATE yaml-cpp::yaml-cpp)

target_precompile_headers(footbsim_lib PRIVATE src/pch.hpp)

footbsim_configure_target(footbsim_lib)
