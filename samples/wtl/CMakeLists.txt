find_package(WTL10_10320_Release)

# msvcpch.cmake
# ???????????
# USE_MSVC_PCH        ????
# PCH_TARGET          ??????
# PCH_HEADER_FILE     ??????????stdafx.h??
# PCH_SOURCE_FILE     ??????????stdafx.cpp??
MACRO(USE_MSVC_PCH PCH_TARGET PCH_HEADER_FILE PCH_SOURCE_FILE)
    # ????????????????stdafx
    GET_FILENAME_COMPONENT(PCH_NAME ${PCH_HEADER_FILE} NAME_WE)

    # ??????????
    IF(CMAKE_CONFIGURATION_TYPES)
        # ????????Debug/Release????????????
        SET(PCH_DIR "${CMAKE_CURRENT_BINARY_DIR}/PCH/${CMAKE_CFG_INTDIR}")
    ELSE(CMAKE_CONFIGURATION_TYPES)
        SET(PCH_DIR "${CMAKE_CURRENT_BINARY_DIR}/PCH")
    ENDIF(CMAKE_CONFIGURATION_TYPES)

    # ??????????
    FILE(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/PCH)

    # ???????????????
    SET_TARGET_PROPERTIES(${PCH_TARGET} PROPERTIES COMPILE_FLAGS
        "/Yu${PCH_HEADER_FILE} /FI${PCH_HEADER_FILE} /Fp${PCH_DIR}/${PCH_NAME}.pch")

    # ???????stdafx.cpp??????????????
    SET_SOURCE_FILES_PROPERTIES(${PCH_SOURCE_FILE} PROPERTIES COMPILE_FLAGS
        "/Yc${PCH_HEADER_FILE}")

    # ????????????
    SET_DIRECTORY_PROPERTIES(PROPERTIES
        ADDITIONAL_MAKE_CLEAN_FILES ${PCH_DIR}/${PCH_NAME}.pch)
ENDMACRO(USE_MSVC_PCH)

add_executable(WTLMocapApi WIN32
    mocap_console.h
    mocap_console.cpp
    stdafx.h
    stdafx.cpp
    mocap_console.rc
    resource.h
    mocap_panel.h
    mocap_panel.cpp
    mocap_api_service.h
    mocap_api_service.cpp
    mocap_application.h
    mocap_application.cpp
    debug.h
    debug.cpp
    w_a_conv.h
    w_a_conv.cpp
    settings_panel.hpp
    command_panel.hpp
)

set(SPDLOG_DIR $ENV{DEVLIBS}/spdlog-1.5.0/include)

target_include_directories(WTLMocapApi PRIVATE ${MOCAPAPI_DIR}/include ${SPDLOG_DIR} ${CMAKE_SOURCE_DIR}/include)
target_compile_definitions(WTLMocapApi PRIVATE BOOST_DLL_USE_STD_FS UNICODE _UNICODE)
target_link_libraries(WTLMocapApi PRIVATE WTL10 Version)
target_compile_features(WTLMocapApi PRIVATE cxx_std_20)

if(MSVC)
    USE_MSVC_PCH(WTLMocapApi stdafx.h stdafx.cpp)
    # 明确指定manifest文件，避免重复定义
    set_target_properties(WTLMocapApi PROPERTIES
        VS_DPI_AWARE "PerMonitor"
    )
    # 设置manifest文件路径
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/app.manifest")
        set_target_properties(WTLMocapApi PROPERTIES
            VS_MANIFEST "${CMAKE_CURRENT_SOURCE_DIR}/app.manifest"
        )
    endif()
endif(MSVC)