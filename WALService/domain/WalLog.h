#pragma once

#include "../port/LogStoragePort.h"
#include "WalRecord.h"
#include "WalRecordCodec.h"
#include "WalTypes.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <mutex>
#include <vector>

// Result of scanning the durable log for recovery.
struct WalRecoveryScan {
  std::uint64_t recordsScanned = 0;
  Lsn lastValidLsn = INVALID_LSN;
  WalTailState tailState = WalTailState::Clean;
  std::uint64_t truncatedTailBytes = 0;
  // LSN of the newest full-page image of each page. With full after-images,
  // the newest image is the page's redo target; older images are superseded.
  std::map<WalPageId, Lsn> newestImageByPage;
};

// Internal WALService component that owns the log file layout, LSN
// assignment, the append buffer, durable-position tracking, and validated
// sequential scanning. Callers use WALService Actions, never this class.
//
// The log is opened lazily on first use: opening validates the file header,
// scans to the end of the valid records, and truncates an incomplete tail.
// After any write or sync failure the log becomes unavailable until restart.
class WalLog {
public:
  static constexpr std::size_t DEFAULT_WRITE_BEHIND_BYTES = 1U << 20U;

  explicit WalLog(LogStoragePort &storage,
                  std::size_t writeBehindBytes = DEFAULT_WRITE_BEHIND_BYTES);

  WalLog(const WalLog &) = delete;
  WalLog &operator=(const WalLog &) = delete;

  Lsn append(const WalRedoRecord &record);
  void flushThrough(Lsn lsn);
  WalState state();
  std::vector<WalLoggedRecord> readDurableRecordsFrom(Lsn fromLsn);
  WalLoggedRecord readDurableRecordAt(Lsn lsn);
  WalRecoveryScan scanForRecovery();
  void reset();

private:
  struct ScanOutcome {
    std::uint64_t validEnd = 0;
    std::uint64_t recordsScanned = 0;
    Lsn lastValidLsn = INVALID_LSN;
    bool incompleteTail = false;
  };
  using RecordVisitor = std::function<void(const WalRecordHeader &,
                                           const std::vector<std::byte> &)>;

  void ensureOpenLocked(const RecordVisitor &visitor = nullptr);
  void throwIfUnavailableLocked() const;
  void initializeEmptyLocked();
  void writeBufferLocked();
  ScanOutcome scanLocked(std::uint64_t end, bool tailMayBeIncomplete,
                         const RecordVisitor &visitor);
  bool validRecordAtLocked(std::uint64_t offset, std::uint64_t end);

  LogStoragePort &storage;
  const std::size_t writeBehindBytes;
  std::mutex mutex;

  bool open = false;
  bool unavailable = false;
  std::uint64_t durableEnd = 0;
  std::uint64_t writtenEnd = 0;
  std::uint64_t appendEnd = 0;
  Lsn lastAppendedLsn = INVALID_LSN;
  Lsn lastDurableLsn = INVALID_LSN;
  std::vector<std::byte> buffer;

  // Outcome of the scan performed when the log was opened.
  WalTailState openTailState = WalTailState::Clean;
  std::uint64_t openTruncatedBytes = 0;
};
