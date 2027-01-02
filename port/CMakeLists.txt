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

if(EMSCRIPTEN)
    add_compile_options(-fwasm-exceptions)
    add_link_options(-fwasm-exceptions)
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
# The date in a script has 4 bytes, also where a time_t has more.
patch_source(davi_script/module.cpp "in.read((char*)&m_compileTime, sizeof(m_compileTime));"
    "m_compileTime = ReadInt(in);")
# More of the road can be drawn. Only drawn: the cars still go by g_visibleChunks.
patch_source(game/gm_main.cpp "#include \"settings.h\"" "#include \"settings.h\"\n#include <enhanced.h>")
foreach(call "g_road.Draw(GetFirstVisibleChunk(2), " "DrawObjects(GetFirstVisibleChunk(2), "
        "DrawWaypoints(GetFirstVisibleChunk(2), ")
    patch_source(game/gm_main.cpp "${call}g_visibleChunks" "${call}PortGetVisibleChunks(g_visibleChunks, g_chunkCount)")
endforeach()
patch_source(game/gm_main.cpp "chunk = g_cameraChunk - g_visibleChunks + behind;"
    "chunk = g_cameraChunk - PortGetVisibleChunks(g_visibleChunks, g_chunkCount) + behind;")
patch_source(game/gm_main.cpp "            chunk = g_cameraChunk - behind;
        else
            chunk = g_cameraChunk - g_visibleChunks / 2;"
    "            chunk = g_cameraChunk - behind;
        else
            chunk = g_cameraChunk - PortGetVisibleChunks(g_visibleChunks, g_chunkCount) / 2;")
patch_source(game/gm_main.cpp "- PortGetVisibleChunks(g_visibleChunks, g_chunkCount) + behind;
        else
            chunk = g_cameraChunk - g_visibleChunks / 2;"
    "- PortGetVisibleChunks(g_visibleChunks, g_chunkCount) + behind;
        else
            chunk = g_cameraChunk - PortGetVisibleChunks(g_visibleChunks, g_chunkCount) / 2;")
# On a wide screen the instruments at the right go to the edge, and the tint of the whole picture covers all of it. The
# letters of a text go where the text goes.
patch_source(game/hud_element.cpp "#include \"settings.h\"" "#include \"settings.h\"\n#include <enhanced.h>")
patch_source(game/hud_element.cpp "    g_objectTypes[m_object].Draw();"
    "    PortPlaceInstrument(parent.m_position.x != 0.0f ? parent.m_position.x : position.x);
    g_objectTypes[m_object].Draw();
    PortPlaceInstrument(0.0f);")
patch_source(game/hud_element.cpp "    g_objectTypes[m_object].m_scale = parent.m_scale * GetScale();"
    "    g_objectTypes[m_object].m_scale = parent.m_scale * GetScale();
    if (GetName() == \"OVL_FROZEN_FRAME\")
        g_objectTypes[m_object].m_scale.x *= 1.0f + 2.0f * PortGetSideSpace();")
# The two parts of the text overlap. Visual C++ copies them from the front.
patch_source(engine/obj_mstx.cpp "memcpy(text, text + 1, NAME_SIZE - 1);" "memmove(text, text + 1, NAME_SIZE - 1);")
# The loop of the race as a function for one picture, see PortRunLoop.
patch_source(game/main.cpp "#include \"settings.h\"" "#include \"settings.h\"\n#include <port.h>")
patch_source(game/main.cpp "        while (g_isRunning)
        {" "        PortRunLoop([]() {
            if (!g_isRunning)
                return false;")
patch_source(game/main.cpp "            if (HandleGameMessages())
                break;" "            if (HandleGameMessages())
                return false;")
patch_source(game/main.cpp "            g_copRadio.Update();
        }" "            g_copRadio.Update();
            return true;
        }, []() {")
patch_source(game/main.cpp "        exit_main();
    }" "        exit_main();
        });
    }")
if(EMSCRIPTEN)
    patch_source(davi_script/items.h "struct ScriptItem
{" "struct ScriptPointer
{
    void* m_pointer;
    ScriptPointer(int = 0) : m_pointer(0) {}
    template <class T> ScriptPointer(T* function) : m_pointer((void*)function) {}
    operator void*() const { return m_pointer; }
};

struct ScriptItem
{")
    patch_source(davi_script/items.h "void* m_get;" "ScriptPointer m_get;")
    patch_source(davi_script/items.h "void* m_set;" "ScriptPointer m_set;")
    # In its library cout is in a namespace of its own.
    patch_source(davi_script/log.cpp "namespace std
{
extern ostream cout;
}" "#include <iostream>")
    # Visual C++ and GCC work out the arguments of a function from the last to the first, and Clang the other way
    # around. That matters where more than one is a random number.
    foreach(file game/gfx_sprk.cpp game/par_main.cpp game/par_spark.cpp)
        patch_source(${file} "#include \"settings.h\"" "#include \"settings.h\"\nstatic float g_second, g_third;")
    endforeach()
    set(number "rand() % 500 - 250.0f")
    patch_source(game/gfx_sprk.cpp "Vector3(${number}, ${number}, ${number})"
        "Vector3((g_third = ${number}, g_second = ${number}, ${number}), g_second, g_third)")
    macro(patch_random_pair file first second)
        patch_source(${file} "GetRandom(${first}), GetRandom(${second})"
            "(g_second = GetRandom(${second}), GetRandom(${first})), g_second")
    endmacro()
    patch_random_pair(game/par_main.cpp "1.0f, 3.0f" "0.5f, 2.0f")
    patch_random_pair(game/par_main.cpp "1.5f, 2.5f" "0.25f, 1.0f")
    patch_random_pair(game/par_spark.cpp "0.0f, 1.0f" "0.5f, 2.0f")
    # A program in a browser can't wait for a key: it only hears about keys between two pictures. See PortWaitFor.
    patch_source(game/gm_main.cpp "#include \"settings.h\"" "#include \"settings.h\"\n#include <port.h>")
    patch_source(game/gm_main.cpp "void WaitForKey()
{
    int isPressed = 0;
    while (IsKeyDown('P'))
        ;
    do
    {
        for (int key = 0; key < 256; key++)
        {
            if (IsKeyDown(key))
            {
                isPressed = 1;
                while (IsKeyDown(key))
                    ;
            }
        }
    } while (!isPressed);
}" "bool WaitForKey()
{
    static int s_held = 'P';
    static bool s_isPressed = false;
    if (s_held && IsKeyDown(s_held))
        return false;
    s_held = 0;
    for (int key = 1; key < 256 && !s_held; key++)
        if (IsKeyDown(key))
            s_held = key;
    if (s_held)
        s_isPressed = true;
    else if (s_isPressed)
    {
        s_held = 'P';
        s_isPressed = false;
        return true;
    }
    return false;
}")
    patch_source(game/gm_main.cpp "void AskToQuit()
{
    int quit = 0;
    while (IsKeyDown(VK_ESCAPE))
        ;
    while (!quit)
    {
        if (IsKeyDown('J') || IsKeyDown('Y'))
        {
            quit = 1;
            SetGameState(4);
        }
        if (IsKeyDown(VK_ESCAPE) || IsKeyDown('N'))
        {
            while (IsKeyDown(VK_ESCAPE))
                ;
            return;
        }
    }
}" "bool AskToQuit()
{
    static bool s_isAsking = false, s_isLeaving = false;
    if (IsKeyDown(VK_ESCAPE))
    {
        s_isLeaving = s_isAsking;
        return false;
    }
    s_isAsking = true;
    bool quits = !s_isLeaving && (IsKeyDown('J') || IsKeyDown('Y'));
    if (quits)
        SetGameState(4);
    if (!quits && !s_isLeaving && !IsKeyDown('N'))
        return false;
    s_isAsking = s_isLeaving = false;
    return true;
}")
    patch_source(game/gm_main.cpp "    int timers[3] =" "    static int timers[3] =")
    patch_source(game/gm_main.cpp "    int volume = GetLineVolume(4);" "    static int volume;
    volume = GetLineVolume(4);")
    patch_source(game/gm_main.cpp "    switch (g_pauseMode)
    {
    case 1:
        WaitForKey();
        break;
    case 2:
        AskToQuit();
        break;
    }
    g_overlay.m_state" "    PortWaitFor(g_pauseMode == 1 ? WaitForKey : AskToQuit, []() {
    int i;
    g_overlay.m_state")
    patch_source(game/gm_main.cpp "    SetLineVolume(4, volume);
    g_timing.Reset();
}" "    SetLineVolume(4, volume);
    g_timing.Reset();
    });
}")
    patch_source(game/ev_finis.cpp "    if (!IsKeyDown(VK_ESCAPE) && !IsKeyDown(VK_RETURN) && !IsKeyDown(VK_SPACE))
        return 0;
    while (IsKeyDown(VK_ESCAPE) || IsKeyDown(VK_RETURN) || IsKeyDown(VK_SPACE))
        ;
    return 1;" "    static bool s_isPressed = false;
    bool isDown = IsKeyDown(VK_ESCAPE) || IsKeyDown(VK_RETURN) || IsKeyDown(VK_SPACE);
    bool isOver = s_isPressed && !isDown;
    s_isPressed = isDown;
    return isOver;")
    # The menus for the makers of the game wait for keys everywhere.
    patch_source(game/gm_ini.cpp "g_tweakMode = read_ini_value_setting(\"helpdesk\", \"tweak_mode\");"
        "g_tweakMode = 0;")
endif()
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
target_include_directories(game PRIVATE ${GAME_TREE} compat compat/linux platform)
# The original reads one type as another in many places, now and then asks whether "this" is NULL, and has the maths
# of the x87 processor. Some loops read one item past the end of an array before they look at the index; GCC would leave
# out that look.
if(NOT EMSCRIPTEN) # that has no x87, and another compiler
    target_compile_options(game PRIVATE -mfpmath=387 -fno-aggressive-loop-optimizations)
endif()
target_compile_options(game PRIVATE -fno-strict-aliasing -fno-delete-null-pointer-checks -fwrapv
    "SHELL:-include ${CMAKE_CURRENT_SOURCE_DIR}/compat/vc6.h"
    -Wno-unknown-pragmas -Wno-unused-result -Wno-deprecated)
# These two keep functions of all kinds as void*. Clang has no option for that, so there the type of the list changes.
set_source_files_properties(${GAME_TREE}/davi_script/builtins.cpp ${GAME_TREE}/game/script.cpp
    PROPERTIES COMPILE_OPTIONS "$<$<CXX_COMPILER_ID:GNU>:-fpermissive>;-w")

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
add_library(platform STATIC platform/commands.cpp platform/controller.cpp platform/direct3d.cpp platform/directdraw.cpp
    platform/enhanced.cpp
    platform/directinput.cpp platform/directsound.cpp platform/files.cpp platform/mixer.cpp platform/settings.cpp
    platform/window.cpp platform/windows.cpp)
if(EMSCRIPTEN)
    target_sources(platform PRIVATE platform/renderer_web.cpp)
else()
    target_sources(platform PRIVATE platform/renderer.cpp)
endif()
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

if(EMSCRIPTEN)
    target_link_options(platform PUBLIC -sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2 -sALLOW_MEMORY_GROWTH)
    # web/game.js starts it, for each part anew, once the player's files are there.
    target_link_options(vakantieracer PRIVATE
        -sINITIAL_MEMORY=128MB -sSTACK_SIZE=4MB -sINVOKE_RUN=0 -sEXIT_RUNTIME -sFORCE_FILESYSTEM
        -sMODULARIZE -sEXPORT_NAME=createVakantieRacer -sEXPORTED_RUNTIME_METHODS=callMain,FS)
    set_target_properties(vakantieracer PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/site)
    foreach(file cd.js game.js index.html index.js savedgames.js)
        configure_file(web/${file} ${CMAKE_CURRENT_BINARY_DIR}/site/${file} COPYONLY)
    endforeach()
    foreach(file LICENSE NOTICE.md LICENSES/MIT.txt)
        configure_file(../${file} ${CMAKE_CURRENT_BINARY_DIR}/site/${file} COPYONLY)
    endforeach()
    # The tests run in Node, with the files of the computer.
    add_link_options(-sNODERAWFS -sSTACK_SIZE=4MB -sEXIT_RUNTIME)
endif()

enable_testing()
add_executable(platform_tests tests/tests.cpp)
target_link_libraries(platform_tests PRIVATE platform)
add_test(NAME platform COMMAND platform_tests)
add_executable(menu_tests tests/menu_tests.cpp)
target_link_libraries(menu_tests PRIVATE menu)
add_test(NAME menu COMMAND menu_tests)
if(EMSCRIPTEN)
    add_test(NAME web COMMAND ${CMAKE_CROSSCOMPILING_EMULATOR} ${CMAKE_CURRENT_SOURCE_DIR}/tests/web_test.js)
    add_test(NAME saved_games COMMAND ${CMAKE_CROSSCOMPILING_EMULATOR}
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/savedgames_test.js)
endif()
