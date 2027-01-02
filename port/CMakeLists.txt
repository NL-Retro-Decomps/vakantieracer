# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 The Grachten Racer decomp contributors
# Copyright (C) 2027 The vakantieracer contributors
# Additional attribution term under GPL section 7(b): see NOTICE.md
# The port of Vakantie Racer to modern systems, made like that of Grachten Racer. README.md says how to build it.
cmake_minimum_required(VERSION 3.24)
project(vakantieracer_port C CXX)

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
# One name in the archive has 20 letters and no 0 after them.
patch_source(dxdraw/fileio.cpp
    "strcpy(g_archiveFiles[i].m_name, name);" "memcpy(g_archiveFiles[i].m_name, name, sizeof(name));")
# A whole String for a %s: the original prints the text that comes first in there.
patch_source(engine/obj_mstx.cpp "Log(\" %s\\n\", g_textures[i].m_name);" "Log(\" %s\\n\", g_textures[i].m_name.GetText());")
patch_source(engine/obj_mstx.cpp
    "Log(\"Found %s\\n\", g_textures[i].m_name);" "Log(\"Found %s\\n\", g_textures[i].m_name.GetText());")
# The same in an error message, which also forgets the number of the argument.
patch_source(davi_script/function.cpp
    "m_name.c_str(), GetTypeName(arg->GetType()),
                                 GetTypeName((*parameter)->m_type.GetBase()));"
    "m_name.c_str(), (int)(arg - args.begin()), GetTypeName(arg->GetType()).c_str(),
                                 GetTypeName((*parameter)->m_type.GetBase()).c_str());")
# The two parts of the text overlap. Visual C++ copies them from the front.
patch_source(engine/obj_mstx.cpp "memcpy(text, text + 1, NAME_SIZE - 1);" "memmove(text, text + 1, NAME_SIZE - 1);")
# A stream can't be copied any more. This one writes to the same place.
patch_source(davi_script/log.cpp
    "static std::ostream s_output = std::cout;" "static std::ostream s_output(std::cout.rdbuf());")

# The original takes the arguments from the memory after the format. Today's compilers don't keep them there.
patch_source(davi_script/stream.h "FormatArguments(const char** format)" "FormatArguments(const char* format, va_list arguments)")
patch_source(davi_script/stream.cpp "FormatArguments(const char** format)" "FormatArguments(const char* format, va_list arguments)")
patch_source(davi_script/stream.cpp
    "vsprintf(text, *format, (va_list)(format + 1));" "vsnprintf(text, sizeof(text), format, arguments);")
