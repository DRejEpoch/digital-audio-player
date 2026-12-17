cmake_minimum_required(VERSION 3.16)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(dap)

# Every build also writes build/clangd/compile_commands.json: a clang-compatible copy of
# ESP-IDF's compile database, used by clangd (editor symbol navigation, via /.clangd) and
# clang-tidy (tools/lint.sh). See tools/clang_compile_db.py for why a copy is needed.
idf_build_get_property(python PYTHON)
add_custom_target(clang_compile_db ALL
    COMMAND ${python} ${CMAKE_SOURCE_DIR}/../tools/clang_compile_db.py
            ${CMAKE_BINARY_DIR} ${CMAKE_BINARY_DIR}/clangd
    COMMENT "Generating clang compile database"
    VERBATIM)
