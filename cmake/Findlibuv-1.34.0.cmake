include(third_part)

set(LIBUV_SOURCE_DIR ${CMAKE_SOURCE_DIR}/third_part/libuv-1.34.0)
set(LIBUV_BINARY_DIR ${CMAKE_BINARY_DIR}/third_part/libuv-1.34.0)

list(APPEND LIBUV_CFLAGS $<$<CONFIG:Debug>:/MTd>$<$<CONFIG:Release>:/MT>)

ImportThirdProject(libuv-1.34.0 ${LIBUV_SOURCE_DIR} ${LIBUV_BINARY_DIR} 
    CMAKE_CACHE_ARGS 
        -Duv_cflags:LIST=${LIBUV_CFLAGS}
        -DLIBUV_BUILD_TESTS:BOOL=OFF
)

ImportThirdTargets(libuv-1.34.0 uv_a)

target_link_libraries(uv_a INTERFACE
    advapi32
    iphlpapi
    psapi
    shell32
    user32
    userenv
    ws2_32
)

add_library(uv_i INTERFACE IMPORTED GLOBAL)
target_include_directories(uv_i INTERFACE ${LIBUV_SOURCE_DIR}/include)
if(WIN32)
    target_link_libraries(uv_i INTERFACE
        advapi32
        iphlpapi
        psapi
        shell32
        user32
        userenv
        ws2_32
    )
endif(WIN32)
if(ANDROID)
    target_link_libraries(uv_i INTERFACE android)
endif(ANDROID)

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_link_libraries(uv_i INTERFACE pthread dl)
endif()

macro(set_uv_source file)
    set_source_files_properties( ${file}
        PROPERTIES 
            LANGUAGE C
            INCLUDE_DIRECTORIES ${LIBUV_SOURCE_DIR}/src
    )
    if(NOT MSVC)
        set_property(SOURCE ${file} 
            APPEND PROPERTY
                    COMPILE_FLAGS "-xc"
        )
    endif(NOT MSVC)
endmacro(set_uv_source)
