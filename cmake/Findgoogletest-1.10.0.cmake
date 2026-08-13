include(third_part)

set(GOOGLETEST_SOURCE_DIR ${CMAKE_SOURCE_DIR}/third_part/googletest-release-1.10.0)
set(GOOGLETEST_BINARY_DIR ${CMAKE_BINARY_DIR}/third_part/googletest-release-1.10.0)


set(gtest_force_shared_crt OFF)

if(BUILD_STATIC)
    set(gtest_force_shared_crt ON)
endif(BUILD_STATIC)

ImportThirdProject(googletest-1.10.0 
    ${GOOGLETEST_SOURCE_DIR} 
    ${GOOGLETEST_BINARY_DIR} 
    CMAKE_CACHE_ARGS 
        -Dgtest_force_shared_crt:BOOL=${gtest_force_shared_crt}
)

ImportThirdTargets(googletest-1.10.0 gtest gtest_main)