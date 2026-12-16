# No assertions yet: DebugPrintHandler prints every parser callback, so the
# output is checked by eye and CTest only fails these tests on a non-zero
# exit code or a crash.

patronus_add_file_parser_test(PatronusParseJsonBasicStringTest
  ParseJsonBasicStringTest.cpp patronus_json)

patronus_add_file_parser_test(PatronusParseGltf2StringTest
  ParseGltf2StringTest.cpp patronus_json)

patronus_add_file_parser_test(PatronusParseGltf2FileTest
  ParseGltf2FileTest.cpp patronus_json patronus_file_system)
