# File System Architecture

Status:  Pending
Created: 28/11/2026
Edited:  28/11/2026

## Context

```mermaid
classDiagram
  %%{init: {'theme': 'redux-dark-color' } }%%

    direction LR
    class StdErrorConditions {
        <<enumeration>>
        std::errc::permission_denied
        std::errc::no_such_file_or_directory
        std::errc::is_a_directory
        std::errc::not_a_directory
        std::errc::filename_too_long
        std::errc::io_error
        std::errc::not_enough_memory
    }

    class IoError {
        <<enumeration>>
        kUnknownError

        kNone

        kNoPermission
        kNotFound
        kIsDirectory
        kNoDirectory
        kFileNameTooLong

        kReadFailed
        kOutOfMemory
    }

    class FileBuffer {
        -char* data_
        -usize size_
        +Allocate(usize size) FileBuffer
        +Text()               StringView
        +WritableData()       char&#42
        +IsValid()            bool
    }

    class ReadFileResult {
        +FileBuffer buffer
        +IoError    error
    }

    class FileSystem["FileSystem.h"] {
        <<utility>>
        +ReadFile(StringView path) ReadFileResult
    }

    class ErrorCodes["ErrorCodes.h"] {
        <<utility>>
        +ConvertIoErrorCode(T error_code) IoError
    }

    StdErrorConditions --|> ErrorCodes     : type T
    ErrorCodes         ..|> IoError        : returns
    FileSystem         ..|> ReadFileResult : returns
    IoError            --*  ReadFileResult : contains
    FileBuffer         --*  ReadFileResult : contains
```