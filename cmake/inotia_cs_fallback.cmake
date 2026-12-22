# inotia_cs_fallback.cmake - build glue for src/platform/cs/cs_fallback.c
# (included by the top-level CMakeLists.txt after the inotia4 target exists).
#
# cs_fallback.c defines every foreign symbol the CS layer uses (cs_extern.h),
# each inside "#ifndef INOTIA_HAVE_<name>". A fallback is compiled out as soon
# as another .c/.cpp under src/ defines the symbol, so modules can land in any
# order without duplicate definitions. Files named *fallback*.c are not counted
# as definitions (they are stand-ins themselves). A "definition" is a
# non-indented line naming the symbol that is not extern/static/typedef/a
# preprocessor line and not a prototype (does not end in ");"), and the name
# must be the declarator (before the line's first "(").

set(INOTIA_CS_FALLBACK_SOURCE ${CMAKE_SOURCE_DIR}/src/platform/cs/cs_fallback.c)

function(inotia_cs_fallback_definitions out_var)
  file(STRINGS ${INOTIA_CS_FALLBACK_SOURCE} _guards REGEX "^#ifndef INOTIA_HAVE_")
  file(GLOB_RECURSE _sources CONFIGURE_DEPENDS
    ${CMAKE_SOURCE_DIR}/src/*.c ${CMAKE_SOURCE_DIR}/src/*.cpp)
  list(FILTER _sources EXCLUDE REGEX "fallback[^/]*\\.(c|cpp)$")
  set(_text "")
  foreach(_src IN LISTS _sources)
    file(STRINGS ${_src} _lines REGEX "^[A-Za-z_]")
    foreach(_line IN LISTS _lines)
      if(_line MATCHES "^(extern|static|typedef|#)" OR _line MATCHES "\\)[ \t]*;[ \t]*$")
        continue()
      endif()
      # Only the declarator counts: cut the line at its first "(" so a call in
      # a one-line function body is not taken for a definition.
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

inotia_cs_fallback_definitions(INOTIA_CS_FALLBACK_DEFS)
list(LENGTH INOTIA_CS_FALLBACK_DEFS _n_cs_defined)
message(STATUS "inotia: ${_n_cs_defined} CS-layer fallbacks replaced by real definitions")
target_sources(inotia_game PRIVATE ${INOTIA_CS_FALLBACK_SOURCE})
set_source_files_properties(${INOTIA_CS_FALLBACK_SOURCE} PROPERTIES
  COMPILE_DEFINITIONS "${INOTIA_CS_FALLBACK_DEFS}")
