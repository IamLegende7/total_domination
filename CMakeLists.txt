cmake_minimum_required(VERSION 4.0)

option(PROFILING                         "Enable gprof profiling"                                                           OFF)
option(ADDRESS_SANITIZER                 "Compile with AddressSanitizer"                                                    OFF)
set(   OS "linux-gnu"       CACHE STRING "OS to compile for (from GNU/Linux). ['linux-gnu', 'linux-android', 'windows']"       )
set(   ANDROID_VERSION "17" CACHE STRING "Android version to use. Default: '17'"                                               )
option(DEDICATED_SERVER                  "Compile the dedicated server aswell. You will need it for singleplayer."          ON )
option(RELEASE                           "Compile without debugging options."                                               OFF)
option(DOWNLOAD                          "Download submodules"                                                              ON )
option(STANDALONE                        "Compile dependencies like SDL3 and ship with them"                                ON )
option(OFFLINE_SHADERS                   "Compile shaders after compiling TD, allowing for the use of offline shaders"      OFF)
option(DXC_SHADER_SUPPORT                "Compile or fetch the DXC compiler lib"                                            OFF)

string(COMPARE EQUAL "${OS}" "linux-gnu"     USING_LINUX  )
string(COMPARE EQUAL "${OS}" "linux-android" USING_ANDROID)
string(COMPARE EQUAL "${OS}" "windows"       USING_WINDOWS)

if(USING_WINDOWS)
    if(NOT CMAKE_TOOLCHAIN_FILE)
        set(CMAKE_TOOLCHAIN_FILE
            "${CMAKE_CURRENT_SOURCE_DIR}/toolchain-mingw64.cmake"
            CACHE FILEPATH "Cross-compilation toolchain"
        )
    endif()
endif()


project(Total_Domination)

set(CMAKE_CXX_STANDARD 17)
if(NOT RELEASE)
    set(CMAKE_BUILD_TYPE Debug)
endif()
set(ROOT_DIR "${CMAKE_CURRENT_SOURCE_DIR}")


if(USING_LINUX)
    set(CMAKE_BUILD_RPATH "$ORIGIN/lib")
    set(CMAKE_INSTALL_RPATH "$ORIGIN/lib")
    set(CMAKE_BUILD_RPATH_USE_ORIGIN TRUE)
    set(CMAKE_INSTALL_RPATH_USE_LINK_PATH FALSE)
endif()

if(DOWNLOAD)
    if(STANDALONE)
        execute_process(
            COMMAND git submodule update --init --recursive
            WORKING_DIRECTORY "${ROOT_DIR}"
            RESULT_VARIABLE result
        )
    else()
        execute_process(
            COMMAND git submodule update --init --recursive lib/simpleini
            WORKING_DIRECTORY "${ROOT_DIR}"
            RESULT_VARIABLE result
        )
    endif()

    if(NOT result EQUAL 0)
        message(FATAL_ERROR "Git submodule update failed: ${result}")
    endif()
endif()

file(MAKE_DIRECTORY "${ROOT_DIR}/build")
file(MAKE_DIRECTORY "${ROOT_DIR}/bin")
file(MAKE_DIRECTORY "${ROOT_DIR}/bin/lib")
file(MAKE_DIRECTORY "${ROOT_DIR}/bin/tools")

file(GLOB_RECURSE SHARED_SOURCES "${ROOT_DIR}/src/shared/*.cpp")
file(GLOB_RECURSE CLIENT_SOURCES "${ROOT_DIR}/src/client/*.cpp")
file(GLOB_RECURSE SERVER_SOURCES "${ROOT_DIR}/src/server/*.cpp")

add_library(common STATIC ${SHARED_SOURCES})
if(NOT USING_ANDROID)
	add_executable(total_domination ${CLIENT_SOURCES})
	if(DEDICATED_SERVER)
	    add_executable(dedicated_server ${SERVER_SOURCES})
	endif()
else()
	add_library(total_domination SHARED ${CLIENT_SOURCES})
    set_target_properties(total_domination PROPERTIES
        OUTPUT_NAME main
    )
	set(DEDICATED_SERVER OFF)
