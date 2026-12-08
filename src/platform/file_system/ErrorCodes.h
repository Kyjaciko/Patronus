#pragma once

#include <system_error>

#include "platform/file_system/FileSystem.h"

namespace patronus
{

  [[nodiscard("Ignoring the IO error code conversion is incorrect")]] 
  inline IoError ConvertIoErrorCode(const std::error_code& std_error_code) noexcept
  {
    if (!std_error_code)
      return IoError::kNone;

    // Translate the plaform specific std::error_code to a portable std::error_condition.
    const std::error_condition condition = std_error_code.default_error_condition();
    if (condition.category() != std::generic_category()) // Error codes that have no portable equivalent are reported as unknown.
      return IoError::kUnknownError;

    switch(static_cast<std::errc>(condition.value()))
    {

      ///////////////////////
      // Successful codes. //
      /////////////////////// 

      

      /////////////////////////
      // Access fault codes. //
      /////////////////////////

    case std::errc::permission_denied:
      return IoError::kNoPermission;

    case std::errc::no_such_file_or_directory:
      return IoError::kNotFound;

    case std::errc::is_a_directory:
      return IoError::kIsDirectory;

    case std::errc::not_a_directory:
      return IoError::kNoDirectory;

    case std::errc::filename_too_long:
      return IoError::kFileNameTooLong;

      /////////////////////////
      // System fault codes. //
      /////////////////////////

    case std::errc::io_error:
      return IoError::kReadFailed;

    case std::errc::not_enough_memory:
      return IoError::kOutOfMemory;

    default:
      return IoError::kUnknownError;
    }
  }

} // namespace patronus