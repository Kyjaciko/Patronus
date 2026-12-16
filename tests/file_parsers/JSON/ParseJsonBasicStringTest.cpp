#include "DebugPrintHandler.h"

int main()
{
  // Two objects in the JSON:
  // - The first one is an easy example with 'normal' whitespacing
  // - The second one is an example with 'anormal' whitespacing
  patronus::String basic_json = R"(
  {
    "a": 
    {
      "b": [ { "x": 1 } ]
    },
    "c": 2.0
  }
  )";

  patronus::String white_space_json = R"(
  {
    

       "name"      :                                 "@JSON Reader\u0040",
                 "age"         
                                 : 
    
    
    
    null,


    "is_finished":false,"version": ["1", 265E+10,                "101"]               
    
               ,
    "cpp_version"  : 
    
    
                        20
  }
  )";

  DebugPrintHandler printer;
  patronus::file_parser::JsonParseResult result_basic       = patronus::file_parser::ParseJson(std::span<char>(basic_json),       printer);
  patronus::file_parser::JsonParseResult result_white_space = patronus::file_parser::ParseJson(std::span<char>(white_space_json), printer);

  return 0;
}