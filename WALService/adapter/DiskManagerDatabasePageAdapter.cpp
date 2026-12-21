#include "DiskManagerDatabasePageAdapter.h"

#include <cstring>
#include <stdexcept>

static_assert(DiskPage::PAGE_SIZE == WAL_PAGE_SIZE,
              "WAL page images must match the database page size");
static_assert(sizeof(DiskPageId) == sizeof(WalPageId),
              "WAL page IDs must match database page IDs");

DiskManagerDatabasePageAdapter::DiskManagerDatabasePageAdapter(
    ReadDiskPageAction &readDiskPage, WriteDiskPageAction &writeDiskPage)
    : readDiskPage(readDiskPage), writeDiskPage(writeDiskPage) {}

std::vector<std::byte>
DiskManagerDatabasePageAdapter::readPage(WalPageId pageId) {
  const DiskPage page = readDiskPage.execute(static_cast<DiskPageId>(pageId));
  std::vector<std::byte> bytes(WAL_PAGE_SIZE);
  std::memcpy(bytes.data(), page.data(), WAL_PAGE_SIZE);
  return bytes;
}

void DiskManagerDatabasePageAdapter::writePage(
    WalPageId pageId, const std::vector<std::byte> &pageImage) {
  if (pageImage.size() != WAL_PAGE_SIZE) {
    throw std::invalid_argument("Page image must be exactly one page");
  }
  DiskPage page;
  std::memcpy(page.data(), pageImage.data(), WAL_PAGE_SIZE);
  writeDiskPage.execute(static_cast<DiskPageId>(pageId), page);
}
