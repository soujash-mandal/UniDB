#include "WalLog.h"

#include "WalErrors.h"
#include "WalRecordCodec.h"

#include <algorithm>
#include <stdexcept>
#include <string>

WalLog::WalLog(LogStoragePort &storage, std::size_t writeBehindBytes)
    : storage(storage), writeBehindBytes(writeBehindBytes) {}

Lsn WalLog::append(const WalRedoRecord &record) {
  std::lock_guard<std::mutex> lock(mutex);
  ensureOpenLocked();
  throwIfUnavailableLocked();

  const Lsn lsn = appendEnd;
  // Encoding validates the record before any state changes.
  const std::vector<std::byte> bytes = EncodeWalRecord(lsn, record);
  buffer.insert(buffer.end(), bytes.begin(), bytes.end());
  appendEnd += bytes.size();
  lastAppendedLsn = lsn;

  if (buffer.size() >= writeBehindBytes) {
    try {
      writeBufferLocked();
    } catch (...) {
      unavailable = true;
      throw;
    }
  }
  return lsn;
}

void WalLog::flushThrough(Lsn lsn) {
  std::lock_guard<std::mutex> lock(mutex);
  ensureOpenLocked();
  throwIfUnavailableLocked();

  if (lsn == INVALID_LSN || lsn <= lastDurableLsn) {
    return;
  }
  if (lsn > lastAppendedLsn) {
    throw std::invalid_argument("Cannot flush WAL past the last appended LSN");
  }

  try {
    if (!buffer.empty()) {
      writeBufferLocked();
    }
    storage.sync();
  } catch (...) {
    // A failed sync leaves the durability of every unsynced byte unknown.
    unavailable = true;
    throw;
  }
  durableEnd = writtenEnd;
  lastDurableLsn = lastAppendedLsn;
}

WalState WalLog::state() {
  std::lock_guard<std::mutex> lock(mutex);
  ensureOpenLocked();
  return WalState{lastAppendedLsn, lastDurableLsn, appendEnd};
}

std::vector<WalLoggedRecord> WalLog::readDurableRecordsFrom(Lsn fromLsn) {
  std::lock_guard<std::mutex> lock(mutex);
  ensureOpenLocked();
  throwIfUnavailableLocked();

  std::vector<WalLoggedRecord> records;
  scanLocked(
      durableEnd, false,
      [&](const WalRecordHeader &header, const std::vector<std::byte> &bytes) {
        if (header.lsn >= fromLsn) {
          records.push_back(
              {header.lsn, DecodeWalRecordPayload(header, bytes)});
        }
      });
  return records;
}

WalLoggedRecord WalLog::readDurableRecordAt(Lsn lsn) {
  std::lock_guard<std::mutex> lock(mutex);
  ensureOpenLocked();
  throwIfUnavailableLocked();

  if (lsn < WalFormat::FILE_HEADER_SIZE || lsn > durableEnd ||
      durableEnd - lsn < WalFormat::PAGE_IMAGE_RECORD_SIZE) {
    throw std::out_of_range("LSN is not within the durable WAL");
  }
  const std::vector<std::byte> bytes =
      storage.readAt(lsn, WalFormat::PAGE_IMAGE_RECORD_SIZE);
  const auto header = DecodeWalRecordHeader(bytes, lsn);
  if (!header.has_value() || !WalRecordChecksumMatches(bytes)) {
    throw WalCorruptionError(lsn, "durable record failed validation");
  }
  return {lsn, DecodeWalRecordPayload(*header, bytes)};
}

WalRecoveryScan WalLog::scanForRecovery() {
  std::lock_guard<std::mutex> lock(mutex);
  throwIfUnavailableLocked();

  WalRecoveryScan scan;
  const RecordVisitor collect = [&](const WalRecordHeader &header,
                                    const std::vector<std::byte> &) {
    scan.newestImageByPage[header.pageId] = header.lsn;
    ++scan.recordsScanned;
    scan.lastValidLsn = header.lsn;
  };

  if (!open) {
    ensureOpenLocked(collect);
  } else {
    // Already open: every durable record must still validate.
    scanLocked(durableEnd, false, collect);
  }
  scan.tailState = openTailState;
  scan.truncatedTailBytes = openTruncatedBytes;
  return scan;
}

void WalLog::reset() {
  std::lock_guard<std::mutex> lock(mutex);
  throwIfUnavailableLocked();
  try {
    initializeEmptyLocked();
  } catch (...) {
    unavailable = true;
    throw;
  }
  openTailState = WalTailState::Clean;
  openTruncatedBytes = 0;
  open = true;
}

