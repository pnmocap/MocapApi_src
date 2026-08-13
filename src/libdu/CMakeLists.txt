add_library(libdu STATIC 
    libdu.cpp 
    libdu.h 
    client_impl.h 
    client_impl.cpp
    client_ref_impl.h 
    client_ref_impl.cpp
    server_impl.h
    server_impl.cpp
    buffer_impl.h
    buffer_impl.cpp
    libuv-1.41.0.cpp
    base/endpoint
    base/boostex.h
    base/boostex.cpp
    base/uv_wrapper.h
    base/uv_wrapper.cpp
    base/async_task_queue.h
    base/async_task_queue.cpp
    protocol/client.h
    protocol/client.cpp
    protocol/server.h
    protocol/server.cpp
    protocol/packet.h
    protocol/packet.cpp
)
target_link_libraries(libdu PUBLIC uv_i)
set_uv_source(libuv-1.41.0.cpp)

target_include_directories(libdu PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_options(libdu PRIVATE ${MOCAP_API_COMPILER_FLAGS})

if(BUILD_UNITTEST)
    add_unittest(libdu_unittest 
        base/uv_unittest.cpp
        protocol/protocol_unittest.cpp 
        protocol/packet_unittest.cpp
        buffer_unittest.cpp)
    target_link_libraries(libdu_unittest PRIVATE libdu)
    target_include_directories(libdu_unittest  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_compile_options(libdu_unittest PRIVATE ${MOCAP_API_COMPILER_FLAGS})
endif(BUILD_UNITTEST)

#add_subdirectory(test)