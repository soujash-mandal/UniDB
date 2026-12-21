#pragma once

#include <cstdint>
#include <stdexcept>

#include "BufferPoolLsn.h"
#include "BufferPoolPage.h"
#include "BufferPoolPageId.h"

class Frame {
private:
  BufferPoolPage page;
  BufferPoolPageId pageId;
  uint32_t pinCount;
  bool dirty;
  bool occupied;
  // WAL ordering state: the LSN of the newest logged image of this residency,
  // and whether the bytes changed since that image was logged.
  BufferPoolLsn pageLsn;
  bool needsLog;

public:
  Frame()
      : pageId(0), pinCount(0), dirty(false), occupied(false),
        pageLsn(NO_PAGE_LSN), needsLog(false) {}

  BufferPoolPage getPage() { return page; }
  void setPage(BufferPoolPage page) { this->page = page; }

  BufferPoolPageId getPageId() const { return pageId; }
  void setPageId(BufferPoolPageId pageId) { this->pageId = pageId; }

  bool isDirty() const { return dirty; }
  // Marking a page dirty also marks its bytes as not yet logged, so the WAL
  // receives an image before the page can reach the database file.
  void setDirty(bool dirty) {
    this->dirty = dirty;
    if (dirty) {
      needsLog = true;
    }
  }

  BufferPoolLsn getPageLsn() const { return pageLsn; }
  bool needsLogging() const { return needsLog; }
  void markLogged(BufferPoolLsn lsn) {
    pageLsn = lsn;
    needsLog = false;
  }
  void restoreLogState(BufferPoolLsn lsn, bool unloggedChanges) {
    pageLsn = lsn;
    needsLog = unloggedChanges;
  }
  // Called when a different page (or a fresh copy from disk) takes the frame.
  void resetLogState() {
    pageLsn = NO_PAGE_LSN;
    needsLog = false;
  }

  bool isOccupied() const { return occupied; }
  void setOccupied(bool occupied) { this->occupied = occupied; }

  uint32_t getPinCount() const { return pinCount; }
  void pin() { ++pinCount; }
  void unpin() {
    if (pinCount == 0) {
      throw std::runtime_error("Cannot unpin page with pin count 0");
    }
    --pinCount;
  }
};
