# Builds `vectors`, which prints test vectors computed by the C++ library that this port follows.
cmake_minimum_required(VERSION 3.20)
project(bigmath_oracle CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(BIGMATH_BUILD_TESTS OFF CACHE BOOL "" FORCE)
# The vectors must not depend on the CPU that made them.
set(BIGMATH_NATIVE_OPTIMIZATION OFF CACHE BOOL "" FORCE)

add_subdirectory(biginteger EXCLUDE_FROM_ALL)

add_executable(vectors vectors.cpp)
target_link_libraries(vectors PRIVATE bigmath::bigmath)
