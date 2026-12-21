#pragma once

#include "../port/PageLogPort.h"

#include <algorithm>
#include <stdexcept>
#include <string>
#include <vector>

// Test double for the buffer pool's WAL boundary. Records every call, can be
// told to fail, and optionally appends to an event list shared with a fake
// WritePagePort so tests can assert WAL-before-page-write ordering.
class RecordingPageLogPort : public PageLogPort {
public:
  struct LoggedImage {
    BufferPoolPageId pageId = 0;
    BufferPoolLsn lsn = NO_PAGE_LSN;
    char firstByte = 0;
  };

  std::vector<LoggedImage> images;
  std::vector<BufferPoolLsn> flushRequests;
  std::vector<std::string> *events = nullptr;
  bool failLog = false;
  bool failFlush = false;
  BufferPoolLsn nextLsn = 100;
  BufferPoolLsn durableLsn = NO_PAGE_LSN;

  BufferPoolLsn logPageImage(BufferPoolPageId pageId,
                             const BufferPoolPage &page) override {
    if (failLog) {
      throw std::runtime_error("simulated WAL append failure");
    }
    const BufferPoolLsn lsn = nextLsn;
    nextLsn += 10;
    images.push_back({pageId, lsn, page.data()[0]});
    if (events != nullptr) {
      events->push_back("log:" + std::to_string(pageId));
    }
    return lsn;
  }

  void flushLogThrough(BufferPoolLsn lsn) override {
    if (failFlush) {
      throw std::runtime_error("simulated WAL flush failure");
    }
    flushRequests.push_back(lsn);
    durableLsn = std::max(durableLsn, lsn);
    if (events != nullptr) {
      events->push_back("flush:" + std::to_string(lsn));
    }
  }
};
