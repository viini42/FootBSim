add_executable(BrazilianChamp main.cpp src/brazilian_champ.cpp)

target_link_libraries(BrazilianChamp PRIVATE footbsim::lib)

target_include_directories(BrazilianChamp PRIVATE include)
target_precompile_headers(BrazilianChamp PRIVATE pch.hpp)

footbsim_configure_target(BrazilianChamp)