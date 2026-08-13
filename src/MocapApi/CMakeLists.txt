
set(MOCAP_API_SRC
    ${CMAKE_CURRENT_SOURCE_DIR}/mcp_application.h
    ${CMAKE_CURRENT_SOURCE_DIR}/mcp_application.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mcp_settings.h
    ${CMAKE_CURRENT_SOURCE_DIR}/mcp_settings.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/socket.h
    ${CMAKE_CURRENT_SOURCE_DIR}/socket.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/bvh_application.h
    ${CMAKE_CURRENT_SOURCE_DIR}/bvh_application.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mcp_avatar.h
    ${CMAKE_CURRENT_SOURCE_DIR}/mcp_avatar.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mcp_joint.h
    ${CMAKE_CURRENT_SOURCE_DIR}/mcp_joint.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/bvh.h
    ${CMAKE_CURRENT_SOURCE_DIR}/bvh.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mcp_render_settings.h
    ${CMAKE_CURRENT_SOURCE_DIR}/mcp_render_settings.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/handle_set.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/handle_manager.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/bvh_euler_2_quat.h
    ${CMAKE_CURRENT_SOURCE_DIR}/bvh_euler_2_quat.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/coordinate_system.h
    ${CMAKE_CURRENT_SOURCE_DIR}/coordinate_system.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mcp_body_part.h
    ${CMAKE_CURRENT_SOURCE_DIR}/mcp_body_part.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mcp_sensor_module.h
    ${CMAKE_CURRENT_SOURCE_DIR}/mcp_sensor_module.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mcp_rigid_body.h
    ${CMAKE_CURRENT_SOURCE_DIR}/mcp_rigid_body.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/calc_package.h
    ${CMAKE_CURRENT_SOURCE_DIR}/calc_package.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/package_cache.h
    ${CMAKE_CURRENT_SOURCE_DIR}/package_cache.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/render_system.h
    ${CMAKE_CURRENT_SOURCE_DIR}/render_system.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/sensor_module_event_builder.h
    ${CMAKE_CURRENT_SOURCE_DIR}/sensor_module_event_builder.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/package_event_counter.h
    ${CMAKE_CURRENT_SOURCE_DIR}/package_event_counter.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mcp_tracker.h
    ${CMAKE_CURRENT_SOURCE_DIR}/mcp_tracker.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/tracker_application.h
    ${CMAKE_CURRENT_SOURCE_DIR}/tracker_application.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/DataDefine.h

    # ${CMAKE_CURRENT_SOURCE_DIR}/message_send.h
    # ${CMAKE_CURRENT_SOURCE_DIR}/message_send.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/bidirection.h
    ${CMAKE_CURRENT_SOURCE_DIR}/bidirection.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mcp_command.h
    ${CMAKE_CURRENT_SOURCE_DIR}/mcp_command.cpp

    # ${CMAKE_CURRENT_SOURCE_DIR}/bidirection_communication.h
    # ${CMAKE_CURRENT_SOURCE_DIR}/bidirection_communication.cpp
    # ${CMAKE_CURRENT_SOURCE_DIR}/event_context.h
    ${CMAKE_CURRENT_SOURCE_DIR}/command.h
    ${CMAKE_CURRENT_SOURCE_DIR}/command.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mcp_calibrate_motion_progress.h
    ${CMAKE_CURRENT_SOURCE_DIR}/mcp_calibrate_motion_progress.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/debug.h
    ${CMAKE_CURRENT_SOURCE_DIR}/debug.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/MocapApi.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/MocapApi.h
    ${CMAKE_CURRENT_SOURCE_DIR}/mcp_application_json.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/notify_handlers.h
    ${CMAKE_CURRENT_SOURCE_DIR}/notify_handlers.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/event_poller.h
    ${CMAKE_CURRENT_SOURCE_DIR}/mcp_record_notify.h
    ${CMAKE_CURRENT_SOURCE_DIR}/mcp_record_notify.cpp
    ${CMAKE_CURRENT_BINARY_DIR}/MocapCApi.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/alice_package.h
    ${CMAKE_CURRENT_SOURCE_DIR}/alice_protocal.h
    ${CMAKE_CURRENT_SOURCE_DIR}/alice_package.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mcp_alice_data.h
    ${CMAKE_CURRENT_SOURCE_DIR}/mcp_alice_data.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mcp_marker.h
    ${CMAKE_CURRENT_SOURCE_DIR}/mcp_marker.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mcp_pwr.h
    ${CMAKE_CURRENT_SOURCE_DIR}/mcp_pwr.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mcp_alice_hub.h
    ${CMAKE_CURRENT_SOURCE_DIR}/mcp_alice_hub.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/timecode_dec.h
    ${CMAKE_CURRENT_SOURCE_DIR}/timecode_dec.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/posture_calc.h
    ${CMAKE_CURRENT_SOURCE_DIR}/posture_calc.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mcp_system.h
    ${CMAKE_CURRENT_SOURCE_DIR}/mcp_system.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mcp_robot.h
    ${CMAKE_CURRENT_SOURCE_DIR}/mcp_robot.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/pcap_replay_app.h
    ${CMAKE_CURRENT_SOURCE_DIR}/pcap_replay_app.cpp
)

