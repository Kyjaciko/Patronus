#include "platform/file_system/FileSystem.h"
#include "platform/file_system/ErrorCodes.h"
#include "core/Utils.h"

#include <filesystem>
#include <fstream>
#include <system_error>

namespace patronus
{

  ReadFileResult ReadFile(StringView path) noexcept
  {
    ReadFileResult result;

    std::error_code std_error_code;
    const std::filesystem::path fs_path(path);
    const std::uintmax_t size = std::filesystem::file_size(fs_path, std_error_code);

    // Catch errors that occur in filesystem.
    result.error = ConvertIoErrorCode(std_error_code);
    if (Failed(result.error))
      return result;

    // Check if a narrowing can be done without losing data.
    //
    // On x86 usize and uintmax_t will no longer be the same size (64-bits),
    // instead usize will be 32-bits and uintmax_t will be 64-bits.
    const auto buffer_size = utils::TryNarrow<usize>(size);
    if (!buffer_size)
    {
      result.error = IoError::kFileTooLarge;
      return result;
    }
    else if (!*buffer_size)
    {
      result.error = IoError::kEmptyFile;
      return result;
    }

    std::ifstream file(fs_path, std::ios::binary);
    if (!file || !file.is_open())
    {
      result.error = IoError::kReadFailed;
      return result;
    }

    result.buffer = FileBuffer::Allocate(*buffer_size, BufferFlag::kRaw); 
    if (!result.buffer.IsValid())
    {
      result.error = IoError::kOutOfMemory;
      return result;
    }

    if (!file.read(result.buffer.WritableData(), static_cast<std::streamsize>(size)))
    {
      result.buffer = {};                   // If read fails delete invalid data.
      result.error  = IoError::kReadFailed;
    }

    return result;
  }

} // namespace patronus