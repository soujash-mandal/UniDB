#pragma once

#include "../domain/BufferPoolLsn.h"
#include "../domain/BufferPoolPage.h"
#include "../domain/BufferPoolPageId.h"

// Write-ahead log boundary used by the buffer pool. A page's bytes may be
// written to the database file only after an image of exactly those bytes is
// durable in the log.
class PageLogPort {
public:
  virtual ~PageLogPort() = default;

  // Appends a full image of the page and returns its LSN. Not yet durable.
  virtual BufferPoolLsn logPageImage(BufferPoolPageId pageId,
                                     const BufferPoolPage &page) = 0;
  // Returns only when every image with LSN <= lsn is durable.
  virtual void flushLogThrough(BufferPoolLsn lsn) = 0;
};
