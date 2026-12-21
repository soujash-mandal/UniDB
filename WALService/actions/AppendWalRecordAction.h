#pragma once

#include "../domain/WalLog.h"
#include "../domain/WalRecord.h"

// Appends a REDO record to the WAL buffer and returns its LSN. The record is
// not durable until FlushWalAction covers its LSN.
class AppendWalRecordAction {
public:
  explicit AppendWalRecordAction(WalLog &walLog);
  Lsn execute(const WalRedoRecord &record);

private:
  WalLog &walLog;
};
