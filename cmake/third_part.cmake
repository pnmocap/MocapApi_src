include(ExternalProject)

macro(ImportThirdProject TARGET_NAME SOURCE_DIR BINARY_DIR)
    set(OTHER_CMAKE_CACHE_ARGS )
    if (${ARGC} GREATER 3)
        set(arg_type 0)
        set(arg_list "${ARGN}")
        foreach(arg IN LISTS arg_list)
            if(${arg} STREQUAL CMAKE_CACHE_ARGS)
                set(arg_type 1)
            elseif(${arg_type} EQUAL 1)
                set(OTHER_CMAKE_CACHE_ARGS ${OTHER_CMAKE_CACHE_ARGS} ${arg})
            endif(${arg} STREQUAL CMAKE_CACHE_ARGS)
        endforeach(arg IN LISTS arg_list)    
    endif()

    if (OUTPUT_DIRECTORY_NORMALIZE)
        set(OUTPUT_DIRECTORY_DEF )
        foreach(CFG_TYPE ${CMAKE_CONFIGURATION_TYPES})
            string(TOUPPER ${CFG_TYPE} CFG_TYPE)
            set(OUTPUT_DIRECTORY_DEF ${OUTPUT_DIRECTORY_DEF} 
                -DCMAKE_ARCHIVE_OUTPUT_DIRECTORY_${CFG_TYPE}:PATH=${CMAKE_BINARY_DIR}/lib
                -DCMAKE_LIBRARY_OUTPUT_DIRECTORY_${CFG_TYPE}:PATH=${CMAKE_BINARY_DIR}/lib
                -DCMAKE_RUNTIME_OUTPUT_DIRECTORY_${CFG_TYPE}:PATH=${CMAKE_BINARY_DIR}/bin
            )
        endforeach(CFG_TYPE IN ${CMAKE_CONFIGURATION_TYPES})
        set(OTHER_CMAKE_CACHE_ARGS ${OTHER_CMAKE_CACHE_ARGS} ${OUTPUT_DIRECTORY_DEF})
    endif()

    ExternalProject_Add(${TARGET_NAME}
        EXCLUDE_FROM_ALL ON
        SOURCE_DIR ${SOURCE_DIR}
        PREFIX ${BINARY_DIR}
        INSTALL_DIR ${CMAKE_BINARY_DIR}
    CMAKE_CACHE_ARGS
        -DCMAKE_C_COMPILER:STRING=${CMAKE_C_COMPILER}
        -DCMAKE_CXX_COMPILER:STRING=${CMAKE_CXX_COMPILER}
        -DCMAKE_INSTALL_PREFIX:PATH=<INSTALL_DIR>
        -DCMAKE_INSTALL_LIBDIR:PATH=<INSTALL_DIR>/lib
        -DCMAKE_DEBUG_POSTFIX:STRING=${CMAKE_DEBUG_POSTFIX}
        ${OTHER_CMAKE_CACHE_ARGS}
    )

    ExternalProject_Get_Property(${TARGET_NAME} install_dir)
    set(GTEST_INCLUDE_DIRS ${install_dir}/include)
    file(MAKE_DIRECTORY ${GTEST_INCLUDE_DIRS})

endmacro()

macro(ImportThirdTarget ThirdProject target_name)
    add_library(${target_name} SHARED IMPORTED)
    set_property(TARGET ${target_name} APPEND PROPERTY 
        IMPORTED_CONFIGURATIONS Debug Release
    )
    set_target_properties(${target_name} PROPERTIES
        IMPORTED_IMPLIB_DEBUG ${CMAKE_BINARY_DIR}/lib/${target_name}${CMAKE_DEBUG_POSTFIX}.lib
        IMPORTED_IMPLIB_RELEASE ${CMAKE_BINARY_DIR}/lib/${target_name}.lib
    )
    target_include_directories(${target_name} INTERFACE ${CMAKE_BINARY_DIR}/include)
    add_dependencies(${target_name} ${ThirdProject})
endmacro(ImportThirdTarget)


macro(ImportThirdexecutable ThirdProject target_name)
add_executable(${target_name} IMPORTED)
    set_property(TARGET ${target_name} APPEND PROPERTY 
        IMPORTED_CONFIGURATIONS Debug Release
    )
    set_target_properties(${target_name} PROPERTIES
        IMPORTED_LOCATION_DEBUG "${CMAKE_BINARY_DIR}/bin/${target_name}${CMAKE_DEBUG_POSTFIX}.exe"
        IMPORTED_LOCATION_RELEASE "${CMAKE_BINARY_DIR}/bin/${target_name}.exe"
    )
    add_dependencies(${target_name} ${ThirdProject})
endmacro(ImportThirdexecutable ThirdProject target_name)


macro(ImportThirdTargets ThirdProject)
    set(args ${ARGN})
    foreach(tn IN LISTS args)
        ImportThirdTarget(${ThirdProject} ${tn})
    endforeach(tn IN ${ARGV})
endmacro(ImportThirdTargets)