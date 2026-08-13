
add_executable(du_client 
    main.cpp 
    client_dialog.ui
    client_dialog.h
    client_dialog.cpp
    client_test.h
    client_test.cpp
    ../common/ip_address_v4_edit.h
    ../common/ip_address_v4_edit.cpp
)

target_link_libraries(du_client 
    PRIVATE 
        Qt5::Widgets
        Qt5::Network
        libdu)
target_compile_options(du_client PRIVATE ${MOCAP_API_COMPILER_FLAGS})
add_dependencies(du_client libdu)