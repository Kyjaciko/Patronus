# Builds every test under this folder; the file-parsers build preset in
# CMakePresets.json targets it, so adding a test here needs no preset edit.
add_custom_target(patronus_file_parser_tests)

# patronus_add_file_parser_test(<name> <source> <library>...)
# One executable per test, registered with CTest under the file_parsers
# label (what the file-parsers test preset filters on) and added to
# patronus_file_parser_tests.
#
# PATRONUS_TEST_DATA_DIR: absolute path to test_files/ next to this file, so
# a test finds its input whatever its working directory is: CTest starts it
# in its build/tests/... folder, the Visual Studio debugger in the project
# dir. The source copy rather than one deployed next to the exe, so the test
# reads the file under version control. CMAKE_CURRENT_FUNCTION_LIST_DIR is
# this folder even when the call comes from JSON/ or glTF/.
#
# TIMEOUT: a failed assert or heap check in a Debug build opens a modal CRT
# dialog that waits for a click, and CTest's default timeout is effectively
# infinite, so without one the whole run hangs. These tests finish in well
# under a second.
function(patronus_add_file_parser_test name source)
  add_executable(${name} ${source})
  target_link_libraries(${name} PRIVATE ${ARGN} patronus_warnings)
  target_compile_definitions(${name} PRIVATE
    PATRONUS_TEST_DATA_DIR="${CMAKE_CURRENT_FUNCTION_LIST_DIR}/test_files"
  )
  add_test(NAME ${name} COMMAND ${name})
  set_tests_properties(${name} PROPERTIES LABELS file_parsers TIMEOUT 10)
  add_dependencies(patronus_file_parser_tests ${name})
endfunction()

add_subdirectory(JSON)
add_subdirectory(glTF)
