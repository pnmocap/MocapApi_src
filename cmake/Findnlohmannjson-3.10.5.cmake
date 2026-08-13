add_library(nlohmannjson INTERFACE IMPORTED GLOBAL)
target_include_directories(nlohmannjson INTERFACE ${CMAKE_SOURCE_DIR}/third_part/json/include)
add_library(nlohmann::json ALIAS nlohmannjson)