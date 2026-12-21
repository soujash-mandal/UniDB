#include "../actions/RecoverDatabaseAction.h"
#include "../domain/WalErrors.h"
#include "../domain/WalLog.h"
#include "WalTestSupport.h"

#include <gtest/gtest.h>

TEST(RecoverDatabaseActionTest, WritesOnlyTheNewestImageOfEachPage) {
  InMemoryLogStorage storage;
  WalLog log(storage);
  log.append(PageImage(5, 0xA0));
  log.append(PageImage(7, 0xC0));
  log.flushThrough(log.append(PageImage(5, 0xB0)));
  InMemoryDatabasePages pages;

  const WalRecoveryResult result = RecoverDatabaseAction(log, pages).execute();

  EXPECT_EQ(result.recordsScanned, 3U);
  EXPECT_EQ(result.pagesWritten, 2U);
  EXPECT_EQ(result.pagesAlreadyCurrent, 0U);
  EXPECT_EQ(pages.writes.size(), 2U);
  EXPECT_EQ(pages.pages.at(5), FilledPage(0xB0));
  EXPECT_EQ(pages.pages.at(7), FilledPage(0xC0));
}

TEST(RecoverDatabaseActionTest, RestoresAPageWhoseDiskVersionIsOlder) {
  InMemoryLogStorage storage;
  WalLog log(storage);
  log.append(PageImage(5, 0xA0));
  log.flushThrough(log.append(PageImage(5, 0xB0)));
  InMemoryDatabasePages pages;
  pages.pages[5] = FilledPage(0xA0);

  const WalRecoveryResult result = RecoverDatabaseAction(log, pages).execute();

  EXPECT_EQ(result.pagesWritten, 1U);
  EXPECT_EQ(pages.pages.at(5), FilledPage(0xB0));
}

TEST(RecoverDatabaseActionTest, RerunningRecoveryAppliesNothingTwice) {
  InMemoryLogStorage storage;
  WalLog log(storage);
  log.append(PageImage(1, 0x11));
  log.flushThrough(log.append(PageImage(2, 0x22)));
  InMemoryDatabasePages pages;
  RecoverDatabaseAction recover(log, pages);

  recover.execute();
  const WalRecoveryResult second = recover.execute();

  EXPECT_EQ(second.pagesWritten, 0U);
  EXPECT_EQ(second.pagesAlreadyCurrent, 2U);
  EXPECT_EQ(pages.writes.size(), 2U);
  EXPECT_EQ(pages.pages.at(1), FilledPage(0x11));
  EXPECT_EQ(pages.pages.at(2), FilledPage(0x22));
}

TEST(RecoverDatabaseActionTest, RecoveryAfterACrashDuringRecoveryConverges) {
  InMemoryLogStorage storage;
  {
    WalLog log(storage);
    log.append(PageImage(1, 0x11));
    log.flushThrough(log.append(PageImage(2, 0x22)));
  }
  // Only page 1 was restored before the crash.
  InMemoryDatabasePages pages;
  pages.pages[1] = FilledPage(0x11);

  WalLog reopened(storage);
  const WalRecoveryResult result =
      RecoverDatabaseAction(reopened, pages).execute();

  EXPECT_EQ(result.pagesWritten, 1U);
  EXPECT_EQ(result.pagesAlreadyCurrent, 1U);
  EXPECT_EQ(pages.pages.at(2), FilledPage(0x22));
}

TEST(RecoverDatabaseActionTest, IgnoresRecordsThatWereNeverDurable) {
  InMemoryLogStorage storage;
  {
    WalLog log(storage);
    log.flushThrough(log.append(PageImage(1, 0x11)));
    log.append(PageImage(2, 0x22));
  }
  storage.crash();
  InMemoryDatabasePages pages;

  WalLog reopened(storage);
  const WalRecoveryResult result =
      RecoverDatabaseAction(reopened, pages).execute();

  EXPECT_EQ(result.recordsScanned, 1U);
  EXPECT_EQ(pages.pages.count(2), 0U);
}

TEST(RecoverDatabaseActionTest, EmptyLogRestoresNothing) {
  InMemoryLogStorage storage;
  WalLog log(storage);
  InMemoryDatabasePages pages;

  const WalRecoveryResult result = RecoverDatabaseAction(log, pages).execute();

  EXPECT_EQ(result.recordsScanned, 0U);
  EXPECT_EQ(result.lastValidLsn, INVALID_LSN);
  EXPECT_TRUE(pages.writes.empty());
}

TEST(RecoverDatabaseActionTest, RefusesMidLogCorruptionWithoutWritingPages) {
  InMemoryLogStorage storage;
  Lsn first = INVALID_LSN;
  {
    WalLog log(storage);
    first = log.append(PageImage(1, 0x11));
    log.flushThrough(log.append(PageImage(2, 0x22)));
  }
  storage.bytes[first + 64] ^= std::byte{0x01};
  InMemoryDatabasePages pages;

  WalLog reopened(storage);
  EXPECT_THROW(RecoverDatabaseAction(reopened, pages).execute(),
               WalCorruptionError);
  EXPECT_TRUE(pages.writes.empty());
}
