#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

// WAL-owned abstraction for the byte-addressable log file.
class LogStoragePort {
public:
  virtual ~LogStoragePort() = default;

  virtual void writeAt(std::uint64_t offset,
                       const std::vector<std::byte> &bytes) = 0;
  // Throws if fewer than byteCount bytes exist at offset.
  virtual std::vector<std::byte> readAt(std::uint64_t offset,
                                        std::size_t byteCount) = 0;
  virtual std::uint64_t size() = 0;
  virtual void truncate(std::uint64_t newSize) = 0;
  // Makes every completed write and truncate durable on stable storage.
  // Throws if durability cannot be confirmed; callers must not assume any
  // unsynced byte reached stable storage after a failure.
  virtual void sync() = 0;
};
