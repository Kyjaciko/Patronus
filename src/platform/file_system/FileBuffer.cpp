#include "platform/file_system/FileSystem.h"

namespace patronus
{

  FileBuffer FileBuffer::Allocate(usize data_size, BufferFlag flag = BufferFlag::kRaw)
  {
    // If the buffer is meant for text, the buffer needs to account for the null terminator.
    const usize null_terminator_size = static_cast<usize>((flag & BufferFlag::kNullTerminated) == BufferFlag::kNullTerminated);
    const usize buffer_size          = data_size + null_terminator_size;

    char* const data = new (std::nothrow) char[buffer_size];
    if (!data)
      return {};
    
    if (buffer_size) data[buffer_size - 1u] = '\0';
    return FileBuffer{data, data_size};
  }

  FileBuffer::FileBuffer(FileBuffer&& other) noexcept
    : data_(other.data_)
    , size_(other.size_)
  {
    other.data_ = nullptr;
    other.size_ = 0u;
  }

  FileBuffer& FileBuffer::operator=(FileBuffer&& other) noexcept
  {
    if (this == &other)
      return *this;

    delete[] data_;

    data_ = other.data_;
    size_ = other.size_;

    other.data_ = nullptr;
    other.size_ = 0u;

    return *this;
  }

  FileBuffer::~FileBuffer()
  {
    delete[] data_;
  }

  FileBuffer::FileBuffer(char* data, usize size)
  {
    if (!data)
      return;

    data_ = data;
    size_ = size;
  }

} // namespace patronus