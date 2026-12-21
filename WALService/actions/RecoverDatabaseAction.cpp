#include "RecoverDatabaseAction.h"

#include <exception>

RecoverDatabaseAction::RecoverDatabaseAction(WalLog &walLog,
                                             DatabasePagePort &databasePages)
    : walLog(walLog), databasePages(databasePages) {}

WalRecoveryResult RecoverDatabaseAction::execute() {
  const WalRecoveryScan scan = walLog.scanForRecovery();

  WalRecoveryResult result;
  result.recordsScanned = scan.recordsScanned;
  result.lastValidLsn = scan.lastValidLsn;
  result.tailState = scan.tailState;
  result.truncatedTailBytes = scan.truncatedTailBytes;

  for (const auto &[pageId, lsn] : scan.newestImageByPage) {
    const WalLoggedRecord logged = walLog.readDurableRecordAt(lsn);

    bool alreadyCurrent = false;
    try {
      alreadyCurrent =
          databasePages.readPage(pageId) == logged.record.pageImage;
    } catch (const std::exception &) {
      // The page is missing (beyond the end of the file) or unreadable.
      // Writing the logged image restores it either way.
      alreadyCurrent = false;
    }

    if (alreadyCurrent) {
      ++result.pagesAlreadyCurrent;
      continue;
    }
    databasePages.writePage(pageId, logged.record.pageImage);
    ++result.pagesWritten;
  }
  return result;
}
