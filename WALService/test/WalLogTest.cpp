#include "../domain/WalLog.h"
#include "../domain/WalErrors.h"
#include "WalTestSupport.h"

#include <gtest/gtest.h>

#include <stdexcept>

namespace {
constexpr Lsn FIRST_LSN = WalFormat::FILE_HEADER_SIZE;
constexpr Lsn RECORD = WalFormat::PAGE_IMAGE_RECORD_SIZE;

std::vector<std::byte> Encoded(Lsn lsn, WalPageId pageId, unsigned char fill) {
  return EncodeWalRecord(lsn, PageImage(pageId, fill));
}
} // namespace

TEST(WalLogTest, CreatesASyncedHeaderOnFirstUse) {
  InMemoryLogStorage storage;
  WalLog log(storage);

  const WalState state = log.state();

  EXPECT_EQ(storage.syncedBytes, EncodeWalFileHeader());
  EXPECT_EQ(state.lastAppendedLsn, INVALID_LSN);
  EXPECT_EQ(state.lastDurableLsn, INVALID_LSN);
  EXPECT_EQ(state.nextRecordOffset, FIRST_LSN);
}

TEST(WalLogTest, AssignsByteOffsetLsnsInAppendOrder) {
  InMemoryLogStorage storage;
  WalLog log(storage);

  EXPECT_EQ(log.append(PageImage(1, 0xA1)), FIRST_LSN);
  EXPECT_EQ(log.append(PageImage(2, 0xA2)), FIRST_LSN + RECORD);
  EXPECT_EQ(log.state().lastAppendedLsn, FIRST_LSN + RECORD);
  EXPECT_EQ(log.state().nextRecordOffset, FIRST_LSN + 2 * RECORD);
}

TEST(WalLogTest, AppendedRecordsAreLostByACrashUntilFlushed) {
  InMemoryLogStorage storage;
  {
    WalLog log(storage);
    log.append(PageImage(1, 0x11));
    EXPECT_EQ(log.state().lastDurableLsn, INVALID_LSN);
  }
  storage.crash();

  WalLog reopened(storage);
  EXPECT_EQ(reopened.state().lastAppendedLsn, INVALID_LSN);
  EXPECT_TRUE(reopened.readDurableRecordsFrom(INVALID_LSN).empty());
}

TEST(WalLogTest, FlushedRecordsSurviveACrashWithExactBytes) {
  InMemoryLogStorage storage;
  Lsn lsn = INVALID_LSN;
  {
    WalLog log(storage);
    lsn = log.append(PageImage(9, 0x5C));
    log.flushThrough(lsn);
    EXPECT_EQ(log.state().lastDurableLsn, lsn);
  }
  storage.crash();

  WalLog reopened(storage);
  const auto records = reopened.readDurableRecordsFrom(INVALID_LSN);
  ASSERT_EQ(records.size(), 1U);
  EXPECT_EQ(records[0].lsn, lsn);
  EXPECT_EQ(records[0].record.pageId, 9U);
  EXPECT_EQ(records[0].record.pageImage, FilledPage(0x5C));
}

TEST(WalLogTest, ReopenContinuesTheLsnSequence) {
  InMemoryLogStorage storage;
  {
    WalLog log(storage);
    log.flushThrough(log.append(PageImage(1, 1)));
  }
  WalLog reopened(storage);
  EXPECT_EQ(reopened.state().lastDurableLsn, FIRST_LSN);
  EXPECT_EQ(reopened.append(PageImage(2, 2)), FIRST_LSN + RECORD);
}

TEST(WalLogTest, ReadReturnsOnlyDurableRecordsFromTheRequestedLsn) {
  InMemoryLogStorage storage;
  WalLog log(storage);
  const Lsn first = log.append(PageImage(1, 1));
  const Lsn second = log.append(PageImage(2, 2));
  log.flushThrough(second);
  log.append(PageImage(3, 3)); // appended but not durable

  const auto fromSecond = log.readDurableRecordsFrom(second);
  ASSERT_EQ(fromSecond.size(), 1U);
  EXPECT_EQ(fromSecond[0].lsn, second);
  EXPECT_EQ(log.readDurableRecordsFrom(first).size(), 2U);
}

TEST(WalLogTest, FlushRejectsLsnsThatWereNeverAppended) {
  InMemoryLogStorage storage;
  WalLog log(storage);
  const Lsn lsn = log.append(PageImage(1, 1));

  EXPECT_THROW(log.flushThrough(lsn + 1), std::invalid_argument);
  EXPECT_NO_THROW(log.flushThrough(INVALID_LSN));
  EXPECT_EQ(log.state().lastDurableLsn, INVALID_LSN);
}