endif()

target_include_directories(
    common PUBLIC
        "${ROOT_DIR}/include/shared"
)

target_include_directories(
    total_domination PRIVATE
        "${ROOT_DIR}/include/client"
)

if(DEDICATED_SERVER)
    target_include_directories(
        dedicated_server PRIVATE
            "${ROOT_DIR}/include/server"
    )
endif()


target_compile_definitions(common PRIVATE COMMON)
target_compile_definitions(total_domination PRIVATE CLIENT)
if(DEDICATED_SERVER)
    target_compile_definitions(dedicated_server PRIVATE SERVER)
endif()
if(USING_LINUX)
    target_compile_definitions(common PRIVATE LINUX)
    target_compile_definitions(total_domination PRIVATE LINUX)
    if(DEDICATED_SERVER)
        target_compile_definitions(dedicated_server PRIVATE LINUX)
    endif()
elseif(USING_ANDROID)
    target_compile_definitions(common PRIVATE ANDROID)
    target_compile_definitions(total_domination PRIVATE ANDROID)
    if(DEDICATED_SERVER)
        target_compile_definitions(dedicated_server PRIVATE ANDROID)
    endif()
elseif(USING_WINDOWS)
    target_compile_definitions(common PRIVATE WINDOWS)
    target_compile_definitions(total_domination PRIVATE WINDOWS)
    if(DEDICATED_SERVER)
        target_compile_definitions(dedicated_server PRIVATE WINDOWS)
    endif()
endif()

if(NOT RELEASE)
    set(GCC_COMPILE_FLAGS -g -O0 -Wall -Wextra)
    set(GCC_LINK_FLAGS -g)
    if (PROFILING)
        list(APPEND GCC_COMPILE_FLAGS -pg)
        list(APPEND GCC_LINK_FLAGS -pg)
    endif()
    if (ADDRESS_SANITIZER)
        list(APPEND GCC_COMPILE_FLAGS -fsanitize=address -fno-omit-frame-pointer)
        list(APPEND GCC_LINK_FLAGS -fsanitize=address)
    endif()
else()
    set(GCC_COMPILE_FLAGS -g -O3 -Wall -Wextra)
    set(GCC_LINK_FLAGS -g)
endif()

if(NOT USING_ANDROID)
    target_compile_options(
        common PRIVATE
            ${GCC_COMPILE_FLAGS}
    )

    target_link_options(
        common PRIVATE 
	        ${GCC_LINK_FLAGS}
    )

    target_compile_options(
        total_domination PRIVATE
            ${GCC_COMPILE_FLAGS}
    )

    target_link_options(
        total_domination PRIVATE 
	        ${GCC_LINK_FLAGS}
    )

    if(DEDICATED_SERVER)
        target_compile_options(
            dedicated_server PRIVATE
                ${GCC_COMPILE_FLAGS}
        )

        target_link_options(
            dedicated_server PRIVATE 
	            ${GCC_LINK_FLAGS}
        )
    endif()
endif()


if(NOT USING_ANDROID)
    set_target_properties(
        common PROPERTIES
	        OUTPUT_NAME td_common
	        ARCHIVE_OUTPUT_DIRECTORY "${ROOT_DIR}/bin/lib"
    )

    set_target_properties(
        total_domination PROPERTIES
	        OUTPUT_NAME total_domination
            RUNTIME_OUTPUT_DIRECTORY "${ROOT_DIR}/bin"
	        LIBRARY_OUTPUT_DIRECTORY "${ROOT_DIR}/bin/lib"
            BUILD_RPATH "$ORIGIN/lib"
            INSTALL_RPATH "$ORIGIN/lib"
    )

    if(DEDICATED_SERVER)
        set_target_properties(
            dedicated_server PROPERTIES
	            OUTPUT_NAME dedicated_server
                RUNTIME_OUTPUT_DIRECTORY "${ROOT_DIR}/bin"
	            LIBRARY_OUTPUT_DIRECTORY "${ROOT_DIR}/bin/lib"
                BUILD_RPATH "$ORIGIN/lib"
                INSTALL_RPATH "$ORIGIN/lib"
        )
    endif()
