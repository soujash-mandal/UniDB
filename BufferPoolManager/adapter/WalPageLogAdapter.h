#pragma once

#include "../../WALService/actions/AppendWalRecordAction.h"
#include "../../WALService/actions/FlushWalAction.h"
#include "../port/PageLogPort.h"

class WalPageLogAdapter final : public PageLogPort {
public:
  WalPageLogAdapter(AppendWalRecordAction &appendWalRecord,
                    FlushWalAction &flushWal);

  BufferPoolLsn logPageImage(BufferPoolPageId pageId,
                             const BufferPoolPage &page) override;
  void flushLogThrough(BufferPoolLsn lsn) override;

private:
  AppendWalRecordAction &appendWalRecord;
  FlushWalAction &flushWal;
};
