# No assertions yet: DebugPrintHandler prints every parser callback, so the
# output is checked by eye and CTest only fails a test on a non-zero exit
# code or a crash.

# Builds every test in this folder; the file-system build preset in
# CMakePresets.json targets it, so adding a test here needs no preset edit.
add_custom_target(patronus_file_system_tests)

# patronus_add_file_system_test(<name> <source> <library>...)
# One executable per test, registered with CTest under the file_system
# label (what the file-system test preset filters on) and added to
# patronus_file_system_tests.
#
# TIMEOUT: a failed assert or heap check in a Debug build opens a modal CRT
# dialog that waits for a click, and CTest's default timeout is effectively
# infinite, so without one the whole run hangs. These tests finish in well
# under a second.
function(patronus_add_file_system_test name source)
  add_executable(${name} ${source})
  target_link_libraries(${name} PRIVATE ${ARGN} patronus_warnings)
  add_test(NAME ${name} COMMAND ${name})
  set_tests_properties(${name} PROPERTIES LABELS file_system TIMEOUT 10)
  add_dependencies(patronus_file_system_tests ${name})
endfunction()

patronus_add_file_system_test(PatronusParseJsonBasicStringTest
  ParseJsonBasicStringTest.cpp patronus_json)

patronus_add_file_system_test(PatronusParseGltf2StringTest
  ParseGltf2StringTest.cpp patronus_json)

patronus_add_file_system_test(PatronusParseGltf2FileTest
  ParseGltf2FileTest.cpp patronus_json patronus_file_system)

# Absolute path to this source folder, so the test finds Triangle.gltf
# whatever its working directory is: CTest starts it in
# build/tests/file_system/, the Visual Studio debugger in the project dir.
# The source copy rather than one deployed next to the exe, so the test
# reads the file under version control.
target_compile_definitions(PatronusParseGltf2FileTest PRIVATE
  PATRONUS_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
)