endif()


set(SDLTTF_VENDORED ON)
if(NOT USING_ANDROID)
    set(SDLSHADERCROSS_CLI ON)
endif()
if(USING_LINUX)
    if(STANDALONE)
        set(SDL_X11 ON CACHE BOOL "" FORCE)
        set(SDL_WAYLAND ON CACHE BOOL "" FORCE)
    endif()
    set(SDLSHADERCROSS_CLI ON CACHE BOOL "" FORCE)
    set(SDLSHADERCROSS_VENDORED ON CACHE BOOL "" FORCE)
    if(DXC_SHADER_SUPPORT)
        set(SDLSHADERCROSS_DXC ON CACHE BOOL "" FORCE)
        target_compile_definitions(total_domination PRIVATE DXC)
    else()
        set(SDLSHADERCROSS_DXC OFF CACHE BOOL "" FORCE)
    endif()
    set(SDLSHADERCROSS_SPIRVCROSS_SHARED OFF CACHE BOOL "" FORCE)
elseif(USING_WINDOWS)
    include(
        "${ROOT_DIR}/lib/SDL_shadercross/build-scripts/download-prebuilt-DirectXShaderCompiler.cmake"
    )

    set(SDLSHADERCROSS_VENDORED OFF CACHE BOOL "" FORCE)
    if(DXC_SHADER_SUPPORT)
        set(SDLSHADERCROSS_DXC ON CACHE BOOL "" FORCE)
        target_compile_definitions(total_domination PRIVATE DXC)
    else()
        set(SDLSHADERCROSS_DXC OFF CACHE BOOL "" FORCE)
    endif()
    set(SDLSHADERCROSS_SPIRVCROSS_SHARED OFF CACHE BOOL "" FORCE)

    set(SDL_CPU_X64 ON CACHE BOOL "" FORCE)

    set(SPIRV_CROSS_SHARED OFF CACHE BOOL "" FORCE)
    set(SPIRV_CROSS_STATIC ON CACHE BOOL "" FORCE)
    set(SPIRV_CROSS_SKIP_INSTALL ON CACHE BOOL "" FORCE)
    set(SPIRV_CROSS_CLI OFF CACHE BOOL "" FORCE)
    set(SPIRV_CROSS_ENABLE_TESTS OFF CACHE BOOL "" FORCE)

    add_subdirectory(
        "${ROOT_DIR}/lib/SDL_shadercross/external/SPIRV-Cross"
        EXCLUDE_FROM_ALL
    )
    add_subdirectory(
        "${ROOT_DIR}/lib/SDL_shadercross/external/SPIRV-Headers"
        EXCLUDE_FROM_ALL
    )
    add_subdirectory(
        "${ROOT_DIR}/lib/SDL_shadercross/external/SPIRV-Tools"
        EXCLUDE_FROM_ALL
    )

    if(TARGET spirv-cross-c AND NOT TARGET spirv_cross_c)
        add_library(spirv_cross_c ALIAS spirv-cross-c)
    endif()

    set(DXC_ROOT
        "${ROOT_DIR}/lib/SDL_shadercross/external/DirectXShaderCompiler-binaries/windows"
    )
    set(DirectXShaderCompiler_INCLUDE_PATH
        "${DXC_ROOT}/inc" CACHE PATH "" FORCE
    )
    set(DirectXShaderCompiler_dxcompiler_BINARY
        "${DXC_ROOT}/bin/x64/dxcompiler.dll" CACHE FILEPATH "" FORCE
    )
    set(DirectXShaderCompiler_dxcompiler_LIBRARY
        "${DXC_ROOT}/lib/x64/dxcompiler.lib" CACHE FILEPATH "" FORCE
    )
    set(DirectXShaderCompiler_dxil_BINARY
        "${DXC_ROOT}/bin/x64/dxil.dll" CACHE FILEPATH "" FORCE
    )
elseif(USING_ANDROID)

endif()

