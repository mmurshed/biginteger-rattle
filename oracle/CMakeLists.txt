# Builds `vectors`, which prints test vectors computed by the C++ library that this port follows.
cmake_minimum_required(VERSION 3.20)
project(bigmath_oracle CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(BIGMATH_BUILD_TESTS OFF CACHE BOOL "" FORCE)
# The vectors must not depend on the CPU that made them, so only the timing build turns this on.
option(ORACLE_NATIVE "Optimize for this CPU" OFF)
set(BIGMATH_NATIVE_OPTIMIZATION ${ORACLE_NATIVE} CACHE BOOL "" FORCE)

add_subdirectory(biginteger EXCLUDE_FROM_ALL)

add_executable(vectors vectors.cpp)
target_link_libraries(vectors PRIVATE bigmath::bigmath)

# Times this library and GNU MP. `tools/bench.py` builds it, with the CPU's own instructions.
find_path(GMP_INCLUDE gmp.h)
find_library(GMP_LIBRARY gmp)
if(GMP_INCLUDE AND GMP_LIBRARY)
    add_executable(bench EXCLUDE_FROM_ALL bench.cpp)
    target_include_directories(bench PRIVATE ${GMP_INCLUDE})
    target_link_libraries(bench PRIVATE bigmath::bigmath ${GMP_LIBRARY})
endif()
