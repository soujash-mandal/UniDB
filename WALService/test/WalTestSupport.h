#pragma once

#include "../domain/WalRecord.h"
#include "../port/DatabasePagePort.h"
#include "../port/LogStoragePort.h"

#include <algorithm>
#include <cstddef>
#include <map>
#include <set>
#include <stdexcept>
#include <vector>

// In-memory log file that distinguishes written bytes from synced bytes.
// crash() discards everything that was not synced, like a power loss.
class InMemoryLogStorage : public LogStoragePort {
public:
  std::vector<std::byte> bytes;
  std::vector<std::byte> syncedBytes;
  int syncCount = 0;
  bool failWrite = false;
  bool failSync = false;

  void writeAt(std::uint64_t offset,
               const std::vector<std::byte> &data) override {
    if (failWrite) {
      throw std::runtime_error("simulated WAL write failure");
    }
    if (bytes.size() < offset + data.size()) {
      bytes.resize(offset + data.size());
    }
    std::copy(data.begin(), data.end(),
              bytes.begin() + static_cast<std::ptrdiff_t>(offset));
  }

  std::vector<std::byte> readAt(std::uint64_t offset,
                                std::size_t byteCount) override {
    if (offset > bytes.size() || bytes.size() - offset < byteCount) {
      throw std::runtime_error("Requested WAL bytes are not available");
    }
    const auto begin = bytes.begin() + static_cast<std::ptrdiff_t>(offset);
    return {begin, begin + static_cast<std::ptrdiff_t>(byteCount)};
  }

  std::uint64_t size() override { return bytes.size(); }

  void truncate(std::uint64_t newSize) override { bytes.resize(newSize); }

  void sync() override {
    if (failSync) {
      throw std::runtime_error("simulated fsync failure");
    }
    ++syncCount;
    syncedBytes = bytes;
  }

  void crash() { bytes = syncedBytes; }
};

inline std::vector<std::byte> FilledPage(unsigned char fill) {
  return std::vector<std::byte>(WAL_PAGE_SIZE, static_cast<std::byte>(fill));
}

inline WalRedoRecord PageImage(WalPageId pageId, unsigned char fill) {
  return WalRedoRecord{pageId, FilledPage(fill)};
}

// Database pages held in memory. Pages that were never written are missing,
// like pages beyond the end of the database file.
class InMemoryDatabasePages : public DatabasePagePort {
public:
  std::map<WalPageId, std::vector<std::byte>> pages;
  std::vector<WalPageId> writes;

  std::vector<std::byte> readPage(WalPageId pageId) override {
    const auto found = pages.find(pageId);
    if (found == pages.end()) {
      throw std::runtime_error("Page does not exist or could not be read");
    }
    return found->second;
  }

  void writePage(WalPageId pageId,
                 const std::vector<std::byte> &pageImage) override {
    writes.push_back(pageId);
    pages[pageId] = pageImage;
  }
};
