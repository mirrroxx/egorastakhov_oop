find_package(GTest CONFIG QUIET)
if(NOT TARGET GTest::gtest)
    include(FetchContent)
    if(POLICY CMP0135)
        cmake_policy(SET CMP0135 NEW)
    endif()
    FetchContent_Declare(googletest
        URL https://codeload.github.com/google/googletest/zip/refs/tags/v1.14.0
        URL_HASH SHA256=1f357c27ca988c3f7c6b4bf68a9395005ac6761f034046e9dde0896e3aba00e4)
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
endif()

add_executable(attendance_tests
    main.cpp
    test_group.cpp
    test_student.cpp
    test_lesson.cpp
    test_mark.cpp
    test_report.cpp
    test_repository.cpp
)
target_link_libraries(attendance_tests PRIVATE attendance_core GTest::gtest)
attendance_warnings(attendance_tests)

include(GoogleTest)
gtest_discover_tests(attendance_tests)
