# GoogleTest support for the unit tests. nicore_test.h and this function are from NICoreLib (testsupport/), which has the
# tests of nicore_test.h; change them there first.
#   nicore_add_gtest(<target> <sources...> LIBRARIES <libs...>): test program without Qt, one CTest case per test
find_package(GTest CONFIG REQUIRED)
include(GoogleTest)

add_library(nicore_test_support INTERFACE)
target_include_directories(nicore_test_support INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(nicore_test_support INTERFACE GTest::gtest_main)

function(nicore_add_gtest target)
  cmake_parse_arguments(ARG "" "" "LIBRARIES" ${ARGN})
  add_executable(${target} ${ARG_UNPARSED_ARGUMENTS})
  target_link_libraries(${target} PRIVATE nicore_test_support ${ARG_LIBRARIES})
  # PRE_TEST: the tests are listed when ctest runs, not at build time.
  # ctest runs every test in its own process, several at the same time with -j: a test must not share files with others.
  gtest_discover_tests(${target} DISCOVERY_MODE PRE_TEST)
endfunction()
