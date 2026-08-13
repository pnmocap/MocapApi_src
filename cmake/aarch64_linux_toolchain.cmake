if(NOT AARCH64_LINUX_TOOLCHAIN)
    set(AARCH64_LINUX_TOOLCHAIN 1)

    set(CMAKE_C_COMPILER /usr/bin/aarch64-linux-gnu-gcc)
    set(CMAKE_CXX_COMPILER /usr/bin/aarch64-linux-gnu-g++)

    # # todo 后期做成可以用命令行配置的
    # set(_ARM_PLATFORM_DIR /home/brian/gcc-arm-10.3-2021.07-x86_64-aarch64-none-linux-gnu)
    # set(CMAKE_SYSTEM_PROCESSOR aarch64 CACHE STRING "") # 小鹏项目中只有arm64需要支持
    # set(ARCHITECTURE_TRIPLE "aarch64-unknown-linux-gnueabi" CACHE STRING "")

    # include_directories(BEFORE SYSTEM ${_ARM_PLATFORM_DIR}/aarch64-none-linux-gnu/include/c++/10.3.1 ${_ARM_PLATFORM_DIR}/include)

    # # _PSTL_PAR_BACKEND_SERIAL or _PSTL_PAR_BACKEND_TBB
    # add_compile_definitions(_PSTL_PAR_BACKEND_SERIAL)

    # set(CMAKE_AR ${_ARM_PLATFORM_DIR}/aarch64-none-linux-gnu/bin/ar)

    # set(CMAKE_ASM_COMPILER ${_ARM_PLATFORM_DIR}/bin/aarch64-none-linux-gnu-gcc CACHE FILEPATH "")
    # set(CMAKE_C_COMPILER ${_ARM_PLATFORM_DIR}/bin/aarch64-none-linux-gnu-gcc CACHE FILEPATH "")

    # set(CMAKE_C_COMPILER_AR ${_ARM_PLATFORM_DIR}/bin/aarch64-none-linux-gnu-ar CACHE FILEPATH "")

    # # set(CMAKE_CXX_COMPILER ${CMAKE_SYSROOT}/bin/clang++ CACHE FILEPATH "")
    # # set(CMAKE_CXX_COMPILER_AR ${CMAKE_SYSROOT}/bin/llvm-ar CACHE FILEPATH "")
    # set(CMAKE_OBJCOPY ${_ARM_PLATFORM_DIR}/bin/aarch64-none-linux-gnu-objcopy CACHE FILEPATH "")

    # # set(CMAKE_ADDR2LINE ${CMAKE_SYSROOT}/bin/${ARCHITECTURE_TRIPLE}-addr2line CACHE FILEPATH "")
    # set(CMAKE_C_COMPILER_RANLIB ${_ARM_PLATFORM_DIR}/bin/aarch64-none-linux-gnu-ranlib CACHE FILEPATH "")
    # set(CMAKE_CXX_COMPILER_RANLIB ${_ARM_PLATFORM_DIR}/bin/aarch64-none-linux-gnu-gcc-ranlib CACHE FILEPATH "")

    # set(CMAKE_LINKER ${_ARM_PLATFORM_DIR}/aarch64-none-linux-gnu/bin/ld CACHE FILEPATH "")
    # set(CMAKE_NM ${_ARM_PLATFORM_DIR}/bin/aarch64-none-linux-gnu-nm CACHE FILEPATH "")
    # set(CMAKE_OBJDUMP ${_ARM_PLATFORM_DIR}/bin/aarch64-none-linux-gnu-objdump CACHE FILEPATH "")
    # set(CMAKE_RANLIB ${_ARM_PLATFORM_DIR}/bin/aarch64-none-linux-gnu-ranlib CACHE FILEPATH "")
    # set(CMAKE_READELF ${_ARM_PLATFORM_DIR}/bin/aarch64-none-linux-gnu-readelf CACHE FILEPATH "")
    # set(CMAKE_STRIP ${_ARM_PLATFORM_DIR}/bin/aarch64-none-linux-gnu-strip CACHE FILEPATH "") # set(COVERAGE_COMMAND ${CMAKE_SYSROOT}/bin/${ARCHITECTURE_TRIPLE}-gcov CACHE FILEPATH "")
endif()