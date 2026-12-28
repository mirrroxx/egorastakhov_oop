cmake_minimum_required(VERSION 3.16)
project(Attendance VERSION 1.0.0 DESCRIPTION "Student attendance journal" LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ENABLE_COVERAGE "Measure test coverage of attendance_core" OFF)
find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets Sql)

function(attendance_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /WX /EHsc /utf-8)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Werror)
    endif()
endfunction()

add_library(attendance_core STATIC
    src/Journal.cpp
    src/Summary.cpp
    src/SqliteRepository.cpp
    src/RepositoryFactory.cpp
)
target_include_directories(attendance_core PUBLIC include)
target_link_libraries(attendance_core PUBLIC Qt6::Core Qt6::Sql)
attendance_warnings(attendance_core)

if(ENABLE_COVERAGE)
    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang" AND NOT MSVC)
        target_compile_options(attendance_core PRIVATE -O0 -fprofile-instr-generate -fcoverage-mapping)
        target_link_options(attendance_core INTERFACE -fprofile-instr-generate)
    elseif(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        target_compile_options(attendance_core PRIVATE -O0 --coverage)
        target_link_options(attendance_core INTERFACE --coverage)
    else()
        message(FATAL_ERROR "ENABLE_COVERAGE requires Clang or GCC")
    endif()
endif()

add_executable(attendance_app MACOSX_BUNDLE src/main.cpp src/MainWindow.cpp)
target_link_libraries(attendance_app PRIVATE attendance_core Qt6::Widgets)
attendance_warnings(attendance_app)

if(APPLE)
    # Сохраняем путь для запуска из Finder и обоих файлов .command.
    set(app_icon resources/Attendance.icns)
    set_source_files_properties(${app_icon} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    target_sources(attendance_app PRIVATE ${app_icon})
    set_target_properties(attendance_app PROPERTIES
        OUTPUT_NAME attendance
        MACOSX_BUNDLE_GUI_IDENTIFIER org.attendance.journal
        MACOSX_BUNDLE_BUNDLE_NAME Attendance
        MACOSX_BUNDLE_ICON_FILE Attendance.icns
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
        MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}")
endif()

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()

find_package(Doxygen QUIET)
if(Doxygen_FOUND)
    add_custom_target(doc
        COMMAND "${DOXYGEN_EXECUTABLE}" Doxyfile
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        COMMENT "Generating API documentation"
        VERBATIM)
    add_custom_target(docs DEPENDS doc)
endif()
