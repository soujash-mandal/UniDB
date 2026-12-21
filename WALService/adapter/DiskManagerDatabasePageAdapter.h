#pragma once

#include "../../DiskManager/actions/ReadDiskPageAction.h"
#include "../../DiskManager/actions/WriteDiskPageAction.h"
#include "../port/DatabasePagePort.h"

class DiskManagerDatabasePageAdapter final : public DatabasePagePort {
public:
  DiskManagerDatabasePageAdapter(ReadDiskPageAction &readDiskPage,
                                 WriteDiskPageAction &writeDiskPage);

  std::vector<std::byte> readPage(WalPageId pageId) override;
  void writePage(WalPageId pageId,
                 const std::vector<std::byte> &pageImage) override;

private:
  ReadDiskPageAction &readDiskPage;
  WriteDiskPageAction &writeDiskPage;
};
