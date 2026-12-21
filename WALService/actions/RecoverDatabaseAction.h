#pragma once

#include "../domain/WalLog.h"
#include "../domain/WalRecord.h"
#include "../port/DatabasePagePort.h"

// Restores database pages from the durable WAL after an unclean shutdown.
//
// Every record is a full page after-image and every database page write is
// preceded by a durable image of the same bytes (see BufferPoolManager's
// PageLogPort). The newest durable image of a page is therefore never older
// than the page on disk, and writing it restores the page. Recovery writes
// only that newest image per page and skips pages whose on-disk bytes already
// equal it, so rerunning recovery, including after a crash during recovery,
// applies nothing twice and produces the same pages.
class RecoverDatabaseAction {
public:
  RecoverDatabaseAction(WalLog &walLog, DatabasePagePort &databasePages);
  WalRecoveryResult execute();

private:
  WalLog &walLog;
  DatabasePagePort &databasePages;
};
