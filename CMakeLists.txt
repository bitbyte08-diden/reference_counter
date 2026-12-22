cmake_minimum_required(VERSION 3.20)
project(reference_counter LANGUAGES CXX)

option(ENABLE_ARC "Build and register the advanced Arc tests" OFF)
option(RC_SANITIZE "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(RC_TSAN "Enable ThreadSanitizer on the Arc tests" OFF)

if(RC_SANITIZE AND RC_TSAN)
    message(FATAL_ERROR "Use separate build directories for ASan and TSan.")
endif()

if(RC_TSAN AND NOT ENABLE_ARC)
    message(FATAL_ERROR "RC_TSAN requires -DENABLE_ARC=ON.")
endif()

if((RC_SANITIZE OR RC_TSAN) AND (MSVC OR NOT CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang"))
    message(FATAL_ERROR "The optional sanitizer flags require GCC or Clang.")
endif()

enable_testing()

set(suite "${CMAKE_CURRENT_SOURCE_DIR}/reference_counter.cpp")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${suite}")
file(STRINGS "${suite}" cases REGEX "^TEST_CASE[(]s[1-6]_[a-z0-9_]+[)]")

function(add_suite target mode label prefix expected)
    add_executable(${target} reference_counter.cpp reference_counter.hpp)
    target_compile_definitions(${target} PRIVATE ${mode})
    target_compile_features(${target} PRIVATE cxx_std_17)
    set_target_properties(${target} PROPERTIES CXX_EXTENSIONS OFF)

    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /utf-8 /permissive-)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    if(RC_SANITIZE)
        target_compile_options(${target} PRIVATE -fsanitize=address,undefined
            -fno-sanitize-recover=all -fno-omit-frame-pointer)
        target_link_options(${target} PRIVATE -fsanitize=address,undefined)
    endif()

    set(count 0)
    foreach(line IN LISTS cases)
        string(REGEX REPLACE "^TEST_CASE[(]([a-z0-9_]+)[)].*" "\\1" name "${line}")

        if(mode STREQUAL "LAB_TEST_RC" AND name MATCHES "^s6_")
            continue()
        endif()

        add_test(NAME "${prefix}${name}" COMMAND ${target} "${name}")
        set_tests_properties("${prefix}${name}" PROPERTIES LABELS "${label}" TIMEOUT 30)
        math(EXPR count "${count} + 1")
    endforeach()

    if(NOT count EQUAL expected)
        message(FATAL_ERROR "${label}: expected ${expected} tests, found ${count}.")
    endif()
endfunction()

add_suite(rc_tests LAB_TEST_RC basic "" 30)

if(ENABLE_ARC)
    find_package(Threads REQUIRED)
    add_suite(arc_tests LAB_TEST_ARC arc "arc_" 36)
    target_link_libraries(arc_tests PRIVATE Threads::Threads)

    if(RC_TSAN)
        target_compile_options(arc_tests PRIVATE -fsanitize=thread -fno-omit-frame-pointer -g)
        target_link_options(arc_tests PRIVATE -fsanitize=thread)
    endif()
endif()
