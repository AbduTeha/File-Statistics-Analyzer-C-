cmake_minimum_required(VERSION 3.15)
project(FileStatsAnalyzer VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Set output directories
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# Platform-specific settings
if(WIN32)
    add_definitions(-D_WIN32_WINNT=0x0A00)  # Windows 10+
    add_definitions(-DNOMINMAX)
    add_definitions(-D_CRT_SECURE_NO_WARNINGS)
else()
    add_definitions(-D_POSIX_C_SOURCE=200809L)
endif()

# Include directories
include_directories(${CMAKE_SOURCE_DIR}/include)

# Source files
set(SOURCES
    src/main.cpp
    src/Config.cpp
    src/FileAnalyzer.cpp
    src/DirectoryScanner.cpp
    src/StatisticsAggregator.cpp
    src/ReportGenerator.cpp
)

# Headers
set(HEADERS
    include/Config.h
    include/DirectoryScanner.h
    include/FileAnalyzer.h
    include/StatisticsAggregator.h
    include/ReportGenerator.h
)

# Create executable
add_executable(fstats ${SOURCES} ${HEADERS})

# Set properties
set_target_properties(fstats PROPERTIES
    OUTPUT_NAME "fstats"
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
)

# Windows-specific settings
if(WIN32)
    target_link_libraries(fstats)
else()
    # Linux/macOS may need pthread
    find_package(Threads REQUIRED)
    target_link_libraries(fstats Threads::Threads)
endif()

# Installation
install(TARGETS fstats
    RUNTIME DESTINATION bin
    BUNDLE DESTINATION bin
)

install(DIRECTORY include/
    DESTINATION include/FileStatsAnalyzer
    FILES_MATCHING PATTERN "*.h"
)

# Tests (optional)
option(BUILD_TESTS "Build tests" OFF)
if(BUILD_TESTS)
    enable_testing()
    add_executable(test_fstats tests/test_main.cpp ${SOURCES})
    target_include_directories(test_fstats PRIVATE ${CMAKE_SOURCE_DIR}/include)
    add_test(NAME basic_test COMMAND test_fstats)
endif()

# Package configuration
include(CMakePackageConfigHelpers)
write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/FileStatsAnalyzerConfigVersion.cmake
    VERSION ${FileStatsAnalyzer_VERSION}
    COMPATIBILITY SameMajorVersion
)

# CPack for packaging
set(CPACK_PACKAGE_NAME "FileStatsAnalyzer")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_PACKAGE_DESCRIPTION "File System Statistics Analyzer Tool")
set(CPACK_PACKAGE_VENDOR "YourName")
set(CPACK_PACKAGE_CONTACT "your.email@example.com")
set(CPACK_DEBIAN_PACKAGE_MAINTAINER "YourName")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_SOURCE_DIR}/LICENSE")
set(CPACK_RESOURCE_FILE_README "${CMAKE_SOURCE_DIR}/README.md")

if(WIN32)
    set(CPACK_GENERATOR "ZIP;NSIS")
    set(CPACK_NSIS_DISPLAY_NAME "File Statistics Analyzer")
    set(CPACK_NSIS_PACKAGE_NAME "FileStatsAnalyzer")
else()
    set(CPACK_GENERATOR "TGZ;DEB")
endif()

include(CPack)