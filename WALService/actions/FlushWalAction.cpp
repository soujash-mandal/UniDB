#include "FlushWalAction.h"

FlushWalAction::FlushWalAction(WalLog &walLog) : walLog(walLog) {}

void FlushWalAction::execute(Lsn throughLsn) {
  walLog.flushThrough(throughLsn);
}
