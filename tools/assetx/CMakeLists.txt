cmake_minimum_required(VERSION 3.10)

# assetx -- asset extractor for the Inotia 4 PC port.
# Builds standalone (cmake -S tools/assetx -B build) or via add_subdirectory().
project(assetx C)

if(NOT CMAKE_C_STANDARD)
  set(CMAKE_C_STANDARD 99)
endif()
set(CMAKE_C_STANDARD_REQUIRED ON)

add_library(assetx_lzma STATIC third_party/lzma/LzmaDec.c)
target_include_directories(assetx_lzma PUBLIC third_party/lzma)

add_library(assetx_miniz STATIC third_party/miniz/miniz.c)
target_include_directories(assetx_miniz PUBLIC third_party/miniz)
# 64-bit file offsets for >2GB archives are not needed; keep miniz lean.
target_compile_definitions(assetx_miniz PUBLIC MINIZ_NO_TIME)
if(MSVC)
  target_compile_definitions(assetx_miniz PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

add_executable(assetx
  src/main.c
  src/container.c
  src/pack.c
  src/tables.c
  src/util.c)
target_link_libraries(assetx PRIVATE assetx_lzma assetx_miniz)
if(MSVC)
  target_compile_definitions(assetx PRIVATE _CRT_SECURE_NO_WARNINGS)
  target_compile_options(assetx PRIVATE /W3)
else()
  target_compile_options(assetx PRIVATE -Wall -Wextra)
endif()
