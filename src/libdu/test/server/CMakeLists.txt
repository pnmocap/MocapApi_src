
set(AUTOGEN_BUILD_DIR ${CMAKE_CURRENT_SOURCE_DIR}/qt_cmake_gen)

add_executable(du_server 
    main.cpp
    main_window.ui
    main_window.h
    main_window.cpp
#    server.h
#    server.cpp
    server_test.h
    server_test.cpp
    ../common/ip_address_v4_edit.h
    ../common/ip_address_v4_edit.cpp
)
target_link_libraries(du_server 
    PRIVATE 
        Qt5::Widgets
        Qt5::Network
        libdu)
target_compile_options(du_server PRIVATE ${MOCAP_API_COMPILER_FLAGS})
        
add_dependencies(du_server libdu)