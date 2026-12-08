cmake_minimum_required(VERSION 3.21)
project(QuirewiseLzma VERSION 0.9.0 LANGUAGES C)

# Quirewise LZMA: standalone XZ / 7z / LZMA decoders. The only dependency is
# Quirewise::Deflate, because 7z coder chains may end in a DEFLATE coder.

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
include(CTest)

option(QUIREWISE_LZMA_BUILD_SHARED "Build as a shared library" OFF)
option(QUIREWISE_LZMA_BUILD_TOOL "Build the lzmacmd command line tool" ON)

if(QUIREWISE_LZMA_BUILD_SHARED)
    set(QW_LIBRARY_TYPE SHARED)
else()
    set(QW_LIBRARY_TYPE STATIC)
endif()

if(NOT TARGET Quirewise::Deflate)
    if(QUIREWISE_DEFLATE_SOURCE_DIR)
        add_subdirectory("${QUIREWISE_DEFLATE_SOURCE_DIR}"
                         "${CMAKE_CURRENT_BINARY_DIR}/quirewise-deflate")
    else()
        find_package(QuirewiseDeflate CONFIG REQUIRED)
    endif()
endif()

if(NOT TARGET Quirewise::Types)
    if(QUIREWISE_TYPES_SOURCE_DIR)
        add_subdirectory("${QUIREWISE_TYPES_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/quirewise-types")
    else()
        find_package(QuirewiseTypes CONFIG REQUIRED)
    endif()
endif()

add_library(quirewise_lzma ${QW_LIBRARY_TYPE}
    src/xz.c
    src/seven_zip.c
    src/internal/lzma.c
    src/internal/xz_dec.c)
add_library(Quirewise::Lzma ALIAS quirewise_lzma)
set_target_properties(quirewise_lzma PROPERTIES
    EXPORT_NAME Lzma
    OUTPUT_NAME quirewise_lzma
    POSITION_INDEPENDENT_CODE ON
    C_STANDARD 11
    C_STANDARD_REQUIRED ON)
target_link_libraries(quirewise_lzma PUBLIC Quirewise::Types)
target_compile_features(quirewise_lzma PUBLIC c_std_11)
target_include_directories(quirewise_lzma
    PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
        "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/internal")
target_link_libraries(quirewise_lzma PUBLIC Quirewise::Deflate)
if(MSVC)
    target_compile_options(quirewise_lzma PRIVATE /W4)
else()
    target_compile_options(quirewise_lzma PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(QUIREWISE_LZMA_BUILD_TOOL)
    add_executable(lzmacmd tools/lzmatool.c)
    target_compile_features(lzmacmd PRIVATE c_std_11)
    target_link_libraries(lzmacmd PRIVATE Quirewise::Lzma)
    if(MSVC)
        target_compile_options(lzmacmd PRIVATE /W4)
    else()
        target_compile_options(lzmacmd PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    install(TARGETS lzmacmd RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
endif()

install(TARGETS quirewise_lzma EXPORT QuirewiseLzmaTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(EXPORT QuirewiseLzmaTargets
    NAMESPACE Quirewise::
    FILE QuirewiseLzmaTargets.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/QuirewiseLzma)

configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/QuirewiseLzmaConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/QuirewiseLzmaConfig.cmake"
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/QuirewiseLzma)
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/QuirewiseLzmaConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion)
install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/QuirewiseLzmaConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/QuirewiseLzmaConfigVersion.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/QuirewiseLzma)

if(BUILD_TESTING)
    function(qw_lzma_test name source)
        add_executable(${name} ${source})
        target_compile_features(${name} PRIVATE c_std_11)
        target_link_libraries(${name} PRIVATE Quirewise::Lzma)
        target_include_directories(${name} PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/src"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/internal")
        add_test(NAME ${name} COMMAND ${name})
        set_tests_properties(${name} PROPERTIES
            ENVIRONMENT "QW_LZMA_DATA_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/data/lzma")
    endfunction()

    qw_lzma_test(quirewise_lzma_xz_test tests/lzma_xz_test.c)
    qw_lzma_test(quirewise_lzma_7z_test tests/lzma_7z_test.c)
    qw_lzma_test(quirewise_lzma_fuzz_smoke tests/lzma_fuzz_smoke.c)

    if(TARGET lzmacmd)
        find_package(Python3 COMPONENTS Interpreter QUIET)
        if(Python3_Interpreter_FOUND)
            add_test(NAME quirewise_lzma_tool
                COMMAND "${Python3_EXECUTABLE}"
                        "${CMAKE_CURRENT_SOURCE_DIR}/tests/lzma_tool_test.py"
                        "$<TARGET_FILE:lzmacmd>"
                        "${CMAKE_CURRENT_SOURCE_DIR}/tests/data/lzma")
        else()
            message(STATUS "Python3 not found; quirewise_lzma_tool is skipped")
        endif()
    endif()
endif()