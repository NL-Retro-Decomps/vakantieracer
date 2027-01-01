# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 The Grachten Racer decomp contributors
# Copyright (C) 2027 The vakantieracer contributors
# Additional attribution term under GPL section 7(b): see NOTICE.md
# The port of Vakantie Racer to modern systems, made like that of Grachten Racer. README.md says how to build it.
cmake_minimum_required(VERSION 3.24)
project(vakantieracer_port CXX)

# The original code counts on 4-byte pointers and longs: it writes its structures to files as they are in memory.
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "The port is 32-bit for now: cmake --preset linux")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()

include(cmake/sources.cmake)

# Visual C++ 6.0 accepts a few things that today's compilers don't. In templates: no "typename" for a type of the
# parameter, and no "this->" for a member of the base class.
patch_source(game/list.h "std::list<T>::iterator" "typename std::list<T>::iterator")
patch_source(davisupportlib/commoncreator.h "+ m_name)" "+ this->m_name)")
# The variable of a loop goes on after it.
patch_source(engine/animsys.cpp
    "    for (int i = 0; i < g_meshListArray[anim].m_count; i++)
        if (g_meshListArray[anim].m_items[i] == -1)
            return i;"
    "    int i;
    for (i = 0; i < g_meshListArray[anim].m_count; i++)
        if (g_meshListArray[anim].m_items[i] == -1)
            return i;")
patch_source(engine/obj_mstx.cpp
    "    for (int i = 0; i < ANIM_COUNT; i++)
        if (g_anims[i].m_mesh < 0)
            break;"
    "    int i;
    for (i = 0; i < ANIM_COUNT; i++)
        if (g_anims[i].m_mesh < 0)
            break;")
patch_source(engine/rd_plane.cpp "for (i = 0; i < 2; i++)" "for (int i = 0; i < 2; i++)")
patch_source(game/car_whl.cpp
    "for (i = 0; i < g_meshes[mesh].m_vertexCount; i++)" "for (int i = 0; i < g_meshes[mesh].m_vertexCount; i++)")
# A function that wants to change its argument can't get a nameless one.
patch_source(game/script.cpp
    "CallMethod(&object, \"CBonus\", method, ScriptArgs());"
    "ScriptArgs none;
        CallMethod(&object, \"CBonus\", method, none);")
# A stream can't be copied any more. This one writes to the same place.
patch_source(davi_script/log.cpp
    "static std::ostream s_output = std::cout;" "static std::ostream s_output(std::cout.rdbuf());")

# All files of the game. port/src/ has its own version of some.
file(GLOB_RECURSE GAME_FILES CONFIGURE_DEPENDS RELATIVE ${ORIGINAL_SRC} ${ORIGINAL_SRC}/*.cpp)
game_sources(GAME_SOURCES ${GAME_FILES})

add_library(game STATIC ${GAME_SOURCES})
target_include_directories(game PUBLIC ${GAME_TREE} compat compat/linux)
# The original reads one type as another in many places, now and then asks whether "this" is NULL, and has the maths
# of the x87 processor.
target_compile_options(game PUBLIC -mfpmath=387 -fno-strict-aliasing -fno-delete-null-pointer-checks
    "$<$<COMPILE_LANGUAGE:CXX>:SHELL:-include ${CMAKE_CURRENT_SOURCE_DIR}/compat/vc6.h>"
    -Wno-unknown-pragmas -Wno-unused-result -Wno-deprecated)
# These two keep functions of all kinds as void*.
set_source_files_properties(${GAME_TREE}/davi_script/builtins.cpp ${GAME_TREE}/game/script.cpp
    PROPERTIES COMPILE_OPTIONS "-fpermissive;-w")
