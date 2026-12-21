#pragma once

#include "../domain/WalLog.h"
#include "../domain/WalRecord.h"

// Returns validated durable records with LSN >= fromLsn, in LSN order.
// Throws WalCorruptionError if a durable record fails validation.
class ReadWalRecordsAction {
public:
  explicit ReadWalRecordsAction(WalLog &walLog);
  std::vector<WalLoggedRecord> execute(Lsn fromLsn);

private:
  WalLog &walLog;
};
