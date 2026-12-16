#pragma once

#include <cstdio>

#include "core/Types/Types.h"
#include "core/file_parsers/JSON/JsonParser.h"

using namespace patronus;

class DebugPrintHandler
{
public:
  bool OnObjectBegin()        { Print("{"); ++depth_;   return true; }
  bool OnObjectEnd()          { --depth_; Print("}");   return true; }
  bool OnArrayBegin()         { Print("["); ++depth_;   return true; }
  bool OnArrayEnd()           { --depth_; Print("]");   return true; }
  bool OnKey(StringView key)  { PrintText("key", key);  return true; }
  bool OnString(StringView s) { PrintText("string", s); return true; }
  bool OnInteger(int64 value) { Indent(); std::printf("integer %lld\n", static_cast<long long>(value)); return true; }
  bool OnNumber(double value) { Indent(); std::printf("number %g\n", value);                            return true; }
  bool OnBool(bool value)     { Indent(); std::printf("bool %s\n", value ? "true" : "false");           return true; }
  bool OnNull()               { Indent(); std::printf("null\n");                                        return true; }

private:
  int depth_{};

  void Indent() const 
  { 
    for (int i = 0; i < depth_; ++i) 
      std::printf("  "); 
  }

  void Print(const char* text) const 
  { 
    Indent(); 
    std::printf("%s\n", text); 
  }

  void PrintText(const char* label, StringView text) const
  {
    Indent();
    std::printf("%s \"%.*s\"\n", label, static_cast<int>(text.size()), text.data());
  }
};