TEST(WalLogTest, MalformedRecordIsRejectedWithoutConsumingAnLsn) {
  InMemoryLogStorage storage;
  WalLog log(storage);
  const WalRedoRecord tooShort{1, {std::byte{0}}};

  EXPECT_THROW(log.append(tooShort), std::invalid_argument);
  EXPECT_EQ(log.append(PageImage(1, 1)), FIRST_LSN);
}

TEST(WalLogTest, FailedSyncIsNeverReportedDurableAndStopsTheLog) {
  InMemoryLogStorage storage;
  WalLog log(storage);
  const Lsn lsn = log.append(PageImage(1, 1));
  storage.failSync = true;

  EXPECT_THROW(log.flushThrough(lsn), std::runtime_error);
  EXPECT_EQ(log.state().lastDurableLsn, INVALID_LSN);

  storage.failSync = false;
  EXPECT_THROW(log.flushThrough(lsn), WalUnavailableError);
  EXPECT_THROW(log.append(PageImage(2, 2)), WalUnavailableError);
}

TEST(WalLogTest, FailedWriteIsNeverReportedDurableAndStopsTheLog) {
  InMemoryLogStorage storage;
  WalLog log(storage);
  log.state();
  const Lsn lsn = log.append(PageImage(1, 1));
  storage.failWrite = true;

  EXPECT_THROW(log.flushThrough(lsn), std::runtime_error);
  EXPECT_EQ(log.state().lastDurableLsn, INVALID_LSN);
  storage.failWrite = false;
  EXPECT_THROW(log.append(PageImage(2, 2)), WalUnavailableError);
}

TEST(WalLogTest, WriteBehindWritesBytesButDoesNotMakeThemDurable) {
  InMemoryLogStorage storage;
  WalLog log(storage, 1);
  log.append(PageImage(1, 1));

  EXPECT_EQ(storage.bytes.size(), FIRST_LSN + RECORD);
  EXPECT_EQ(log.state().lastDurableLsn, INVALID_LSN);
  storage.crash();
  EXPECT_EQ(storage.bytes.size(), FIRST_LSN);
}

TEST(WalLogTest, TruncatesAnIncompleteRecordHeaderAtTheTail) {
  InMemoryLogStorage storage;
  {
    WalLog log(storage);
    log.flushThrough(log.append(PageImage(1, 1)));
  }
  storage.writeAt(FIRST_LSN + RECORD, std::vector<std::byte>(10, std::byte{7}));

  WalLog reopened(storage);
  const WalRecoveryScan scan = reopened.scanForRecovery();
  EXPECT_EQ(scan.tailState, WalTailState::IncompleteTailTruncated);
  EXPECT_EQ(scan.truncatedTailBytes, 10U);
  EXPECT_EQ(scan.recordsScanned, 1U);
  EXPECT_EQ(storage.syncedBytes.size(), FIRST_LSN + RECORD);
  EXPECT_EQ(reopened.append(PageImage(2, 2)), FIRST_LSN + RECORD);
}

TEST(WalLogTest, TruncatesAPartiallyWrittenFinalRecord) {
  InMemoryLogStorage storage;
  {
    WalLog log(storage);
    log.flushThrough(log.append(PageImage(1, 1)));
  }
  const Lsn tornLsn = FIRST_LSN + RECORD;
  std::vector<std::byte> torn = Encoded(tornLsn, 2, 2);
  torn.resize(5000);
  storage.writeAt(tornLsn, torn);

  WalLog reopened(storage);
  const WalRecoveryScan scan = reopened.scanForRecovery();
  EXPECT_EQ(scan.tailState, WalTailState::IncompleteTailTruncated);
  EXPECT_EQ(scan.truncatedTailBytes, 5000U);
  EXPECT_EQ(scan.lastValidLsn, FIRST_LSN);
}

TEST(WalLogTest, TruncatesAFullLengthFinalRecordWithABadChecksum) {
  InMemoryLogStorage storage;
  {
    WalLog log(storage);
    log.flushThrough(log.append(PageImage(1, 1)));
  }
  const Lsn tornLsn = FIRST_LSN + RECORD;
  std::vector<std::byte> torn = Encoded(tornLsn, 2, 2);
  torn[4000] ^= std::byte{0xFF};
  storage.writeAt(tornLsn, torn);

  WalLog reopened(storage);
  const WalRecoveryScan scan = reopened.scanForRecovery();
  EXPECT_EQ(scan.tailState, WalTailState::IncompleteTailTruncated);
  EXPECT_EQ(scan.truncatedTailBytes, RECORD);
  EXPECT_EQ(scan.newestImageByPage.count(2), 0U);
}

