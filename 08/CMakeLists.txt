cmake_minimum_required(VERSION 3.14)
project(hw08_format CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG v1.14.0
)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(format_main main.cpp)

add_executable(format_tests test.cpp)
target_link_libraries(format_tests GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(format_tests)
