#pragma once

#include "../domain/WalLog.h"
#include "../domain/WalRecord.h"

// Makes every record with LSN <= throughLsn durable. Returns only after the
// log storage confirms the sync; throws (and never reports durability) if any
// write or sync fails.
class FlushWalAction {
public:
  explicit FlushWalAction(WalLog &walLog);
  void execute(Lsn throughLsn);

private:
  WalLog &walLog;
};
