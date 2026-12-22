# inotia_core.cmake - build glue for src/game/core (included by the top-level
# CMakeLists.txt after the inotia4 target exists).

# ---------------------------------------------------------------------------
# LZMA SDK decoder, shared by the game (LZMA_*) and tools/assetx.
# ---------------------------------------------------------------------------
add_library(inotia_lzma STATIC ${CMAKE_SOURCE_DIR}/third_party/lzma/LzmaDec.c)
target_include_directories(inotia_lzma PUBLIC ${CMAKE_SOURCE_DIR}/third_party/lzma)

# Rijndael (AES) and MD5 reference implementations the original embedded.
add_library(inotia_crypto_ref STATIC
  ${CMAKE_SOURCE_DIR}/third_party/rijndael/rijndael.c
  ${CMAKE_SOURCE_DIR}/third_party/md5/md5.c)
target_include_directories(inotia_crypto_ref PUBLIC
  ${CMAKE_SOURCE_DIR}/third_party/rijndael ${CMAKE_SOURCE_DIR}/third_party/md5)

target_link_libraries(inotia_game PUBLIC inotia_lzma inotia_crypto_ref)

# ---------------------------------------------------------------------------
# Fallbacks. src/game/core/core_fallback.c defines every foreign symbol the
# core uses (core_extern.h), each inside "#ifndef INOTIA_HAVE_<name>". A
# fallback is compiled out as soon as another .c/.cpp under src/ defines the
# symbol, so lanes can land in any order without duplicate definitions.
# A "definition" is a non-indented, non-extern, non-static line naming the
# symbol that is not a prototype (does not end in ");").
# ---------------------------------------------------------------------------
set(INOTIA_FALLBACK_SOURCE ${CMAKE_SOURCE_DIR}/src/game/core/core_fallback.c)

function(inotia_fallback_definitions out_var fallback exclude)
  file(STRINGS ${fallback} _guards REGEX "^#ifndef INOTIA_HAVE_")
  file(GLOB_RECURSE _sources CONFIGURE_DEPENDS
    ${CMAKE_SOURCE_DIR}/src/*.c ${CMAKE_SOURCE_DIR}/src/*.cpp)
  list(FILTER _sources EXCLUDE REGEX "${exclude}")
  set(_text "")
  foreach(_src IN LISTS _sources)
    file(STRINGS ${_src} _lines REGEX "^[A-Za-z_]")
    foreach(_line IN LISTS _lines)
      if(_line MATCHES "^(extern|static|typedef|#)" OR _line MATCHES "\\)[ \t]*;[ \t]*$")
        continue()
      endif()
      string(REGEX REPLACE "\\(.*" "(" _decl "${_line}")
      string(APPEND _text " ${_decl}\n")
    endforeach()
  endforeach()
  set(_defs "")
  foreach(_guard IN LISTS _guards)
    string(REGEX REPLACE "^#ifndef INOTIA_HAVE_([A-Za-z0-9_]+).*" "\\1" _sym "${_guard}")
    if(_text MATCHES "[ *&(]${_sym}[ \t)]*[(\\[=;,]")
      list(APPEND _defs INOTIA_HAVE_${_sym}=1)
    endif()
  endforeach()
  set(${out_var} ${_defs} PARENT_SCOPE)
endfunction()

inotia_fallback_definitions(INOTIA_FALLBACK_DEFS ${INOTIA_FALLBACK_SOURCE} "fallback[^/]*\\.(c|cpp)$")
list(LENGTH INOTIA_FALLBACK_DEFS _n_defined)
message(STATUS "inotia: ${_n_defined} core fallbacks replaced by real definitions")
set_source_files_properties(${INOTIA_FALLBACK_SOURCE} PROPERTIES
  COMPILE_DEFINITIONS "${INOTIA_FALLBACK_DEFS}")

# The renderer's stand-ins come last: another module's fallback counts too.
set(INOTIA_SGL_FALLBACK_SOURCE ${CMAKE_SOURCE_DIR}/src/game/sgl/sgl_extern_fallback.c)
inotia_fallback_definitions(INOTIA_SGL_FALLBACK_DEFS ${INOTIA_SGL_FALLBACK_SOURCE} "sgl_extern_fallback\\.c$")
set_source_files_properties(${INOTIA_SGL_FALLBACK_SOURCE} PROPERTIES
  COMPILE_DEFINITIONS "${INOTIA_SGL_FALLBACK_DEFS}")

# src/game/draw/draw_fallback.c, by the same rule. A symbol must have its
# stand-in in only one of these files.
set(INOTIA_DRAW_FALLBACK_SOURCE ${CMAKE_SOURCE_DIR}/src/game/draw/draw_fallback.c)
inotia_fallback_definitions(INOTIA_DRAW_FALLBACK_DEFS ${INOTIA_DRAW_FALLBACK_SOURCE} "draw_fallback\\.c$")
set_source_files_properties(${INOTIA_DRAW_FALLBACK_SOURCE} PROPERTIES
  COMPILE_DEFINITIONS "${INOTIA_DRAW_FALLBACK_DEFS}")
# src/game/state/state_fallback.c, by the same rule. A symbol must have its
# stand-in in only one of these files.
set(INOTIA_STATE_FALLBACK_SOURCE ${CMAKE_SOURCE_DIR}/src/game/state/state_fallback.c)
inotia_fallback_definitions(INOTIA_STATE_FALLBACK_DEFS ${INOTIA_STATE_FALLBACK_SOURCE} "state_fallback\\.c$")
set_source_files_properties(${INOTIA_STATE_FALLBACK_SOURCE} PROPERTIES
  COMPILE_DEFINITIONS "${INOTIA_STATE_FALLBACK_DEFS}")

# ---------------------------------------------------------------------------
# Core tests.
# ---------------------------------------------------------------------------
if(BUILD_TESTING)
  foreach(_t core_data core_save core_cpp)
    if(EXISTS ${CMAKE_SOURCE_DIR}/tests/test_${_t}.cpp)
      add_executable(test_${_t} ${CMAKE_SOURCE_DIR}/tests/test_${_t}.cpp)
    else()
      add_executable(test_${_t} ${CMAKE_SOURCE_DIR}/tests/test_${_t}.c)
    endif()
    target_link_libraries(test_${_t} PRIVATE inotia_game)
    target_include_directories(test_${_t} PRIVATE ${CMAKE_SOURCE_DIR}/src/platform/cs)
    if(MINGW)
      target_link_options(test_${_t} PRIVATE -static -static-libgcc -static-libstdc++)
    endif()
    inotia_target_flags(test_${_t})
    add_test(NAME ${_t} COMMAND test_${_t})
    # Exit code 77 = the decoded test assets are not present.
    set_tests_properties(${_t} PROPERTIES SKIP_RETURN_CODE 77)
  endforeach()
endif()