if(NOT USING_WINDOWS)
    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${ROOT_DIR}/bin/lib")
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${ROOT_DIR}/bin/lib")
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${ROOT_DIR}/bin/lib")
else()
    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${ROOT_DIR}/bin")
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${ROOT_DIR}/bin")
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${ROOT_DIR}/bin")
endif()

if(USING_LINUX)
    set(CMAKE_BUILD_RPATH "$ORIGIN")
    set(CMAKE_INSTALL_RPATH "$ORIGIN")
    set(CMAKE_BUILD_RPATH_USE_ORIGIN TRUE)
    set(CMAKE_INSTALL_RPATH_USE_LINK_PATH FALSE)
endif()

if(STANDALONE)
    add_subdirectory(lib/SDL EXCLUDE_FROM_ALL)
    file(WRITE
        "${CMAKE_FIND_PACKAGE_REDIRECTS_DIR}/SDL3Config.cmake"
        "set(SDL3_FOUND TRUE)\n"
    )
    add_subdirectory(lib/SDL_image EXCLUDE_FROM_ALL)
    add_subdirectory(lib/SDL_ttf EXCLUDE_FROM_ALL)
    add_subdirectory(lib/SDL_net EXCLUDE_FROM_ALL)
    if (NOT USING_ANDROID)
        add_subdirectory(lib/SDL_shadercross EXCLUDE_FROM_ALL)
        set_target_properties(shadercross PROPERTIES
                RUNTIME_OUTPUT_DIRECTORY "${ROOT_DIR}/bin/tools"
        )
        if(USING_LINUX)
            set_target_properties(shadercross PROPERTIES
                BUILD_RPATH "$ORIGIN/../lib"
                INSTALL_RPATH "$ORIGIN/../lib"
            )
        endif()
    endif()
else()
    find_package(SDL3 CONFIG REQUIRED)
    find_package(SDL3_image CONFIG REQUIRED)
    find_package(SDL3_net CONFIG REQUIRED)
    find_package(SDL3_ttf CONFIG REQUIRED)
    if (NOT USING_ANDROID)
        find_package(SDL3_shadercross CONFIG REQUIRED)
    endif()
endif()
add_subdirectory(lib/simpleini EXCLUDE_FROM_ALL)

file(GLOB LUA_SOURCES CONFIGURE_DEPENDS
    "${ROOT_DIR}/lib/lua/*.c"
)
list(FILTER LUA_SOURCES EXCLUDE REGEX "/(lua|luac|onelua)\\.c$")
add_library(lua STATIC ${LUA_SOURCES})
target_include_directories(lua PUBLIC
    "${CMAKE_SOURCE_DIR}/lib/lua"
)
set_target_properties(lua PROPERTIES
    C_STANDARD 99
    C_STANDARD_REQUIRED ON
    POSITION_INDEPENDENT_CODE ON
)
add_library(Lua::Lua ALIAS lua)


add_library(sol3 INTERFACE)
target_compile_definitions(sol3 INTERFACE
    SOL_NO_LUA_HPP=1
)
target_include_directories(sol3 SYSTEM INTERFACE
    "${ROOT_DIR}/lib/sol2/include"
)
target_link_libraries(sol3 INTERFACE
    Lua::Lua
)


target_link_libraries(
    common PUBLIC
        SDL3::SDL3
	    SDL3_net::SDL3_net
	    SimpleIni::SimpleIni
        sol3
)
target_include_directories(
    common PUBLIC
        "${ROOT_DIR}/lib/rapidjson/include"
        "${ROOT_DIR}/lib/BS_thread_pool/include"
)

target_link_libraries(
    total_domination PRIVATE
        common
	    SDL3_image::SDL3_image
	    SDL3_ttf::SDL3_ttf
)
if(NOT USING_ANDROID)
    target_link_libraries(
        total_domination PRIVATE
            SDL3_shadercross::SDL3_shadercross
    )
    add_dependencies(total_domination shadercross)
endif()

if(DEDICATED_SERVER)
    target_link_libraries(
        dedicated_server PRIVATE
            common
    )
endif()


