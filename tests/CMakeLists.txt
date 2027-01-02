include(FetchContent)
include(GoogleTest)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/releases/download/v1.18.0/googletest-1.18.0.tar.gz
  URL_HASH SHA256=6e3191c1455468b3fc35a417fb565c1c5071aee1b7e7f85e30cf48a98d37d8b5
)
FetchContent_MakeAvailable(googletest)

add_executable(smoke_test smoke_test.cpp)
target_compile_definitions(smoke_test PRIVATE SYSMON_PATH="$<TARGET_FILE:sysmon>")
target_link_libraries(smoke_test PRIVATE GTest::gtest_main warning_properties)
add_dependencies(smoke_test sysmon)
gtest_discover_tests(smoke_test)

add_executable(terminal_test tui/terminal_test.cpp)
target_link_libraries(terminal_test PRIVATE terminal GTest::gtest_main warning_properties)
target_include_directories(terminal_test PRIVATE ${PROJECT_SOURCE_DIR}/src)
gtest_discover_tests(terminal_test)
