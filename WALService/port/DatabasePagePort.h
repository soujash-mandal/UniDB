#pragma once

#include "../domain/WalTypes.h"

#include <cstddef>
#include <vector>

// WAL-owned view of the database file that recovery restores. Recovery runs
// before the buffer pool caches any page, so it writes pages directly.
class DatabasePagePort {
public:
  virtual ~DatabasePagePort() = default;

  // Returns exactly WAL_PAGE_SIZE bytes. Throws if the page cannot be read,
  // including when it lies beyond the end of the database file.
  virtual std::vector<std::byte> readPage(WalPageId pageId) = 0;
  virtual void writePage(WalPageId pageId,
                         const std::vector<std::byte> &pageImage) = 0;
};
