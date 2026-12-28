cmake_minimum_required(VERSION 3.16)
project(Attendance VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/utf-8)
endif()

find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets Sql)

add_library(attendance_core src/Journal.cpp src/SqliteRepository.cpp)
target_include_directories(attendance_core PUBLIC include)
target_link_libraries(attendance_core PUBLIC Qt6::Core Qt6::Sql)

add_executable(attendance MACOSX_BUNDLE src/main.cpp src/MainWindow.cpp)
target_link_libraries(attendance PRIVATE attendance_core Qt6::Widgets)

if(APPLE)
    set(app_icon resources/Attendance.icns)
    set_source_files_properties(${app_icon} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    target_sources(attendance PRIVATE ${app_icon})
    set_target_properties(attendance PROPERTIES
        MACOSX_BUNDLE_GUI_IDENTIFIER org.attendance.journal
        MACOSX_BUNDLE_BUNDLE_NAME Attendance
        MACOSX_BUNDLE_ICON_FILE Attendance.icns
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
        MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}")
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(journal_tests tests/journal_tests.cpp)
    target_link_libraries(journal_tests PRIVATE attendance_core)
    add_test(NAME journal_tests COMMAND journal_tests)
endif()

find_package(Doxygen QUIET)
if(Doxygen_FOUND)
    add_custom_target(docs
        COMMAND "${DOXYGEN_EXECUTABLE}" Doxyfile
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        COMMENT "Generating Doxygen HTML")
endif()
