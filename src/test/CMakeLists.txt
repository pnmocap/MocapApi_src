add_executable(mocap_api_test mocap_api_test.cpp)
target_link_libraries(mocap_api_test PRIVATE MocapApi)
target_include_directories(mocap_api_test PRIVATE ${CMAKE_SOURCE_DIR}/include)
