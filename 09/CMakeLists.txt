cmake_minimum_required(VERSION 3.14)
project(hw09_avl CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG v1.14.0
)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(avl_tests test.cpp)
target_link_libraries(avl_tests GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(avl_tests)
