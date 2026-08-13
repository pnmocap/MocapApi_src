cmake_minimum_required(VERSION 3.14)

include(ExternalProject)

project(MocapApi)

option(BUILD_STATIC "Build static MocapApi" OFF)
option(BUILD_UNITTEST "Build unittest" ON)
option(BUILD_SHARED "Build shared MocapApi" ON)

list(APPEND CMAKE_MODULE_PATH ${CMAKE_SOURCE_DIR}/cmake)
list(APPEND CMAKE_PREFIX_PATH ${CMAKE_SOURCE_DIR}/cmake)
list(APPEND CMAKE_MODULE_PATH $ENV{DEVTOOLS}/cmake/libs)


if(MSVC)
    set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} /ZI")
    set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} /Zi")
    set(CMAKE_SHARED_LINKER_FLAGS_RELEASE "${CMAKE_SHARED_LINKER_FLAGS_RELEASE} /DEBUG:FULL")
endif(MSVC)

include_directories(${CMAKE_CURRENT_SOURCE_DIR})

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_DEBUG_POSTFIX D)

if(NOT BUILD_STATIC AND MSVC)
    LIST(APPEND MOCAP_API_COMPILER_FLAGS $<$<CONFIG:Debug>:/MTd>$<$<CONFIG:Release>:/MT>)
endif(NOT BUILD_STATIC AND MSVC)

if(${CMAKE_SYSTEM_NAME} STREQUAL "Linux")
    LIST(APPEND MOCAP_API_COMPILER_FLAGS -pthread)
    if(AARCH64_LINUX_TOOLCHAIN)
        LIST(APPEND MOCAP_API_COMPILER_FLAGS -fPIC -fpermissive -fvisibility=hidden)
    else()
        LIST(APPEND MOCAP_API_COMPILER_FLAGS -msse3 -fPIC -fpermissive)
    endif()
endif()


set(BOOST_DIR $ENV{DEVLIBS}/boost_1_81_0)
set(EIGEN_DIR $ENV{DEVLIBS}/eigen3.3.7)

include_directories(
    ${BOOST_DIR}
    ${CMAKE_SOURCE_DIR}/third_part/spdlog-1.5.0/include
    ${CMAKE_SOURCE_DIR}/third_part/args-6.2.2
    ${CMAKE_SOURCE_DIR}/third_part/rapidjson/include/rapidjson
    ${EIGEN_DIR}
)

add_compile_definitions(BOOST_ERROR_CODE_HEADER_ONLY)

link_directories(${BOOST_DIR}/vc141_mt/lib)

set(OUTPUT_DIRECTORY_NORMALIZE ON)

foreach(CFG_TYPE ${CMAKE_CONFIGURATION_TYPES})
    string(TOUPPER ${CFG_TYPE} CFG_TYPE)
    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY_${CFG_TYPE} ${CMAKE_BINARY_DIR}/lib)
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_${CFG_TYPE} ${CMAKE_BINARY_DIR}/lib)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${CFG_TYPE} ${CMAKE_BINARY_DIR}/bin)
endforeach(CFG_TYPE IN ${CMAKE_CONFIGURATION_TYPES})

if(BUILD_UNITTEST)
    find_package(googletest-1.10.0)
endif(BUILD_UNITTEST)

find_package(libuv-1.34.0)
find_package(protobuf-3.11.2)

macro(add_unittest target)
    if(BUILD_UNITTEST)
        add_executable(${ARGV})
        target_link_libraries(${target} PRIVATE gtest gtest_main)
        target_include_directories(${target} PRIVATE
            ${GTEST_DIR}/include
            ${CMAKE_SOURCE_DIR}/src/
        )
        target_compile_options(${target} PRIVATE ${MOCAP_API_COMPILER_FLAGS})
    endif(BUILD_UNITTEST)
endmacro(add_unittest target)

add_subdirectory(src)

# add_subdirectory(test)
add_subdirectory(samples)