set(TAKE_ARGUMENTS "va_list arguments;
    va_start(arguments, format);
    std::string text = FormatArguments(format, arguments);
    va_end(arguments);")
patch_source(davi_script/stream.cpp "return FormatArguments(&format);" "${TAKE_ARGUMENTS}
    return text;")
patch_source(davi_script/script_log.cpp "WriteScriptLog(FormatArguments(&format));" "${TAKE_ARGUMENTS}
    WriteScriptLog(text);")
patch_source(davi_script/log.cpp "throw \"Fatal error: \" + FormatArguments(&format);" "${TAKE_ARGUMENTS}
    throw \"Fatal error: \" + text;")
patch_source(davi_script/warning.cpp "    return s_hidesWarnings" "    ${TAKE_ARGUMENTS}
    return s_hidesWarnings")
patch_source(davi_script/warning.cpp "FormatArguments(&format) +" "text +")
# The original crashes when it stops before it has loaded its script.
patch_source(davi_script/program.cpp "    m_unit->Execute(\"OnUnLoad\");" "    if (!m_unit)
        return;
    m_unit->Execute(\"OnUnLoad\");")
# Streams that open a file of the game.
patch_source(davi_script/program.cpp "stream(file.c_str()," "stream(PortFindFile(file.c_str()),")
patch_source(davi_script/script_log.cpp "std::ofstream(path)" "std::ofstream(PortPathToWrite(path))")

# All files of the game, in the order of the original: the constructors of global objects run in that order, and some
# need what another one made. The place of a file is the middle one of its addresses, as in tools/build/build.py.
file(GLOB_RECURSE GAME_FILES CONFIGURE_DEPENDS RELATIVE ${ORIGINAL_SRC} ${ORIGINAL_SRC}/*.cpp)
set(PLACES)
foreach(file IN LISTS GAME_FILES)
    file(STRINGS ${ORIGINAL_SRC}/${file} addresses REGEX "^// FUNCTION: SPEL 0x[0-9a-f]+")
    list(TRANSFORM addresses REPLACE "^// FUNCTION: SPEL 0x([0-9a-f]+).*" "\\1")
    list(SORT addresses)
    list(LENGTH addresses count)
    set(place 0)
    if(count)
        math(EXPR middle "${count} / 2")
        list(GET addresses ${middle} place)
    endif()
    list(APPEND PLACES "${place} ${file}")
endforeach()
list(SORT PLACES)
list(TRANSFORM PLACES REPLACE "^[^ ]+ " "" OUTPUT_VARIABLE GAME_FILES)
game_sources(GAME_SOURCES ${GAME_FILES})

add_library(game OBJECT ${GAME_SOURCES})
target_include_directories(game PRIVATE ${GAME_TREE} compat compat/linux)
# The original reads one type as another in many places, now and then asks whether "this" is NULL, and has the maths
# of the x87 processor. Some loops read one item past the end of an array before they look at the index; GCC would leave
# out that look.
target_compile_options(game PRIVATE -mfpmath=387 -fno-strict-aliasing -fno-delete-null-pointer-checks
    -fno-aggressive-loop-optimizations -fwrapv
    "SHELL:-include ${CMAKE_CURRENT_SOURCE_DIR}/compat/vc6.h"
    -Wno-unknown-pragmas -Wno-unused-result -Wno-deprecated)
# These two keep functions of all kinds as void*.
set_source_files_properties(${GAME_TREE}/davi_script/builtins.cpp ${GAME_TREE}/game/script.cpp
    PROPERTIES COMPILE_OPTIONS "-fpermissive;-w")

# SDL3: the installed one if there is one for 32-bit programs, else its source.
option(PORT_SYSTEM_SDL "Use the SDL3 of the system" OFF)
if(PORT_SYSTEM_SDL)
    find_package(SDL3 REQUIRED CONFIG)
else()
    include(FetchContent)
    set(SDL_SHARED OFF CACHE BOOL "" FORCE)
    set(SDL_STATIC ON CACHE BOOL "" FORCE)
    set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
    # Only for programs that send fake key presses.
    set(SDL_X11_XTEST OFF CACHE BOOL "" FORCE)
    set(SDL_INSTALL OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(SDL3
        URL https://github.com/libsdl-org/SDL/releases/download/release-3.4.22/SDL3-3.4.22.tar.gz
        URL_HASH SHA256=60311d7eb782ba4db8dcf29c01c25e04071973a464a31dd96016dcdbe3ec9427
    )
    FetchContent_MakeAvailable(SDL3)
endif()

# What stands in for Windows and DirectX.
add_library(platform STATIC platform/controller.cpp platform/direct3d.cpp platform/directdraw.cpp
    platform/directinput.cpp    platform/directsound.cpp platform/files.cpp platform/mixer.cpp platform/renderer.cpp platform/settings.cpp
    platform/window.cpp platform/windows.cpp)
target_include_directories(platform PUBLIC compat/linux)
target_compile_options(platform PRIVATE -Wall)
target_link_libraries(platform PUBLIC SDL3::SDL3)

# FreeType draws the text of the menu. Without the libraries that it can use when they are there.
include(FetchContent)
foreach(library ZLIB BZIP2 PNG HARFBUZZ BROTLI)
    set(FT_DISABLE_${library} ON CACHE BOOL "" FORCE)
endforeach()
FetchContent_Declare(freetype
    URL https://download.savannah.gnu.org/releases/freetype/freetype-2.14.1.tar.xz
        https://downloads.sourceforge.net/project/freetype/freetype2/2.14.1/freetype-2.14.1.tar.xz
    URL_HASH SHA256=32427e8c471ac095853212a37aef816c60b42052d4d9e48230bab3bdf2936ccc
    EXCLUDE_FROM_ALL
)
FetchContent_MakeAvailable(freetype)

# The menu: written again in C++, after the Delphi source in src/menu.
add_library(menu STATIC menu/controls.cpp menu/data.cpp menu/films.cpp menu/forms.cpp menu/help.cpp menu/help_file.cpp
    menu/menu.cpp menu/picture.cpp menu/popups.cpp menu/results.cpp menu/screen.cpp menu/screens.cpp menu/sounds.cpp
    menu/text.cpp)
target_compile_options(menu PRIVATE -Wall)
target_link_libraries(menu PUBLIC platform PRIVATE freetype)

add_executable(vakantieracer main.cpp $<TARGET_OBJECTS:game>)
target_link_libraries(vakantieracer PRIVATE menu platform)
if(WIN32)
    # No black console window beside the game.
    set_target_properties(vakantieracer PROPERTIES WIN32_EXECUTABLE ON)
endif()

enable_testing()
add_executable(platform_tests tests/tests.cpp)
target_link_libraries(platform_tests PRIVATE platform)
add_test(NAME platform COMMAND platform_tests)
add_executable(menu_tests tests/menu_tests.cpp)
target_link_libraries(menu_tests PRIVATE menu)
add_test(NAME menu COMMAND menu_tests)
