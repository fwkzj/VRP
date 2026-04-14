cmake_minimum_required(VERSION 3.16)
project(CityDispatchCVRP VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BUILD_TESTING "Build unit tests" ON)

include(cmake/CompilerOptions.cmake)

add_library(cvrp_core
    src/core/distance_matrix.cpp
    src/core/cost.cpp
    src/io/cvrplib_parser.cpp
    src/algorithm/nearest_neighbor_constructor.cpp
    src/algorithm/savings_constructor.cpp
    src/algorithm/neighborhood_operators.cpp
    src/algorithm/local_search.cpp
    src/solver/cvrp_solver.cpp
    src/experiment/evaluator.cpp
)

target_include_directories(cvrp_core PUBLIC include)
enable_strict_warnings(cvrp_core)

add_executable(solve_cvrp src/main.cpp)
target_link_libraries(solve_cvrp PRIVATE cvrp_core)
enable_strict_warnings(solve_cvrp)

if(BUILD_TESTING)
  include(CTest)

  add_executable(test_parser tests/test_parser.cpp)
  target_link_libraries(test_parser PRIVATE cvrp_core)
  add_test(NAME test_parser COMMAND test_parser)
  set_tests_properties(test_parser PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})

  add_executable(test_cost tests/test_cost.cpp)
  target_link_libraries(test_cost PRIVATE cvrp_core)
  add_test(NAME test_cost COMMAND test_cost)
  set_tests_properties(test_cost PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})

  add_executable(test_operators tests/test_operators.cpp)
  target_link_libraries(test_operators PRIVATE cvrp_core)
  add_test(NAME test_operators COMMAND test_operators)
  set_tests_properties(test_operators PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})

  add_executable(test_search_stats tests/test_search_stats.cpp)
  target_link_libraries(test_search_stats PRIVATE cvrp_core)
  add_test(NAME test_search_stats COMMAND test_search_stats)
  set_tests_properties(test_search_stats PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
endif()
