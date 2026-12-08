#include "DebugPrintHandler.h"
#include "platform/file_system/FileSystem.h"

int main()
{
  DebugPrintHandler printer;
  patronus::ReadFileResult file_result = patronus::ReadFile(PATRONUS_TEST_DATA_DIR "/Triangle.gltf"); // Source: https://github.com/KhronosGroup/glTF-Sample-Assets/blob/main/Models/Triangle/glTF-Embedded/Triangle.gltf
  patronus::file_parser::JsonParseResult parse_result = patronus::file_parser::ParseJson(std::span<char>(file_result.buffer.WritableData(), file_result.buffer.WritableData() + file_result.buffer.Size()), printer);

  return 0;
}