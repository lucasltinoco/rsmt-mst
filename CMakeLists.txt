cmake_minimum_required(VERSION 3.14)
project(rsmt_mst CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Default to Release for benchmarks; use -DCMAKE_BUILD_TYPE=Debug for debugging.
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

add_compile_options(-Wall -Wextra -pedantic)

# ---------------------------------------------------------------------------
# Header-only library — no source files needed.
# ---------------------------------------------------------------------------
add_library(rsmt INTERFACE)
target_include_directories(rsmt INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)

# ---------------------------------------------------------------------------
# Main benchmark executable
# ---------------------------------------------------------------------------
add_executable(rsmt_bench src/main.cpp)
target_link_libraries(rsmt_bench PRIVATE rsmt)

# ---------------------------------------------------------------------------
# (Optional) Google Test integration — only enabled if GTest is found.
# ---------------------------------------------------------------------------
find_package(GTest QUIET)
if(GTest_FOUND)
  enable_testing()
  add_executable(rsmt_test
    test/TestRSMT.cpp
    test/TestOpenROADNets.cpp
  )
  target_link_libraries(rsmt_test PRIVATE rsmt GTest::GTest GTest::Main)
  add_test(NAME rsmt_test COMMAND rsmt_test)
  message(STATUS "GTest found — rsmt_test target added.")
else()
  message(STATUS "GTest not found — skipping rsmt_test target.")
endif()
