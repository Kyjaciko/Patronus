# Sources sit in one subfolder per glTF spec version; the path is quoted
# because of the space in "glTF 2.0".

patronus_add_file_parser_test(PatronusParseScenesAndNodesTest
  "glTF 2.0/ParseScenesAndNodesTest.cpp" patronus_gltf patronus_json)
