set(SHADER_SOURCE_DIR "" CACHE STRING "Location of the shader source files")
set(SHADER_RESULT_DIR "" CACHE STRING "Where to put the compiled shaders")
set(SHADERCROSS "" CACHE STRING "SDL_shadercross cli location")
option(DXC_SHADER_SUPPORT "" OFF)

file(GLOB SHADER_FILES "${SHADER_SOURCE_DIR}/*.hlsl")

set(SHADER_OUTPUTS)

file(REMOVE_RECURSE "${SHADER_RESULT_DIR}")
file(MAKE_DIRECTORY "${SHADER_RESULT_DIR}")

foreach(shader IN LISTS SHADER_FILES)
    get_filename_component(shader_name "${shader}" NAME_WE)

    set(spv "${SHADER_OUTPUT_DIR}/SPIRV/${shader_name}.spv")
    set(msl "${SHADER_OUTPUT_DIR}/MSL/${shader_name}.msl")
    set(dxil "${SHADER_OUTPUT_DIR}/DXIL/${shader_name}.dxil")
    set(reflection "${SHADER_OUTPUT_DIR}/reflection_info/${shader_name}.json")

    add_custom_command(
        OUTPUT "${spv}" "${msl}" "${reflection}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory
            "${SHADER_OUTPUT_DIR}/SPIRV"
            "${SHADER_OUTPUT_DIR}/MSL"
            "${SHADER_OUTPUT_DIR}/reflection_info"
        COMMAND "${SHADERCROSS}" "${shader}" -o "${spv}"
        COMMAND "${SHADERCROSS}" "${shader}" -o "${msl}"
        COMMAND "${SHADERCROSS}" "${shader}" -o "${reflection}"
        DEPENDS "${shader}" "${SHADERCROSS}"
        COMMENT "Compiling ${shader_name}.hlsl"
        VERBATIM
    )
    list(APPEND SHADER_OUTPUTS "${spv}" "${msl}" "${reflection}")
    if(DXC_SHADER_SUPPORT)
        add_custom_command(
            OUTPUT "${dxil}"
            COMMAND "${CMAKE_COMMAND}" -E make_directory
                "${SHADER_OUTPUT_DIR}/DXIL"
            COMMAND "${SHADERCROSS}" "${shader}" -o "${dxil}"
            DEPENDS "${shader}" "${SHADERCROSS}"
            COMMENT "Compiling ${shader_name}.hlsl"
            VERBATIM
        )
        list(APPEND SHADER_OUTPUTS "${dxil}")
    endif()
endforeach()
