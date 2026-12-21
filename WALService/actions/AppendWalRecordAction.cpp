#include "AppendWalRecordAction.h"

AppendWalRecordAction::AppendWalRecordAction(WalLog &walLog) : walLog(walLog) {}

Lsn AppendWalRecordAction::execute(const WalRedoRecord &record) {
  return walLog.append(record);
}
