cmake_minimum_required(VERSION 3.22)
project(Neo98Android LANGUAGES CXX)

add_library(neo98 SHARED activity.cpp)
target_compile_features(neo98 PRIVATE cxx_std_20)
target_compile_options(neo98 PRIVATE -Wall -Wextra -Werror)
target_link_libraries(neo98 PRIVATE android log)
