cmake_minimum_required(VERSION 3.10)

project(MocapApiTerminal)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)


add_executable(MocapApiTerminal mocap_api_terminal.cpp)
target_link_libraries(MocapApiTerminal PRIVATE D:\\work\\mocapapi\\pub-tmp\\lib\\win32\\x64\\Release\\MocapApi.lib)
target_include_directories(MocapApiTerminal PRIVATE D:\\work\\mocapapi\\pub-tmp\\include\\mocapapi\\)
#PATH=D:\work\mocapapi\pub-tmp\bin\win32\x64\Release;$(PATH)


#target_link_libraries(MocapApiTerminal PRIVATE C:\\work\\mocapapi\\master\\v143\\lib\\MocapApiD.lib)
#target_include_directories(MocapApiTerminal PRIVATE C:\\work\\mocapapi\\master\\include\\)
#PATH=C:\work\mocapapi\master\v143\bin\;$(PATH)