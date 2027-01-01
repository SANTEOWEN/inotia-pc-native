cmake_minimum_required(VERSION 3.16)
project(inotia_pc_native VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# What players see as the name of the game: here, in the APK and in the names of the release files
file(STRINGS game-name.txt GAME_NAME LIMIT_COUNT 1 ENCODING UTF-8)
string(REGEX REPLACE "([\\\"])" "\\\\\\1" GAME_NAME "${GAME_NAME}")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS game-name.txt)

# The patch notes, as a string for src/game/menu/patchnotes.c
file(READ patch-notes.txt PATCH_NOTES)
string(REPLACE "\r" "" PATCH_NOTES "${PATCH_NOTES}")
string(REPLACE "\\" "\\\\" PATCH_NOTES "${PATCH_NOTES}")
string(REPLACE "\"" "\\\"" PATCH_NOTES "${PATCH_NOTES}")
string(REPLACE "\n" "\\n\"\n    \"" PATCH_NOTES "${PATCH_NOTES}")
file(CONFIGURE OUTPUT generated/patchnotes_text.h @ONLY
  CONTENT "static const char PATCHNOTES_TEXT[] =\n    \"@PATCH_NOTES@\";\n")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS patch-notes.txt)

# The picture of the world map, as bytes for src/game/worldmap/worldmap_picture.c
file(READ src/game/worldmap/worldmap.png WORLDMAP_PNG HEX)
string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," WORLDMAP_PNG "${WORLDMAP_PNG}")
string(REGEX REPLACE "(................................................................................)" "\\1\n    " WORLDMAP_PNG "${WORLDMAP_PNG}")
file(CONFIGURE OUTPUT generated/worldmap_png.h @ONLY
  CONTENT "static const unsigned char WORLDMAP_PNG[] = {\n    @WORLDMAP_PNG@\n};\n")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS src/game/worldmap/worldmap.png)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "Build type" FORCE)
endif()

if(ANDROID)
  # ARM: char is unsigned there, and the game code was written and tested with a signed one.
  add_compile_options(-fsigned-char)
  # Phones with 16 KB memory pages
  add_link_options(-Wl,-z,max-page-size=16384)
endif()

option(INOTIA_SANITIZE      "Build with AddressSanitizer + UndefinedBehaviorSanitizer" OFF)
option(INOTIA_WERROR        "Treat warnings as errors" OFF)
option(INOTIA_FETCH_SDL2    "Always download/build SDL2 instead of using a system copy" OFF)
option(INOTIA_STATIC_SDL2   "Link SDL2 statically when it is built from source" ON)
option(INOTIA_DEV_OPTIONS   "Start options for testing (src/game/state/devoptions.h)" OFF)
option(INOTIA_WIN32_CONSOLE "Keep a console window on Windows (log output)" ON)

# ---------------------------------------------------------------------------
# SDL2: system package first, FetchContent fallback
# ---------------------------------------------------------------------------
if(NOT INOTIA_FETCH_SDL2)
  find_package(SDL2 CONFIG QUIET)
  if(NOT SDL2_FOUND)
    find_package(SDL2 MODULE QUIET)
  endif()
endif()

if(TARGET SDL2::SDL2 OR TARGET SDL2::SDL2-static)
  message(STATUS "inotia: using system SDL2 ${SDL2_VERSION}")
  set(INOTIA_SDL2_FETCHED OFF)
