# inotia_fallback.cmake - stand-ins for game symbols nobody has decompiled yet.
#
# Every *fallback*.c file under src/ defines such symbols, each inside
# "#ifndef INOTIA_HAVE_<name>". A stand-in is compiled out when another source
# under src/ really defines the symbol. When several fallback files have the
# same symbol, the first file in INOTIA_FALLBACK_SOURCES provides it, so exactly
# one definition is always left.
#
# A "definition" is a line starting in column 0 that names the symbol before its
# first "(", is not extern/static/typedef/preprocessor and does not end in ");".

file(GLOB_RECURSE INOTIA_FALLBACK_SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/*fallback*.c)
list(SORT INOTIA_FALLBACK_SOURCES)

file(GLOB_RECURSE _sources CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/*.c ${CMAKE_SOURCE_DIR}/src/*.cpp)
list(FILTER _sources EXCLUDE REGEX "fallback[^/]*\\.(c|cpp)$")
set(_text "")
foreach(_src IN LISTS _sources)
  file(STRINGS ${_src} _lines REGEX "^[A-Za-z_]")
  foreach(_line IN LISTS _lines)
    if(_line MATCHES "^(extern|static|typedef|#)")
      continue()
    endif()
    # "void (*NAME)(void);" defines a function pointer, "void NAME(void);" is a prototype
    if(_line MATCHES "^[^(]*\\(\\*[A-Za-z0-9_]+\\)")
      set(_decl "${CMAKE_MATCH_0};")
    elseif(_line MATCHES "\\)[ \t]*;[ \t]*$")
      continue()
    else()
      string(REGEX REPLACE "\\(.*" "(" _decl "${_line}")
    endif()
    string(APPEND _text " ${_decl}\n")
  endforeach()
endforeach()

set(_n_standins 0)
set(_provided "")
foreach(_file IN LISTS INOTIA_FALLBACK_SOURCES)
  file(STRINGS ${_file} _guards REGEX "^#ifndef INOTIA_HAVE_")
  set(_defs "")
  foreach(_guard IN LISTS _guards)
    string(REGEX REPLACE "^#ifndef INOTIA_HAVE_([A-Za-z0-9_]+).*" "\\1" _sym "${_guard}")
    if(_sym IN_LIST _provided OR _text MATCHES "[ *&(]${_sym}[ \t)]*[(\\[=;,]")
      list(APPEND _defs INOTIA_HAVE_${_sym}=1)
    else()
      list(APPEND _provided ${_sym})
      math(EXPR _n_standins "${_n_standins} + 1")
    endif()
  endforeach()
  set_source_files_properties(${_file} PROPERTIES COMPILE_DEFINITIONS "${_defs}")
endforeach()
message(STATUS "inotia: ${_n_standins} stand-ins left for symbols not decompiled yet")
target_sources(inotia_game PRIVATE ${CMAKE_SOURCE_DIR}/src/platform/cs/cs_fallback.c)
