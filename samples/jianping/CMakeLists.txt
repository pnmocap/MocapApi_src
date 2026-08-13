add_executable(jianping main.cpp)
target_include_directories(jianping PRIVATE ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(jianping PRIVATE MocapApi)
# target_compile_definitions(jianping PRIVATE _SUPORT_ALICE_NEW_)