else()
  message(STATUS "inotia: SDL2 not found -> fetching SDL2 source")
  include(FetchContent)
  FetchContent_Declare(SDL2
    URL https://github.com/libsdl-org/SDL/releases/download/release-2.30.10/SDL2-2.30.10.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
  if(INOTIA_STATIC_SDL2)
    set(SDL_SHARED OFF CACHE BOOL "" FORCE)
    set(SDL_STATIC ON CACHE BOOL "" FORCE)
  else()
    set(SDL_SHARED ON CACHE BOOL "" FORCE)
    set(SDL_STATIC OFF CACHE BOOL "" FORCE)
  endif()
  set(SDL_TEST OFF CACHE BOOL "" FORCE)
  set(SDL2_DISABLE_INSTALL ON CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(SDL2)
  set(INOTIA_SDL2_FETCHED ON)
endif()

if(TARGET SDL2::SDL2-static AND (INOTIA_SDL2_FETCHED AND INOTIA_STATIC_SDL2 OR NOT TARGET SDL2::SDL2))
  set(INOTIA_SDL2_LIB SDL2::SDL2-static)
else()
  set(INOTIA_SDL2_LIB SDL2::SDL2)
endif()

# ---------------------------------------------------------------------------
# Warnings / sanitizers (applied per target, never to SDL)
# ---------------------------------------------------------------------------
function(inotia_target_flags tgt)
  if(MSVC)
    target_compile_options(${tgt} PRIVATE /W4 /utf-8)
    target_compile_definitions(${tgt} PRIVATE _CRT_SECURE_NO_WARNINGS)
    if(INOTIA_WERROR)
      target_compile_options(${tgt} PRIVATE /WX)
    endif()
    if(INOTIA_SANITIZE)
      target_compile_options(${tgt} PRIVATE /fsanitize=address)
    endif()
  else()
    target_compile_options(${tgt} PRIVATE -Wall -Wextra)
    if(INOTIA_WERROR)
      target_compile_options(${tgt} PRIVATE -Werror)
    endif()
    if(INOTIA_SANITIZE)
      target_compile_options(${tgt} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
      target_link_options(${tgt} PRIVATE -fsanitize=address,undefined)
    endif()
  endif()
endfunction()

# ---------------------------------------------------------------------------
# Platform layer (SDL2 + GLES1 shim). No OpenGL import library is linked:
# every GL entry point is resolved at runtime via SDL_GL_GetProcAddress.
# ---------------------------------------------------------------------------
add_library(inotia_platform STATIC
  src/platform/platform.c
  src/platform/input.c
  src/platform/vfs.c
  src/platform/log.c
  $<$<BOOL:${ANDROID}>:src/platform/crash.c>
  src/platform/screenshot.c
  src/platform/gles1_compat.c
  src/platform/gles1_texdecode.c
  src/platform/wrapper_kernel.c
  src/platform/core_os.c)
target_include_directories(inotia_platform
  PUBLIC  ${CMAKE_CURRENT_SOURCE_DIR}/src ${CMAKE_CURRENT_SOURCE_DIR}/src/compat_include
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/platform)
target_link_libraries(inotia_platform PUBLIC ${INOTIA_SDL2_LIB})
if(NOT WIN32)
  target_link_libraries(inotia_platform PUBLIC m)
endif()
inotia_target_flags(inotia_platform)

# ---------------------------------------------------------------------------
# CS_* / j* platform layer (src/platform/cs, docs/platform-cs.md).
#   inotia_cs      : self-contained (SDL2, vfs, stb), no game symbols.
#   inotia_cs_game : the Clet lifecycle, event dispatch and C2S_* hub glue;
#                    calls into the decompiled game (prototypes in
#                    src/platform/cs/cs_extern.h), so it is linked only when
#                    INOTIA_HAVE_GAME is on.
# ---------------------------------------------------------------------------
add_library(inotia_cs STATIC
  src/platform/cs/cs_wrapper.c
  src/platform/cs/cs_knl.c
  src/platform/cs/tm.c
  src/platform/cs/cs_fs.c
  src/platform/cs/cs_prop.c
  src/platform/cs/cs_hash.c
  src/platform/cs/cs_grp.c
  src/platform/cs/cs_mda.c
  src/platform/cs/cs_audio.c
  src/platform/cs/cs_asset.c
  src/platform/cs/cs_xml.c
  src/platform/cs/cs_font.c
  src/platform/cs/cs_net.c
  src/platform/cs/cs_hlp.c
  src/platform/cs/cs_uic.c
  src/platform/cs/cs_ui.c
  src/platform/cs/cs_hive.c
  src/platform/cs/cs_gem.c
  src/platform/cs/cs_event.c
  src/platform/cs/cs_kernel.c
  src/platform/cs/stb_impl.c
  third_party/stb/stb_vorbis.c)
set_source_files_properties(third_party/stb/stb_vorbis.c src/platform/cs/stb_impl.c PROPERTIES COMPILE_OPTIONS "$<IF:$<C_COMPILER_ID:MSVC>,/w,-w>")
target_include_directories(inotia_cs PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/platform/cs
  ${CMAKE_CURRENT_SOURCE_DIR}/third_party/stb)
target_link_libraries(inotia_cs PUBLIC inotia_platform)
if(NOT WIN32)
  target_compile_definitions(inotia_cs PRIVATE _DEFAULT_SOURCE _POSIX_C_SOURCE=200809L)
endif()
inotia_target_flags(inotia_cs)

# ---------------------------------------------------------------------------
# Decompiled game code: everything under src/game/ is compiled in.
# ---------------------------------------------------------------------------
file(GLOB_RECURSE INOTIA_GAME_SOURCES CONFIGURE_DEPENDS
  ${CMAKE_CURRENT_SOURCE_DIR}/src/game/*.c
  ${CMAKE_CURRENT_SOURCE_DIR}/src/game/*.cpp)

# The CS layer calls back into the game, so the two static libraries depend on
# each other; CMake repeats them on the link line.
add_library(inotia_game STATIC ${INOTIA_GAME_SOURCES})
target_include_directories(inotia_game PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/third_party ${CMAKE_CURRENT_BINARY_DIR}/generated)
target_link_libraries(inotia_game PUBLIC inotia_cs inotia_platform)
target_link_libraries(inotia_cs PUBLIC inotia_game)
inotia_target_flags(inotia_game)
if(INOTIA_DEV_OPTIONS)
  target_compile_definitions(inotia_game PRIVATE INOTIA_DEV_OPTIONS=1)
endif()

if(ANDROID)
  # libmain.so, started by android/java/com/inotia4/offline/GameActivity.java
  add_library(inotia_android OBJECT src/platform/android/update.c)
  target_include_directories(inotia_android PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  target_link_libraries(inotia_android PRIVATE ${INOTIA_SDL2_LIB})
  inotia_target_flags(inotia_android)
  add_library(main SHARED src/main.c $<TARGET_OBJECTS:inotia_android>)
  target_link_libraries(main PRIVATE inotia_game inotia_cs inotia_platform)
  target_include_directories(main PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/platform/cs
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party)
  target_compile_definitions(main PRIVATE INOTIA_HAVE_GAME=1 "INOTIA_GAME_NAME=\"${GAME_NAME}\"")
  # All of SDL: its Java side finds native functions by name.
  target_link_options(main PRIVATE -Wl,--whole-archive $<TARGET_FILE:SDL2::SDL2-static> -Wl,--no-whole-archive)
  add_dependencies(main SDL2::SDL2-static)
  inotia_target_flags(main)
  include(cmake/inotia_fallback.cmake)
  include(cmake/inotia_core.cmake)
  return()
endif()

add_executable(inotia4 src/main.c)
target_link_libraries(inotia4 PRIVATE inotia_game inotia_cs inotia_platform)
target_include_directories(inotia4 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/platform/cs
  ${CMAKE_CURRENT_SOURCE_DIR}/third_party)
target_compile_definitions(inotia4 PRIVATE INOTIA_HAVE_GAME=1 "INOTIA_GAME_NAME=\"${GAME_NAME}\"")
if(TARGET SDL2::SDL2main)
  target_link_libraries(inotia4 PRIVATE SDL2::SDL2main)
endif()
if(WIN32 AND NOT INOTIA_WIN32_CONSOLE)
  set_target_properties(inotia4 PROPERTIES WIN32_EXECUTABLE ON)
endif()
if(MINGW)
  # Self-contained exe: no libgcc/libstdc++/winpthread DLLs to ship.
  target_link_options(inotia4 PRIVATE -static -static-libgcc -static-libstdc++)
endif()
inotia_target_flags(inotia4)
include(cmake/inotia_fallback.cmake)

# Ship SDL2.dll next to the exe when SDL is dynamic on Windows.
if(WIN32 AND TARGET SDL2::SDL2 AND NOT INOTIA_SDL2_LIB STREQUAL "SDL2::SDL2-static")
  add_custom_command(TARGET inotia4 POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:SDL2::SDL2> $<TARGET_FILE_DIR:inotia4>
    VERBATIM)
endif()

install(TARGETS inotia4 RUNTIME DESTINATION .)

# ---------------------------------------------------------------------------
# Tests (no GL/window needed)
# ---------------------------------------------------------------------------
include(CTest)
if(BUILD_TESTING)
  add_executable(test_texdecode tests/test_texdecode.c src/platform/gles1_texdecode.c)
  target_include_directories(test_texdecode PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  inotia_target_flags(test_texdecode)
  add_test(NAME texdecode COMMAND test_texdecode)

  # game.dat record structs vs. the real data (skipped when no decoded data is given).
  set(INOTIA_TEST_DATA "" CACHE PATH "Decoded asset dir (tools/assetx output) for data tests")
  add_executable(test_tables tests/test_tables.c)
  target_include_directories(test_tables PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  inotia_target_flags(test_tables)
  if(INOTIA_TEST_DATA)
    add_test(NAME tables COMMAND test_tables ${INOTIA_TEST_DATA}/game.dat)
  else()
    add_test(NAME tables COMMAND test_tables)
  endif()
  set_tests_properties(tables PROPERTIES SKIP_RETURN_CODE 77)

  # CS platform layer: input ring, offline Hub/ActiveUser/IAP, helpers.
  # --wrap sends cs_kernel.c's handleCletEventImpl calls to the test's recorder.
  add_executable(test_cs_layer tests/test_cs_layer.c)
  target_include_directories(test_cs_layer PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/platform/cs)
  target_link_libraries(test_cs_layer PRIVATE inotia_cs)
  target_link_options(test_cs_layer PRIVATE -Wl,--wrap=handleCletEventImpl)
  inotia_target_flags(test_cs_layer)
  add_test(NAME cs_layer COMMAND test_cs_layer WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

  # Renderer smoke test (src/game/sgl on the GLES1 shim) and text layout of
  # the UI: need a display (xvfb-run) and the decoded assets; skipped without them.
  foreach(_t sgl_draw ui_text)
    add_executable(test_${_t} tests/test_${_t}.c)
    target_include_directories(test_${_t} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/platform/cs ${CMAKE_CURRENT_SOURCE_DIR}/third_party)
    target_link_libraries(test_${_t} PRIVATE inotia_game)
    if(TARGET SDL2::SDL2main)
      target_link_libraries(test_${_t} PRIVATE SDL2::SDL2main)
    endif()
    if(MINGW)
      target_link_options(test_${_t} PRIVATE -static -static-libgcc -static-libstdc++)
    endif()
    inotia_target_flags(test_${_t})
    if(INOTIA_TEST_DATA)
      add_test(NAME ${_t} COMMAND test_${_t} --data ${INOTIA_TEST_DATA} --frames 3
               --screenshot ${CMAKE_CURRENT_BINARY_DIR}/${_t}.png)
    else()
      add_test(NAME ${_t} COMMAND test_${_t} --data ${CMAKE_CURRENT_BINARY_DIR}/no-data)
    endif()
    set_tests_properties(${_t} PROPERTIES SKIP_RETURN_CODE 77)
  endforeach()

  # Sprites, animations and the title screen (src/game/draw) on the original,
  # wrapped data. Compares sprites with their decoded PNGs when given both.
  set(INOTIA_TEST_RAW_DATA "/tmp/work/assets_raw" CACHE PATH "assetx --raw output for drawing tests")
  add_executable(test_draw tests/test_draw.c)
  target_include_directories(test_draw PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/platform/cs ${CMAKE_CURRENT_SOURCE_DIR}/third_party)
  target_link_libraries(test_draw PRIVATE inotia_game)
  if(TARGET SDL2::SDL2main)
    target_link_libraries(test_draw PRIVATE SDL2::SDL2main)
  endif()
  if(MINGW)
    target_link_options(test_draw PRIVATE -static -static-libgcc -static-libstdc++)
  endif()
  inotia_target_flags(test_draw)
  add_test(NAME draw COMMAND test_draw --data ${INOTIA_TEST_RAW_DATA}
           --save ${CMAKE_CURRENT_BINARY_DIR}/test_draw_save
           --frames 3 --screenshot ${CMAKE_CURRENT_BINARY_DIR}/draw.png)
  add_test(NAME draw_title COMMAND test_draw --data ${INOTIA_TEST_RAW_DATA}
           --save ${CMAKE_CURRENT_BINARY_DIR}/test_draw_title_save
           --frames 30 --screenshot ${CMAKE_CURRENT_BINARY_DIR}/draw_title.png)
  add_test(NAME draw_map COMMAND test_draw --data ${INOTIA_TEST_RAW_DATA}
           --save ${CMAKE_CURRENT_BINARY_DIR}/test_draw_map_save
           --frames 6 --screenshot ${CMAKE_CURRENT_BINARY_DIR}/draw_map.png)
  set_tests_properties(draw draw_title draw_map PROPERTIES SKIP_RETURN_CODE 77)

  # Items (src/game/item) on the original tables, and their descriptions.
  add_executable(test_item tests/test_item.c)
  target_include_directories(test_item PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/platform/cs ${CMAKE_CURRENT_SOURCE_DIR}/third_party)
  target_link_libraries(test_item PRIVATE inotia_game)
  if(TARGET SDL2::SDL2main)
    target_link_libraries(test_item PRIVATE SDL2::SDL2main)
  endif()
  if(MINGW)
    target_link_options(test_item PRIVATE -static -static-libgcc -static-libstdc++)
  endif()
  inotia_target_flags(test_item)
  add_test(NAME item COMMAND test_item --data ${INOTIA_TEST_RAW_DATA}
           --save ${CMAKE_CURRENT_BINARY_DIR}/test_item_save
           --frames 3 --screenshot ${CMAKE_CURRENT_BINARY_DIR}/item.png)
  set_tests_properties(item PROPERTIES SKIP_RETURN_CODE 77)

  # Events, quests, NPC tasks and the tutorial (src/game/event).
  add_executable(test_event tests/test_event.c)
  target_include_directories(test_event PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/platform/cs ${CMAKE_CURRENT_SOURCE_DIR}/third_party)
  target_link_libraries(test_event PRIVATE inotia_game)
  if(TARGET SDL2::SDL2main)
    target_link_libraries(test_event PRIVATE SDL2::SDL2main)
  endif()
  if(MINGW)
    target_link_options(test_event PRIVATE -static -static-libgcc -static-libstdc++)
  endif()
  inotia_target_flags(test_event)
  add_test(NAME event COMMAND test_event --data ${INOTIA_TEST_RAW_DATA}
           --save ${CMAKE_CURRENT_BINARY_DIR}/test_event_save
           --frames 3 --screenshot ${CMAKE_CURRENT_BINARY_DIR}/event.png)
  set_tests_properties(event PROPERTIES SKIP_RETURN_CODE 77)

  # Characters (src/game/char): values, walking, fighting and drawing on a map.
  add_executable(test_char tests/test_char.c)
  target_include_directories(test_char PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/platform/cs ${CMAKE_CURRENT_SOURCE_DIR}/third_party)
  target_link_libraries(test_char PRIVATE inotia_game)
  if(TARGET SDL2::SDL2main)
    target_link_libraries(test_char PRIVATE SDL2::SDL2main)
  endif()
  if(MINGW)
    target_link_options(test_char PRIVATE -static -static-libgcc -static-libstdc++)
  endif()
  inotia_target_flags(test_char)
  add_test(NAME char COMMAND test_char --data ${INOTIA_TEST_RAW_DATA}
           --save ${CMAKE_CURRENT_BINARY_DIR}/test_char_save
           --frames 60 --screenshot ${CMAKE_CURRENT_BINARY_DIR}/char.png)
  set_tests_properties(char PROPERTIES SKIP_RETURN_CODE 77)
  add_executable(test_hud tests/test_hud.c)
  target_include_directories(test_hud PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/platform/cs ${CMAKE_CURRENT_SOURCE_DIR}/third_party)
  target_link_libraries(test_hud PRIVATE inotia_game)
  if(TARGET SDL2::SDL2main)
    target_link_libraries(test_hud PRIVATE SDL2::SDL2main)
  endif()
  if(MINGW)
    target_link_options(test_hud PRIVATE -static -static-libgcc -static-libstdc++)
  endif()
  inotia_target_flags(test_hud)
  add_test(NAME hud COMMAND test_hud --data ${INOTIA_TEST_RAW_DATA}
           --save ${CMAKE_CURRENT_BINARY_DIR}/test_hud_save
           --frames 3 --screenshot ${CMAKE_CURRENT_BINARY_DIR}/hud.png)
  set_tests_properties(hud PROPERTIES SKIP_RETURN_CODE 77)

  # The achievements (src/game/sys/achievements.c), their screen and the notice in play.
  add_executable(test_achievements tests/test_achievements.c)
  target_include_directories(test_achievements PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/platform/cs ${CMAKE_CURRENT_SOURCE_DIR}/third_party)
  target_link_libraries(test_achievements PRIVATE inotia_game)
  if(TARGET SDL2::SDL2main)
    target_link_libraries(test_achievements PRIVATE SDL2::SDL2main)
  endif()
  if(MINGW)
    target_link_options(test_achievements PRIVATE -static -static-libgcc -static-libstdc++)
  endif()
  inotia_target_flags(test_achievements)
  add_test(NAME achievements COMMAND test_achievements --data ${INOTIA_TEST_RAW_DATA}
           --save ${CMAKE_CURRENT_BINARY_DIR}/test_achievements_save
           --frames 3 --screenshot ${CMAKE_CURRENT_BINARY_DIR}/achievements.png)
  set_tests_properties(achievements PROPERTIES SKIP_RETURN_CODE 77)

  # Monsters (src/game/monster): appearing, all of their skills, every boss.
  add_executable(test_monster tests/test_monster.c)
  target_include_directories(test_monster PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/platform/cs ${CMAKE_CURRENT_SOURCE_DIR}/third_party)
  target_link_libraries(test_monster PRIVATE inotia_game)
  if(TARGET SDL2::SDL2main)
    target_link_libraries(test_monster PRIVATE SDL2::SDL2main)
  endif()
  if(MINGW)
    target_link_options(test_monster PRIVATE -static -static-libgcc -static-libstdc++)
  endif()
  inotia_target_flags(test_monster)
  add_test(NAME monster COMMAND test_monster --data ${INOTIA_TEST_RAW_DATA}
           --save ${CMAKE_CURRENT_BINARY_DIR}/test_monster_save
           --frames 60 --screenshot ${CMAKE_CURRENT_BINARY_DIR}/monster.png)
  set_tests_properties(monster PROPERTIES SKIP_RETURN_CODE 77)

  # The world map (src/game/worldmap): its table and the screen.
  add_executable(test_worldmap tests/test_worldmap.c)
  target_include_directories(test_worldmap PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/platform/cs ${CMAKE_CURRENT_SOURCE_DIR}/third_party)
  target_link_libraries(test_worldmap PRIVATE inotia_game)
  if(TARGET SDL2::SDL2main)
    target_link_libraries(test_worldmap PRIVATE SDL2::SDL2main)
  endif()
  if(MINGW)
    target_link_options(test_worldmap PRIVATE -static -static-libgcc -static-libstdc++)
  endif()
  inotia_target_flags(test_worldmap)
  add_test(NAME worldmap COMMAND test_worldmap --data ${INOTIA_TEST_RAW_DATA}
           --save ${CMAKE_CURRENT_BINARY_DIR}/test_worldmap_save
           --frames 2)
  set_tests_properties(worldmap PROPERTIES SKIP_RETURN_CODE 77
                       ENVIRONMENT "INOTIA_TEST_WORLDMAP_PNG=${CMAKE_CURRENT_BINARY_DIR}/worldmap.png")

  add_executable(test_shop tests/test_shop.c)
  target_include_directories(test_shop PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/platform/cs ${CMAKE_CURRENT_SOURCE_DIR}/third_party)
  target_link_libraries(test_shop PRIVATE inotia_game)
  if(TARGET SDL2::SDL2main)
    target_link_libraries(test_shop PRIVATE SDL2::SDL2main)
  endif()
  if(MINGW)
    target_link_options(test_shop PRIVATE -static -static-libgcc -static-libstdc++)
  endif()
  inotia_target_flags(test_shop)
  foreach(part store goods fairy materials portal storyway mercenary mix service help wipeout select trial enhance) # each in a new game
    add_test(NAME shop_${part} COMMAND test_shop --data ${INOTIA_TEST_RAW_DATA}
             --save ${CMAKE_CURRENT_BINARY_DIR}/test_shop_save_${part}
             --frames 1 --screenshot ${CMAKE_CURRENT_BINARY_DIR}/shop_${part}.png)
    set_tests_properties(shop_${part} PROPERTIES SKIP_RETURN_CODE 77 ENVIRONMENT "INOTIA_TEST_SHOP=${part}")
  endforeach()

  add_executable(test_story tests/test_story.c)
  target_include_directories(test_story PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/platform/cs ${CMAKE_CURRENT_SOURCE_DIR}/third_party)
  target_link_libraries(test_story PRIVATE inotia_game)
  if(TARGET SDL2::SDL2main)
    target_link_libraries(test_story PRIVATE SDL2::SDL2main)
  endif()
  if(MINGW)
    target_link_options(test_story PRIVATE -static -static-libgcc -static-libstdc++)
  endif()
  inotia_target_flags(test_story)
  foreach(name MAP_DrawBase MAP_DrawLayer MAP_DrawTopLayer EFFECTSYSTEM_DrawGround EFFECTSYSTEM_DrawTop WEATHERSYSTEM_Draw
               ACTTRANSSYSTEM_Draw INSTANTMSGSYSTEM_Draw EVTSYSTEMPorting_Draw UIPlay_Draw UIPlayPorting_Draw
               UIPopupMsg_Draw SGL_FrameBufferToScreen SGL_grpFillRect SAVE_Save CS_knlExit
               GAMESTATE_SetState gles1_glDrawArrays CS_knlCurrentTime GRP_FillRect)
    target_link_options(test_story PRIVATE -Wl,--wrap=${name}) # see test_story.c
  endforeach()
  foreach(part events1 main quests)
    add_test(NAME story_${part} COMMAND test_story --data ${INOTIA_TEST_RAW_DATA}
             --save ${CMAKE_CURRENT_BINARY_DIR}/test_story_save_${part} --frames 1)
    set_tests_properties(story_${part} PROPERTIES SKIP_RETURN_CODE 77 ENVIRONMENT "INOTIA_TEST_STORY=${part}")
  endforeach()
  add_test(NAME story_scroll COMMAND test_story --data ${INOTIA_TEST_RAW_DATA}
           --save ${CMAKE_CURRENT_BINARY_DIR}/test_story_save_scroll --frames 1)
  set_tests_properties(story_scroll PROPERTIES SKIP_RETURN_CODE 77
                       ENVIRONMENT "INOTIA_TEST_STORY=main;INOTIA_TEST_STORY_SCROLL=1")
  set_tests_properties(draw_map PROPERTIES ENVIRONMENT "INOTIA_TEST_SCENE=map20")
  set_tests_properties(draw_title PROPERTIES ENVIRONMENT "INOTIA_TEST_SCENE=title")
  if(INOTIA_TEST_DATA)
    set_tests_properties(draw PROPERTIES ENVIRONMENT "INOTIA_TEST_SPLIT=${INOTIA_TEST_DATA}/split")
  endif()
endif()

# ---------------------------------------------------------------------------
# Core file/resource/data layer (src/game/core): LZMA SDK, fallbacks for
# symbols other modules will own, core tests.
# ---------------------------------------------------------------------------
include(cmake/inotia_core.cmake)

# ---------------------------------------------------------------------------
# Asset extraction/conversion tools (developed separately).
# ---------------------------------------------------------------------------
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/tools/assetx/CMakeLists.txt)
  add_subdirectory(tools/assetx)
endif()

message(STATUS "inotia: game sources: ${INOTIA_GAME_SOURCES}")
message(STATUS "inotia: sanitizers=${INOTIA_SANITIZE} sdl=${INOTIA_SDL2_LIB}")
