add_library(footbsim_core STATIC)
add_library(footbsim::core ALIAS footbsim_core)

target_sources(
  footbsim_core
  PRIVATE championship.cpp
          core/assert.cpp
          match_context.cpp
          match_engine.cpp
          match_state.cpp
          post_match.cpp
          rng.cpp
          team_config.cpp
          team_stats_deriver.cpp
  PUBLIC FILE_SET HEADERS BASE_DIRS ${PROJECT_SOURCE_DIR}/include FILES
         ${PROJECT_SOURCE_DIR}/include/fbs/championship.hpp
         ${PROJECT_SOURCE_DIR}/include/fbs/core/assert.hpp
         ${PROJECT_SOURCE_DIR}/include/fbs/events.hpp
         ${PROJECT_SOURCE_DIR}/include/fbs/match_context.hpp
         ${PROJECT_SOURCE_DIR}/include/fbs/match_engine.hpp
         ${PROJECT_SOURCE_DIR}/include/fbs/match_state.hpp
         ${PROJECT_SOURCE_DIR}/include/fbs/messages.hpp
         ${PROJECT_SOURCE_DIR}/include/fbs/pitch_zone.hpp
         ${PROJECT_SOURCE_DIR}/include/fbs/post_match.hpp
         ${PROJECT_SOURCE_DIR}/include/fbs/rng.hpp
         ${PROJECT_SOURCE_DIR}/include/fbs/team_config.hpp
         ${PROJECT_SOURCE_DIR}/include/fbs/team_stats.hpp
         ${PROJECT_SOURCE_DIR}/include/fbs/team_stats_deriver.hpp
         ${PROJECT_SOURCE_DIR}/include/fbs/tuning.hpp)

target_precompile_headers(footbsim_core PRIVATE pch.hpp)

footbsim_configure_target(footbsim_core)
