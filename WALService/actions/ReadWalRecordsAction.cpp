#include "ReadWalRecordsAction.h"

ReadWalRecordsAction::ReadWalRecordsAction(WalLog &walLog) : walLog(walLog) {}

std::vector<WalLoggedRecord> ReadWalRecordsAction::execute(Lsn fromLsn) {
  return walLog.readDurableRecordsFrom(fromLsn);
}
