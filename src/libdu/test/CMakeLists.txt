include(Qt-5.15.2)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt5 COMPONENTS Widgets REQUIRED)
find_package(Qt5 COMPONENTS Network REQUIRED)


include_directories(${CMAKE_SOURCE_DIR}/src)

add_subdirectory(client)
add_subdirectory(server)