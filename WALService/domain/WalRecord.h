#pragma once

#include "WalTypes.h"

#include <cstddef>
#include <cstdint>
#include <vector>

// Level 1 REDO record: the complete after-image of one database page.
// Replaying a full after-image is deterministic and does not depend on the
// page's previous contents.
struct WalRedoRecord {
  WalPageId pageId = 0;
  std::vector<std::byte> pageImage;
};

struct WalLoggedRecord {
  Lsn lsn = INVALID_LSN;
  WalRedoRecord record;
};

struct WalState {
  // Highest LSN assigned by an append (INVALID_LSN if the log has no records).
  Lsn lastAppendedLsn = INVALID_LSN;
  // Highest LSN whose record is known to be on stable storage.
  Lsn lastDurableLsn = INVALID_LSN;
  // Byte offset where the next record will be placed.
  std::uint64_t nextRecordOffset = 0;
};

// Why the scan of the on-disk WAL stopped.
enum class WalTailState {
  // The last record ended exactly at the end of the file.
  Clean,
  // Trailing bytes did not form a complete, valid final record. They were
  // never acknowledged as durable and have been truncated.
  IncompleteTailTruncated,
};

struct WalRecoveryResult {
  std::uint64_t recordsScanned = 0;
  std::uint64_t pagesWritten = 0;
  std::uint64_t pagesAlreadyCurrent = 0;
  Lsn lastValidLsn = INVALID_LSN;
  WalTailState tailState = WalTailState::Clean;
  std::uint64_t truncatedTailBytes = 0;
};
