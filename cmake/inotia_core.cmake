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
# Core tests.
# ---------------------------------------------------------------------------
if(BUILD_TESTING)
  foreach(_t core_data core_save core_cpp ui menu event)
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
    add_test(NAME ${_t} COMMAND test_${_t} ${INOTIA_TEST_RAW_DATA})
    # Exit code 77 = the decoded test assets are not present.
    set_tests_properties(${_t} PROPERTIES SKIP_RETURN_CODE 77)
  endforeach()
endif()
