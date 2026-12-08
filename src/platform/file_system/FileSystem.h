#pragma once

#include "core/Types/Types.h"

namespace patronus
{

  enum class IoError : uint32
  {
    kUnknownError    = 0u,

    // Successful codes.
    kNone            = 200u,

    // Access fault codes.
    kNoPermission    = 403u,
    kNotFound        = 404u,
    kIsDirectory     = 409u,
    kNoDirectory     = 410u,
    kFileNameTooLong = 411u,
    kFileTooLarge    = 412u,
    kEmptyFile       = 413u,

    // System fault codes.
    kReadFailed      = 500u,
    kOutOfMemory     = 507u
  };

  inline bool Failed(IoError error) noexcept 
  { 
    return (static_cast<uint32>(error) - 200u) > (300u - 200u); 
  }

  enum BufferFlag : uint8
  {
    kRaw            = 1u << 0u,
    kNullTerminated = 1u << 1u
  };

  class FileBuffer
  {
  public:
    static FileBuffer Allocate(usize data_size, BufferFlag flags);

    FileBuffer() = default;
    FileBuffer(FileBuffer&& other) noexcept;
    FileBuffer& operator=(FileBuffer&& other) noexcept;
    FileBuffer(const FileBuffer& other) = delete;
    FileBuffer& operator=(const FileBuffer& other) = delete;
    ~FileBuffer();

    StringView Text() const noexcept    { return { data_, size_ }; }
    char*      WritableData() noexcept  { return data_;  }
    usize      Size() const noexcept    { return size_; }            // If the buffer is null terminated, the null terminator is NOT included in the size.
    bool       IsValid() const noexcept { return data_ != nullptr; }

  private:
    char* data_{};
    usize size_{};

    FileBuffer(char* data, usize size);
  };

  struct ReadFileResult
  {
    FileBuffer buffer{};
    IoError    error{IoError::kNone};
  };

  [[nodiscard("File has been parsed, output is not read")]] 
  ReadFileResult ReadFile(StringView path) noexcept;

} // namespace patronus