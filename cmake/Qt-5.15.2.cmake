

set(QT_5_15_2_DIR $ENV{QT_PATH}/qtnew/5.15.2/msvc2019_64_static)

list(APPEND CMAKE_INCLUDE_PATH ${QT_5_15_2_DIR}/lib/cmake)
list(APPEND CMAKE_MODULE_PATH ${QT_5_15_2_DIR}/lib/cmake)
list(APPEND CMAKE_PREFIX_PATH ${QT_5_15_2_DIR}/lib/cmake)