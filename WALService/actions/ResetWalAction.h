#pragma once

#include "../domain/WalLog.h"
#include "../domain/WalRecord.h"

// Discards every WAL record. Startup calls this only when the database file is
// missing or empty: such a file has never held committed data, so any
// existing records belong to a database that no longer exists and replaying
// them would write foreign pages.
class ResetWalAction {
public:
  explicit ResetWalAction(WalLog &walLog);
  void execute();

private:
  WalLog &walLog;
};
