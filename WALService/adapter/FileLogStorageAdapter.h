#pragma once

#include "../port/LogStoragePort.h"

#include <cstdint>
#include <string>

// POSIX file-backed WAL storage. sync() uses fsync (F_FULLFSYNC on macOS,
// where fsync does not flush the drive's write cache).
class FileLogStorageAdapter final : public LogStoragePort {
public:
  explicit FileLogStorageAdapter(std::string filePath);
  ~FileLogStorageAdapter() override;

  FileLogStorageAdapter(const FileLogStorageAdapter &) = delete;
  FileLogStorageAdapter &operator=(const FileLogStorageAdapter &) = delete;

  void writeAt(std::uint64_t offset,
               const std::vector<std::byte> &bytes) override;
  std::vector<std::byte> readAt(std::uint64_t offset,
                                std::size_t byteCount) override;
  std::uint64_t size() override;
  void truncate(std::uint64_t newSize) override;
  void sync() override;

private:
  std::string filePath;
  int fileDescriptor = -1;
};