if(USING_WINDOWS)
    set(MINGW_RUNTIME_DIR "/usr/x86_64-w64-mingw32/bin")
    set(DXC_ROOT
        "${ROOT_DIR}/lib/SDL_shadercross/external/DirectXShaderCompiler-binaries/windows"
    )

    set(MINGW_RUNTIME_DLLS
        "${MINGW_RUNTIME_DIR}/libgcc_s_seh-1.dll"
        "${MINGW_RUNTIME_DIR}/libstdc++-6.dll"
        "${MINGW_RUNTIME_DIR}/libwinpthread-1.dll"
    )
    set(DXC_RUNTIME_DLLS
        "${DXC_ROOT}/bin/x64/dxcompiler.dll"
        "${DXC_ROOT}/bin/x64/dxil.dll"
    )

    foreach(DLL IN LISTS MINGW_RUNTIME_DLLS DXC_RUNTIME_DLLS)
        if(NOT EXISTS "${DLL}")
            message(FATAL_ERROR "Missing runtime DLL: ${DLL}")
        endif()
    endforeach()

    add_custom_command(TARGET total_domination POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${MINGW_RUNTIME_DLLS}
            "$<TARGET_FILE_DIR:total_domination>"

        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${DXC_RUNTIME_DLLS}
            "$<TARGET_FILE_DIR:total_domination>"

        COMMAND_EXPAND_LISTS
    )
endif()


if(USING_WINDOWS)
    add_custom_command(
        TARGET total_domination POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${ROOT_DIR}/resources/build/run.bat"
            "${ROOT_DIR}/bin/run.bat"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${ROOT_DIR}/resources/build/RELEASE_README.md"
            "${ROOT_DIR}/bin/README.md"
    )
    if(OFFLINE_SHADERS AND NOT USING_ANDROID)
        add_custom_command(
            COMMENT "Compiling shaders..."
            DEPENDS "${ROOT_DIR}/bin/tools/shadercross.exe"
            WORKING_DIRECTORY "${ROOT_DIR}"
            COMMAND "${CMAKE_COMMAND}"
                "-DSHADER_SOURCE_DIR=${ROOT_DIR}/resources/shaders"
                "-DSHADER_RESULT_DIR=${ROOT_DIR}/bin/shaders"
                "-DSHADERCROSS=\"$wine {ROOT_DIR}/bin/tools/shadercross.exe\""
                "-DDXC_SHADER_SUPPORT=${DXC_SHADER_SUPPORT}"
                -P "${ROOT_DIR}/resources/build/compile_shaders.cmake"
        )
        message(STATUS "Finished compiling shaders!")
    endif()
elseif(USING_LINUX)
    if(DXC_SHADER_SUPPORT)
        add_custom_command(
            TARGET total_domination POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${ROOT_DIR}/lib/SDL_shadercross/external/DirectXShaderCompiler/lib/libdxcompiler.so"
                "${ROOT_DIR}/bin/lib/libdxcompiler.so"
        )
    endif()
    add_custom_command(
        TARGET total_domination POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${ROOT_DIR}/resources/build/run.sh"
            "${ROOT_DIR}/bin/run.sh"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${ROOT_DIR}/resources/build/RELEASE_README.md"
            "${ROOT_DIR}/bin/README.md"
    )
    if(OFFLINE_SHADERS AND NOT USING_ANDROID)
        add_custom_command(
            COMMENT "Compiling shaders..."
            DEPENDS "${ROOT_DIR}/bin/tools/shadercross"
            WORKING_DIRECTORY "${ROOT_DIR}"
            COMMAND "${CMAKE_COMMAND}"
                "-DSHADER_SOURCE_DIR=${ROOT_DIR}/resources/shaders"
                "-DSHADER_RESULT_DIR=${ROOT_DIR}/bin/shaders"
                "-DSHADERCROSS=${ROOT_DIR}/bin/tools/shadercross"
                "-DDXC_SHADER_SUPPORT=${DXC_SHADER_SUPPORT}"
                -P "${ROOT_DIR}/resources/build/compile_shaders.cmake"
        )
        message(STATUS "Finished compiling shaders!")
    endif()
endif()