void WalLog::ensureOpenLocked(const RecordVisitor &visitor) {
  if (open) {
    return;
  }
  throwIfUnavailableLocked();

  try {
    const std::uint64_t fileSize = storage.size();
    if (fileSize < WalFormat::FILE_HEADER_SIZE) {
      // The header is written and synced before any record is appended, so a
      // file shorter than the header cannot contain records. It is either new
      // or the remains of a crash during creation.
      initializeEmptyLocked();
      openTailState = fileSize == 0 ? WalTailState::Clean
                                    : WalTailState::IncompleteTailTruncated;
      openTruncatedBytes = fileSize;
      open = true;
      return;
    }

    ValidateWalFileHeader(storage.readAt(0, WalFormat::FILE_HEADER_SIZE));
    const ScanOutcome outcome = scanLocked(fileSize, true, visitor);
    openTailState = WalTailState::Clean;
    openTruncatedBytes = 0;
    if (outcome.incompleteTail) {
      // Remove bytes that never formed a valid record so new appends start at
      // a clean boundary, and make the truncation durable before appending.
      storage.truncate(outcome.validEnd);
      storage.sync();
      openTailState = WalTailState::IncompleteTailTruncated;
      openTruncatedBytes = fileSize - outcome.validEnd;
    }

    durableEnd = writtenEnd = appendEnd = outcome.validEnd;
    lastAppendedLsn = lastDurableLsn = outcome.lastValidLsn;
    buffer.clear();
    open = true;
  } catch (const WalCorruptionError &) {
    // Corruption is a property of the file, not an I/O failure: leave the log
    // closed so every later operation reports the same error.
    throw;
  } catch (...) {
    unavailable = true;
    throw;
  }
}

void WalLog::throwIfUnavailableLocked() const {
  if (unavailable) {
    throw WalUnavailableError(
        "WAL is unavailable after an I/O failure; restart to recover");
  }
}

void WalLog::initializeEmptyLocked() {
  storage.truncate(0);
  storage.writeAt(0, EncodeWalFileHeader());
  storage.sync();
  durableEnd = writtenEnd = appendEnd = WalFormat::FILE_HEADER_SIZE;
  lastAppendedLsn = lastDurableLsn = INVALID_LSN;
  buffer.clear();
}

void WalLog::writeBufferLocked() {
  storage.writeAt(writtenEnd, buffer);
  writtenEnd += buffer.size();
  buffer.clear();
}

bool WalLog::validRecordAtLocked(std::uint64_t offset, std::uint64_t end) {
  if (offset > end || end - offset < WalFormat::PAGE_IMAGE_RECORD_SIZE) {
    return false;
  }
  const std::vector<std::byte> bytes =
      storage.readAt(offset, WalFormat::PAGE_IMAGE_RECORD_SIZE);
  return DecodeWalRecordHeader(bytes, offset).has_value() &&
         WalRecordChecksumMatches(bytes);
}

WalLog::ScanOutcome WalLog::scanLocked(std::uint64_t end,
                                       bool tailMayBeIncomplete,
                                       const RecordVisitor &visitor) {
  ScanOutcome outcome;
  std::uint64_t offset = WalFormat::FILE_HEADER_SIZE;

  while (offset < end) {
    const std::uint64_t remaining = end - offset;
    const std::size_t readSize = static_cast<std::size_t>(
        std::min<std::uint64_t>(remaining, WalFormat::PAGE_IMAGE_RECORD_SIZE));
    const std::vector<std::byte> bytes = storage.readAt(offset, readSize);

    const auto header = DecodeWalRecordHeader(bytes, offset);
    const bool complete =
        header.has_value() && remaining >= header->totalLength;
    if (complete && WalRecordChecksumMatches(bytes)) {
      if (visitor) {
        visitor(*header, bytes);
      }
      ++outcome.recordsScanned;
      outcome.lastValidLsn = offset;
      offset += header->totalLength;
      continue;
    }

    const std::string reason =
        !header.has_value()
            ? (remaining < WalFormat::RECORD_HEADER_SIZE
                   ? "record header is incomplete"
                   : "record header is invalid")
            : (complete ? "record checksum mismatch" : "record is incomplete");
    if (!tailMayBeIncomplete) {
      throw WalCorruptionError(offset, reason);
    }

    // Unsynced bytes may reach disk partially and out of order, so an invalid
    // record is an incomplete tail only if no valid record follows it. A valid
    // record after an invalid one means bytes inside the log are damaged.
    for (std::uint64_t later = offset + WalFormat::PAGE_IMAGE_RECORD_SIZE;
         later < end; later += WalFormat::PAGE_IMAGE_RECORD_SIZE) {
      if (validRecordAtLocked(later, end)) {
        throw WalCorruptionError(offset,
                                 reason +
                                     " and is followed by a valid record "
                                     "at offset " +
                                     std::to_string(later));
      }
    }
    outcome.incompleteTail = true;
    break;
  }

  outcome.validEnd = offset;
  return outcome;
}