TEST(WalLogTest, InvalidRecordFollowedOnlyByPartialBytesIsAnIncompleteTail) {
  InMemoryLogStorage storage;
  {
    WalLog log(storage);
    log.flushThrough(log.append(PageImage(1, 1)));
  }
  // Two unsynced records reached disk out of order: the first is damaged and
  // the second is only partly written.
  const Lsn second = FIRST_LSN + RECORD;
  std::vector<std::byte> damaged = Encoded(second, 2, 2);
  damaged[100] ^= std::byte{0xFF};
  std::vector<std::byte> partial = Encoded(second + RECORD, 3, 3);
  partial.resize(64);
  storage.writeAt(second, damaged);
  storage.writeAt(second + RECORD, partial);

  WalLog reopened(storage);
  const WalRecoveryScan scan = reopened.scanForRecovery();
  EXPECT_EQ(scan.tailState, WalTailState::IncompleteTailTruncated);
  EXPECT_EQ(scan.truncatedTailBytes, RECORD + 64);
}

TEST(WalLogTest, InvalidRecordFollowedByAValidRecordIsCorruption) {
  InMemoryLogStorage storage;
  Lsn second = INVALID_LSN;
  {
    WalLog log(storage);
    log.append(PageImage(1, 1));
    second = log.append(PageImage(2, 2));
    log.flushThrough(log.append(PageImage(3, 3)));
  }
  storage.bytes[second + 200] ^= std::byte{0x01};
  const std::size_t sizeBefore = storage.bytes.size();

  WalLog reopened(storage);
  try {
    reopened.scanForRecovery();
    FAIL() << "expected WalCorruptionError";
  } catch (const WalCorruptionError &error) {
    EXPECT_EQ(error.corruptOffset(), second);
  }
  // Nothing is truncated, and the log stays closed.
  EXPECT_EQ(storage.bytes.size(), sizeBefore);
  EXPECT_THROW(reopened.append(PageImage(4, 4)), WalCorruptionError);
}

TEST(WalLogTest, RejectsAFileThatIsNotAUniDbWal) {
  InMemoryLogStorage storage;
  storage.bytes = std::vector<std::byte>(100, std::byte{'z'});

  WalLog log(storage);
  EXPECT_THROW(log.state(), WalCorruptionError);
  EXPECT_EQ(storage.bytes.size(), 100U);
}

TEST(WalLogTest, ReinitializesAFileShorterThanItsHeader) {
  InMemoryLogStorage storage;
  storage.bytes = std::vector<std::byte>(7, std::byte{'U'});

  WalLog log(storage);
  const WalRecoveryScan scan = log.scanForRecovery();
  EXPECT_EQ(scan.tailState, WalTailState::IncompleteTailTruncated);
  EXPECT_EQ(scan.truncatedTailBytes, 7U);
  EXPECT_EQ(scan.recordsScanned, 0U);
  EXPECT_EQ(storage.syncedBytes, EncodeWalFileHeader());
}

TEST(WalLogTest, RecoveryScanMapsEachPageToItsNewestImage) {
  InMemoryLogStorage storage;
  WalLog log(storage);
  const Lsn pageFiveOld = log.append(PageImage(5, 0xA0));
  const Lsn pageSeven = log.append(PageImage(7, 0xC0));
  const Lsn pageFiveNew = log.append(PageImage(5, 0xB0));
  log.flushThrough(pageFiveNew);

  const WalRecoveryScan scan = log.scanForRecovery();
  EXPECT_EQ(scan.recordsScanned, 3U);
  EXPECT_EQ(scan.newestImageByPage.at(5), pageFiveNew);
  EXPECT_EQ(scan.newestImageByPage.at(7), pageSeven);
  EXPECT_NE(scan.newestImageByPage.at(5), pageFiveOld);
}

TEST(WalLogTest, ResetDiscardsEveryRecord) {
  InMemoryLogStorage storage;
  WalLog log(storage);
  log.flushThrough(log.append(PageImage(1, 1)));

  log.reset();

  EXPECT_EQ(storage.syncedBytes, EncodeWalFileHeader());
  EXPECT_EQ(log.state().lastDurableLsn, INVALID_LSN);
  EXPECT_EQ(log.append(PageImage(2, 2)), FIRST_LSN);
}