if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Windows")
    # set(INTERFACE_GENERATOR call conda activate MocapApi && python ${CMAKE_SOURCE_DIR}/build/interface_generator.py)
    set(VENV_PYTHON "${CMAKE_SOURCE_DIR}/.venv/Scripts/python.exe")
    set(INTERFACE_GENERATOR "${VENV_PYTHON}" "${CMAKE_SOURCE_DIR}/build/interface_generator.py")
elseif(CMAKE_HOST_SYSTEM_NAME STREQUAL "Darwin")
    set(INTERFACE_GENERATOR source ~/opt/anaconda3/etc/profile.d/conda.sh\\\;activate base\\\;python ${CMAKE_SOURCE_DIR}/build/interface_generator.py)
else()
    set(INTERFACE_GENERATOR python ${CMAKE_SOURCE_DIR}/build/interface_generator.py)
endif()

add_custom_command(
    OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/MocapCApi.cpp
    COMMAND ${INTERFACE_GENERATOR}
    ARGS --private_interface=${CMAKE_CURRENT_SOURCE_DIR}/MocapApi.h
    --public_interface_dir=${CMAKE_SOURCE_DIR}/include
    --source_file_path=${CMAKE_CURRENT_BINARY_DIR}/MocapCApi.cpp
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/MocapApi.h)

set_property(SOURCE ${CMAKE_CURRENT_BINARY_DIR}/MocapCApi.cpp APPEND PROPERTY INCLUDE_DIRECTORIES ${CMAKE_CURRENT_SOURCE_DIR})

find_package(nlohmannjson-3.10.5)
find_package(spdlog-1.5.0)

set(MOCAP_API_INC ${CMAKE_SOURCE_DIR}/src/libdu)
set(MOCAP_API_DEP libdu nlohmann::json spdlog glm librobot)

if(BUILD_SHARED)
    add_library(MocapApi
        SHARED
        ${MOCAP_API_SRC}
    )

    if(WIN32)
        set_property(TARGET MocapApi APPEND PROPERTY SOURCES MocapApi.rc)
    endif(WIN32)

    set(MOCAPAPI_COMPILE_DEFINITIONS EIGEN_VECTORIZE_SSE3
    )

    target_include_directories(MocapApi PRIVATE ${MOCAP_API_INC})
    target_link_libraries(MocapApi PRIVATE ${MOCAP_API_DEP})
    target_compile_definitions(MocapApi PRIVATE MCP_API_EXPORT ${MOCAPAPI_COMPILE_DEFINITIONS})
    target_compile_options(MocapApi PRIVATE ${MOCAP_API_COMPILER_FLAGS})
endif(BUILD_SHARED)

if(BUILD_STATIC)
    add_library(MocapApi_s STATIC ${MOCAP_API_SRC})
    target_include_directories(MocapApi_s PRIVATE ${MOCAP_API_INC})
    target_link_libraries(MocapApi_s PRIVATE ${MOCAP_API_DEP})
    target_compile_definitions(MocapApi_s PRIVATE MCP_API_EXPORT ${MOCAPAPI_COMPILE_DEFINITIONS})
    target_compile_options(MocapApi_s PRIVATE ${MOCAP_API_COMPILER_FLAGS})
endif(BUILD_STATIC)

macro(add_internal_unittest target)
    add_unittest(${ARGV})
    target_include_directories(${target} PRIVATE ${MOCAP_API_INC})
    target_link_libraries(${target} PRIVATE ${MOCAP_API_DEP} MocapApi_s)
    target_compile_definitions(${target} PRIVATE MCP_API_STATIC ${MOCAPAPI_COMPILE_DEFINITIONS})
    target_compile_options(${target} PRIVATE ${MOCAP_API_COMPILER_FLAGS})
endmacro(add_internal_unittest)

if(BUILD_UNITTEST)
    add_executable(test_server test_server.cpp)
    target_include_directories(test_server PRIVATE ${MOCAP_API_INC})
    target_link_libraries(test_server PRIVATE ${MOCAP_API_DEP})
    target_compile_definitions(test_server PRIVATE ${MOCAPAPI_COMPILE_DEFINITIONS})
    target_compile_options(test_server PRIVATE ${MOCAP_API_COMPILER_FLAGS})
    add_subdirectory(unittest)
endif(BUILD_UNITTEST)

if(BUILD_STATIC)
    add_executable(pcap_replay pcap_replay_main.cpp)
    target_include_directories(pcap_replay PRIVATE ${MOCAP_API_INC} ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(pcap_replay PRIVATE MocapApi_s ${MOCAP_API_DEP})
    target_compile_definitions(pcap_replay PRIVATE MCP_API_STATIC ${MOCAPAPI_COMPILE_DEFINITIONS})
    target_compile_options(pcap_replay PRIVATE ${MOCAP_API_COMPILER_FLAGS})
endif(BUILD_STATIC)
