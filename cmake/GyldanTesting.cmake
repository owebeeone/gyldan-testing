include_guard(GLOBAL)
function(gyldan_check_sources name source_root)
    set(_GYLDAN_TESTING_MODULE_DIR "${CMAKE_CURRENT_FUNCTION_LIST_DIR}")
    find_package(Python3 3.9 REQUIRED COMPONENTS Interpreter)
    if(EXISTS "${_GYLDAN_TESTING_MODULE_DIR}/../checks/check_source_rules.py")
        set(checker "${_GYLDAN_TESTING_MODULE_DIR}/../checks/check_source_rules.py")
    else()
        set(checker "${_GYLDAN_TESTING_MODULE_DIR}/../../gyldan-testing/checks/check_source_rules.py")
    endif()
    add_test(NAME ${name} COMMAND ${Python3_EXECUTABLE} ${checker} ${source_root})
endfunction()
function(gyldan_check_headers target source_root)
    file(GLOB_RECURSE headers CONFIGURE_DEPENDS RELATIVE ${source_root}/include ${source_root}/include/*.h)
    foreach(header IN LISTS headers)
        string(MAKE_C_IDENTIFIER ${header} name)
        set(source ${CMAKE_CURRENT_BINARY_DIR}/headers/${name}.cpp)
        file(CONFIGURE OUTPUT ${source} CONTENT "#include <${header}>\n")
        target_sources(${target} PRIVATE ${source})
    endforeach()
endfunction()

function(gyldan_check_consumers source_root project_build_dir)
    include(FetchContent)
    FetchContent_GetProperties(googletest)
    foreach(mode subdirectory package)
        add_test(NAME Consumer.${mode} COMMAND ${CMAKE_COMMAND}
            -DMODE=${mode} -DSOURCE_DIR=${source_root} -DPROJECT_BUILD_DIR=${project_build_dir}
            -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/consumer-${mode} -DCONFIG=$<CONFIG>
            "-DGENERATOR=${CMAKE_GENERATOR}" "-DGENERATOR_PLATFORM=${CMAKE_GENERATOR_PLATFORM}"
            "-DGENERATOR_TOOLSET=${CMAKE_GENERATOR_TOOLSET}" "-DCXX_COMPILER=${CMAKE_CXX_COMPILER}"
            "-DOSX_ARCHITECTURES=${CMAKE_OSX_ARCHITECTURES}" "-DCXX_FLAGS=${CMAKE_CXX_FLAGS}"
            "-DLINKER_FLAGS=${CMAKE_EXE_LINKER_FLAGS}" "-DDEPENDENCY_ROOT=${GYLDAN_DEPENDENCY_ROOT}"
            "-DGOOGLETEST_SOURCE=${googletest_SOURCE_DIR}"
            -P ${CMAKE_CURRENT_FUNCTION_LIST_DIR}/check_consumer.cmake)
        set_tests_properties(Consumer.${mode} PROPERTIES TIMEOUT 240)
    endforeach()
endfunction()
