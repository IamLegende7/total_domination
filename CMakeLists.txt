cmake_minimum_required(VERSION 4.0)
project(Total_Domination)


option(PROFILING                         "Enable gprof profiling"                                                           OFF)
set(   OS "linux-gnu"       CACHE STRING "OS to compile for (from GNU/Linux). ['linux-gnu', 'linux-android', 'windows']"       )
set(   ANDROID_VERSION "17" CACHE STRING "Android version to use. Default: '17'"                                               )
option(DEDICATED_SERVER                  "Compile the dedicated server aswell. You will need it for singleplayer."          ON )
option(RELEASE                           "Compile without debugging option."                                                OFF)
option(DOWNLOAD                          "Download submodules"                                                              ON )
option(STANDALONE                        "Compile dependencies like SDL3 and ship with them"                                ON )
option(OFFLINE_SHADERS                   "Compile shaders after compiling TD, allowing for the use of offline shaders"      OFF)
option(DXC_SHADER_SUPPORT                "Compile or fetch the DXC compiler lib"                                            OFF)

string(COMPARE EQUAL "${OS}" "linux-gnu"     USING_LINUX  )
string(COMPARE EQUAL "${OS}" "linux-android" USING_ANDROID)
string(COMPARE EQUAL "${OS}" "windows"       USING_WINDOWS)


set(CMAKE_CXX_STANDARD 17)
if(NOT RELEASE)
    set(CMAKE_BUILD_TYPE Debug)
endif()
set(ROOT_DIR "${CMAKE_CURRENT_SOURCE_DIR}")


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

if(USING_LINUX)
    set(CMAKE_BUILD_RPATH "$ORIGIN/lib;$ORIGIN")
    set(CMAKE_INSTALL_RPATH "$ORIGIN/lib;$ORIGIN")
    set(CMAKE_BUILD_RPATH_USE_ORIGIN TRUE)
    set(CMAKE_INSTALL_RPATH_USE_LINK_PATH FALSE)
endif()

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
    set(GCC_FLAGS -g -O0 -Wall -Wextra)
    if (PROFILING)
        list(APPEND GCC_FLAGS -pg)
    endif()
else()
    set(GCC_FLAGS -g -O3 -Wall -Wextra)
endif()

if(NOT USING_ANDROID)
    target_compile_options(
        common PRIVATE
            ${GCC_FLAGS}
    )

    target_link_options(
        common PRIVATE 
	        ${GCC_FLAGS}
    )

    target_compile_options(
        total_domination PRIVATE
            ${GCC_FLAGS}
    )

    target_link_options(
        total_domination PRIVATE 
	        ${GCC_FLAGS}
    )

    if(DEDICATED_SERVER)
        target_compile_options(
            dedicated_server PRIVATE
                ${GCC_FLAGS}
        )

        target_link_options(
            dedicated_server PRIVATE 
	            ${GCC_FLAGS}
        )
    endif()
endif()


if(NOT USING_ANDROID)
    set_target_properties(
        common PROPERTIES
	        OUTPUT_NAME td_common
            RUNTIME_OUTPUT_DIRECTORY "${ROOT_DIR}/bin/lib"
	        LIBRARY_OUTPUT_DIRECTORY "${ROOT_DIR}/bin/lib"
    )

    set_target_properties(
        total_domination PROPERTIES
	        OUTPUT_NAME total_domination
            RUNTIME_OUTPUT_DIRECTORY "${ROOT_DIR}/bin"
	        LIBRARY_OUTPUT_DIRECTORY "${ROOT_DIR}/bin/lib"
    )


    if(DEDICATED_SERVER)
        set_target_properties(
            dedicated_server PROPERTIES
	            OUTPUT_NAME dedicated_server
                RUNTIME_OUTPUT_DIRECTORY "${ROOT_DIR}/bin"
	            LIBRARY_OUTPUT_DIRECTORY "${ROOT_DIR}/bin/lib"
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
    include("${ROOT_DIR}/resources/build/windows_shadercross.cmake")
elseif(USING_ANDROID)

endif()


if(STANDALONE)
    add_subdirectory(lib/SDL EXCLUDE_FROM_ALL)
    add_subdirectory(lib/SDL_image EXCLUDE_FROM_ALL)
    add_subdirectory(lib/SDL_ttf EXCLUDE_FROM_ALL)
    add_subdirectory(lib/SDL_net EXCLUDE_FROM_ALL)
    if (NOT USING_ANDROID)
        set(_saved_install_bindir "${CMAKE_INSTALL_BINDIR}")
        set(CMAKE_INSTALL_BINDIR "${ROOT_DIR}/bin/tools")
        add_subdirectory(lib/SDL_shadercross EXCLUDE_FROM_ALL)
        set(CMAKE_INSTALL_BINDIR "${_saved_install_bindir}")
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

target_link_libraries(
    common PUBLIC
        SDL3::SDL3
	    SDL3_net::SDL3_net
	    SimpleIni::SimpleIni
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
endif()

if(DEDICATED_SERVER)
    target_link_libraries(
        dedicated_server PRIVATE
            common
    )
endif()


if(USING_WINDOWS)
    include("${ROOT_DIR}/resources/build/windows_linking.cmake")
    add_custom_command(
        TARGET total_domination POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${ROOT_DIR}/resources/build/run.bat"
            "${ROOT_DIR}/bin/run.sh"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${ROOT_DIR}/resources/build/RELEASE_README.md"
            "${ROOT_DIR}/bin/README.md"
    )
    if(OFFLINE_SHADERS AND NOT USING_ANDROID)
        add_custom_command(
            COMMENT "Compiling shaders..."
            DEPENDS "${ROOT_DIR}/bin/lib/shadercross.exe"
            WORKING_DIRECTORY "${ROOT_DIR}"
            COMMAND "${CMAKE_COMMAND}"
                "-DSHADER_SOURCE_DIR=${ROOT_DIR}/resources/shaders"
                "-DSHADER_RESULT_DIR=${ROOT_DIR}/bin/shaders"
                "-DSHADERCROSS=${ROOT_DIR}/bin/tools/shadercross.exe"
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
            DEPENDS "${ROOT_DIR}/bin/lib/shadercross"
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