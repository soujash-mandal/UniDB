#include "WalPageLogAdapter.h"

#include <cstring>

static_assert(BufferPoolPage::PAGE_SIZE == WAL_PAGE_SIZE,
              "WAL page images must match the buffer pool page size");
static_assert(sizeof(BufferPoolPageId) == sizeof(WalPageId),
              "WAL page IDs must match buffer pool page IDs");
static_assert(sizeof(BufferPoolLsn) == sizeof(Lsn),
              "Buffer pool LSNs must match WAL LSNs");

WalPageLogAdapter::WalPageLogAdapter(AppendWalRecordAction &appendWalRecord,
                                     FlushWalAction &flushWal)
    : appendWalRecord(appendWalRecord), flushWal(flushWal) {}

BufferPoolLsn WalPageLogAdapter::logPageImage(BufferPoolPageId pageId,
                                              const BufferPoolPage &page) {
  WalRedoRecord record;
  record.pageId = static_cast<WalPageId>(pageId);
  record.pageImage.resize(WAL_PAGE_SIZE);
  std::memcpy(record.pageImage.data(), page.data(), WAL_PAGE_SIZE);
  return static_cast<BufferPoolLsn>(appendWalRecord.execute(record));
}

void WalPageLogAdapter::flushLogThrough(BufferPoolLsn lsn) {
  flushWal.execute(static_cast<Lsn>(lsn));
}
