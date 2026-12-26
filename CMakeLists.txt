cmake_minimum_required(VERSION 3.28)
project(heros_tail_recompiled C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

option(RECOMP_ABI_CHECK "Log stack and register violations at every translated call" OFF)
if(RECOMP_ABI_CHECK)
    # Both halves need it: the generated code checks, the kernel library logs.
    add_compile_definitions(RECOMP_ABI_CHECK=1)
endif()

option(HT_WARNINGS_AS_ERRORS "A warning in our own code ends the build, as in the CI" OFF)

add_compile_definitions(WIN32_LEAN_AND_MEAN NOMINMAX)
# The game libraries find the guest's registers through this (patch 0011).
add_compile_definitions(RECOMP_REGS_BLOCK=1)

if(NOT WIN32)
    # The toolkit's sound, controllers and windows are SDL2 there, whose functions
    # have the same names as SDL3's: ours replace them (patch 0006).
    set(XBOXRECOMP_SDL2 OFF)
    set(XBOXRECOMP_BUILD_D3D8 OFF)
endif()
# One sound device on every system, ours (patch 0016).
set(XBOXRECOMP_HOST_AUDIO ON)
include(cmake/PatchedToolkit.cmake)
if(NOT WIN32)
    include(cmake/OpenSSL.cmake)
endif()
# SYSTEM: a warning in the toolkit's headers is not one in our code.
add_subdirectory(${TOOLKIT_DIR} ${CMAKE_BINARY_DIR}/xboxrecomp SYSTEM)
include(cmake/Dependencies.cmake)

set(RUNTIME_SOURCES
    runtime/main.c
    runtime/options.c
    runtime/screenshots.c
    runtime/settings.c
    runtime/button_pictures.c
    runtime/console.c
    runtime/atlas.c
    runtime/controls.c
    runtime/crash.c
    runtime/d3d.c
    runtime/disc.c
    runtime/engine.c
    runtime/files.c
    runtime/game_menu.c
    runtime/gamepads.c
    runtime/guest_threads.c
    runtime/imports.c
    runtime/key_art.c
    runtime/library_host.c
    runtime/log.c
    runtime/manual.c
    runtime/manual_europe.c
    runtime/manual_usa.c
    runtime/menu_pointer.c
    runtime/menu_texts.c
    runtime/more_options.c
    runtime/packs.c
    runtime/sha256.c
    runtime/sound_device.c
    runtime/sound_mix.c
    runtime/sound_spatial.c
    runtime/start_map.c
    runtime/startup.c
    runtime/frame_rate.c
    runtime/saves.c
    runtime/save_convert.c
    runtime/save_card.c
    runtime/save_import.c
    runtime/switch2.c
    runtime/threads.c
    runtime/version.c
    runtime/window.c
    runtime/xbe_form.c
    runtime/launcher/art.c
    runtime/launcher/boxes.c
    runtime/launcher/checkpoint.c
    runtime/launcher/commands.c
    runtime/launcher/discs.c
    runtime/launcher/launcher.c
    runtime/launcher/pack_list.c
    runtime/launcher/remaster.c
    runtime/launcher/saves_page.c
    runtime/launcher/scene.c
    runtime/launcher/settings_page.c
    runtime/launcher/system_tools.c
    runtime/launcher/texts.c
    runtime/launcher/textures_page.c
    runtime/launcher/ui.c
    runtime/launcher/upscale.c
    runtime/launcher/work.c
    runtime/gpu/commands.c
    runtime/gpu/disc_textures.c
    runtime/gpu/known_shaders.c
    runtime/gpu/pipelines.c
    runtime/gpu/pixel_shader.c
    runtime/gpu/renderer.c
    runtime/gpu/shader_compiler.c
    runtime/gpu/shader_cross.c
    runtime/gpu/surfaces.c
    runtime/gpu/text.c
    runtime/gpu/texture_packs.c
    runtime/gpu/textures.c
    runtime/gpu/timing.c
    runtime/gpu/vertex_shader.c
    runtime/gpu/vertices.c
)

# The revision and the time of the build, written again at every build.
set(version_header "${CMAKE_BINARY_DIR}/generated/version_info.h")
add_custom_target(version_info
    COMMAND ${CMAKE_COMMAND} -DSOURCE=${CMAKE_CURRENT_SOURCE_DIR} -DOUT=${version_header}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/WriteVersion.cmake
    BYPRODUCTS "${version_header}")

# What config/<version>.json says about each disc, for runtime/manual_<version>.c.
set(constants "")
foreach(version europe usa)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/config/${version}.json")
    file(READ "config/${version}.json" config)
    string(TOUPPER ${version} upper)
    foreach(key title xbe_sha256 built_day built_time)
        string(JSON value GET "${config}" ${key})
        string(TOUPPER ${key} name)
        string(APPEND constants "#define ${upper}_${name} \"${value}\"\n")
    endforeach()
    string(JSON value ERROR_VARIABLE none GET "${config}" also_sha256)
    if(none)
        set(value "")
    endif()
    string(APPEND constants "#define ${upper}_ALSO_SHA256 \"${value}\"\n")
    string(JSON value GET "${config}" refresh)
    string(APPEND constants "#define ${upper}_REFRESH ${value}\n")
    string(JSON value GET "${config}" save_maps)
    string(APPEND constants "#define ${upper}_SAVE_MAPS ${value}\n")
endforeach()
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/generated/disc_constants.h" CONTENT "${constants}" @ONLY)

# The launcher's pictures and fonts, too large for arrays in C: a resource on Windows, and what the
# assembler's .incbin takes in elsewhere (runtime/launcher/art.c).
set(art_names "")
set(art_resources "")
set(art_files "")
set(art_number 0)
foreach(file assets/launcher/sun.jpg assets/launcher/gate.jpg assets/launcher/glow.jpg
        assets/launcher/moon.jpg assets/launcher/crystal.jpg assets/launcher/normal.jpg assets/launcher/colour.jpg
        assets/launcher/masks.png assets/launcher/fields.png assets/launcher/locked.jpg assets/launcher/things.png
        assets/launcher/kit.jpg assets/launcher/kit.png assets/launcher/panel.jpg third_party/fonts/menu.ttf)
    set(path "${CMAKE_CURRENT_SOURCE_DIR}/${file}")
    list(APPEND art_files "${path}")
    math(EXPR art_number "${art_number} + 1")
    get_filename_component(name "${file}" NAME)
    string(MAKE_C_IDENTIFIER "${name}" name)
    string(TOUPPER "${name}" name)
    string(APPEND art_names "    ART(${name}, ${art_number}, \"${path}\") \\\n")
    string(APPEND art_resources "${art_number} RCDATA \"${path}\"\n")
endforeach()
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/generated/art_files.h" CONTENT "#define ART_FILES(ART) \\\n${art_names}\n" @ONLY)
set_source_files_properties(runtime/launcher/art.c PROPERTIES OBJECT_DEPENDS "${art_files}")

# The program holds nothing of the game: it loads a library with the translated code
# of the player's disc (recomp compile).
set(target heros-tail-recompiled)
add_executable(${target} ${RUNTIME_SOURCES})
target_include_directories(${target} PRIVATE runtime "${CMAKE_BINARY_DIR}/generated")
target_include_directories(${target} SYSTEM PRIVATE "${TOOLKIT_DIR}/templates/runtime" ${TOOLKIT_DIR}/include third_party/stb)
add_dependencies(${target} version_info)
target_link_libraries(${target} PRIVATE xboxrecomp SDL3::SDL3 glslang SPIRV
    glslang-default-resource-limits spirv-cross-c)
# Outside Windows the library takes g_recomp_regs from the program by name.
set_target_properties(${target} PROPERTIES ENABLE_EXPORTS ON)
if(WIN32)
    file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/generated/art.rc" CONTENT "${art_resources}" @ONLY)
    set_source_files_properties("${CMAKE_BINARY_DIR}/generated/art.rc" PROPERTIES OBJECT_DEPENDS "${art_files}")
    target_sources(${target} PRIVATE "${CMAKE_BINARY_DIR}/generated/art.rc" packaging/windows/heros-tail-recompiled.manifest)
    target_link_libraries(${target} PRIVATE d3d11 d3dcompiler dxgi dxguid winmm dbghelp shell32 ole32
        winusb cfgmgr32)
endif()
if(MSVC)
    target_compile_definitions(${target} PRIVATE _CRT_SECURE_NO_WARNINGS)
    # The pdb names functions in crash reports. Guest calls nest host calls, so 1 MB of stack is not enough.
    # With the windows subsystem a double click opens no console (use_terminal in main.c).
    target_link_options(${target} PRIVATE /DEBUG /OPT:REF /STACK:67108864
        /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup)
endif()

# Test tones through the sound stage's mixes (tools/sound_check.c); not in the packages.
add_executable(sound-check tools/sound_check.c runtime/sound_mix.c)
target_include_directories(sound-check PRIVATE runtime)
if(NOT WIN32)
    target_link_libraries(sound-check PRIVATE m)
endif()

# Which button of a controller does what, with a controller that SDL plays (tools/pads_check.c).
add_executable(pads-check tools/pads_check.c runtime/gamepads.c runtime/settings.c runtime/switch2.c)
target_include_directories(pads-check PRIVATE runtime)
target_include_directories(pads-check SYSTEM PRIVATE ${TOOLKIT_DIR}/src ${TOOLKIT_DIR}/src/input ${TOOLKIT_DIR}/include)
target_link_libraries(pads-check PRIVATE SDL3::SDL3)
if(WIN32)
    target_link_libraries(pads-check PRIVATE winusb cfgmgr32 ole32)
endif()

# What needs no disc: ctest --preset release. The game itself is tested with tools/run.py.
enable_testing()
add_test(NAME sound COMMAND sound-check)
add_test(NAME pads COMMAND pads-check)

# The translator, which prepares a disc. Its key is the sha256 of its sources: a disc
# translated by another one is translated again (cmake/RecompKey.cmake).
file(GLOB RECOMP_SOURCES CONFIGURE_DEPENDS recomp/*.c recomp/*.h)
set(RECOMP_KEY_HEADER "${CMAKE_BINARY_DIR}/recomp_key/recomp_key.h")
add_custom_command(OUTPUT ${RECOMP_KEY_HEADER}
    COMMAND ${CMAKE_COMMAND} -DFOLDER=${CMAKE_SOURCE_DIR}/recomp -DOUT=${RECOMP_KEY_HEADER}
        -P ${CMAKE_SOURCE_DIR}/cmake/RecompKey.cmake
    DEPENDS ${RECOMP_SOURCES} ${CMAKE_SOURCE_DIR}/cmake/RecompKey.cmake)
add_executable(recomp ${RECOMP_SOURCES} runtime/sha256.c runtime/xbe_form.c ${RECOMP_KEY_HEADER})
target_include_directories(recomp PRIVATE "${CMAKE_BINARY_DIR}/recomp_key")
target_link_libraries(recomp PRIVATE capstone SDL3::SDL3)
if(WIN32)
    target_sources(recomp PRIVATE packaging/windows/heros-tail-recompiled.manifest)
endif()
if(MSVC)
    target_compile_options(recomp PRIVATE /W4)
    target_compile_definitions(recomp PRIVATE _CRT_SECURE_NO_WARNINGS)
else()
    target_compile_options(recomp PRIVATE -Wall -Wextra)
endif()

if(MSVC)
    # A function without its header: other compilers refuse it, this one would guess what it takes.
    foreach(ours ${target} recomp sound-check pads-check)
        target_compile_options(${ours} PRIVATE $<$<COMPILE_LANGUAGE:C>:/we4013>)
    endforeach()
endif()

set_target_properties(${target} recomp sound-check pads-check PROPERTIES COMPILE_WARNING_AS_ERROR ${HT_WARNINGS_AS_ERRORS})

include(cmake/Summary.cmake)
