add_executable(footbsim_playground main.cpp src/brazilian_champ.cpp)
set_target_properties(footbsim_playground PROPERTIES OUTPUT_NAME playground)

target_link_libraries(footbsim_playground PRIVATE footbsim::lib saucer::saucer)

target_include_directories(footbsim_playground PRIVATE include)
target_precompile_headers(footbsim_playground PRIVATE pch.hpp)

footbsim_configure_target(footbsim_playground)
