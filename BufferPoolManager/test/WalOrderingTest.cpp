#include "../actions/FetchPageAction.h"
#include "../actions/FlushPageAction.h"
#include "../actions/LogModifiedPagesAction.h"
#include "../actions/NewPageAction.h"
#include "../actions/WritePageAction.h"
#include "PageLogTestSupport.h"

#include <gtest/gtest.h>

#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
class OrderingWritePagePort : public WritePagePort {
public:
  std::vector<std::string> *events = nullptr;
  int writeCount = 0;

  void writePage(BufferPoolPageId pageId, BufferPoolPage) override {
    ++writeCount;
    events->push_back("write:" + std::to_string(pageId));
  }
};

class OrderingReadPagePort : public ReadPagePort {
public:
  BufferPoolPage readDiskPage(BufferPoolPageId) override { return {}; }
};

class OrderingAllocatePagePort : public AllocatePagePort {
public:
  BufferPoolPageId nextPageId = 50;
  BufferPoolPageId allocatePage() override { return nextPageId++; }
};

class OrderingEvictionPolicy : public EvictionPolicy {
public:
  std::optional<EvictionPolicyPageId> victim;
  void RecordAccess(EvictionPolicyPageId) override {}
  void SetEvictable(EvictionPolicyPageId, bool) override {}
  std::optional<EvictionPolicyPageId> Evict() override { return victim; }
  void Remove(EvictionPolicyPageId) override {}
};

BufferPoolPage PageStartingWith(char firstByte) {
  BufferPoolPage page;
  page.data()[0] = firstByte;
  return page;
}

// Puts a resident page in frame 0 whose bytes changed since they were logged.
void OccupyModifiedFrame(BufferPool &pool, BufferPoolPageId pageId,
                         char firstByte) {
  Frame &frame = pool.getFrame(0);
  frame.setPage(PageStartingWith(firstByte));
  frame.setPageId(pageId);
  frame.setOccupied(true);
  frame.setDirty(true);
}

struct OrderingFixture {
  std::vector<std::string> events;
  RecordingPageLogPort pageLog;
  OrderingWritePagePort writePort;

  OrderingFixture() {
    pageLog.events = &events;
    writePort.events = &events;
  }
};
} // namespace

TEST(WalOrderingTest, FlushWritesAPageOnlyAfterItsImageIsDurable) {
  BufferPool pool(1);
  OrderingFixture fixture;
  OccupyModifiedFrame(pool, 12, 'M');
  FlushPageAction flush(pool, fixture.writePort, fixture.pageLog);

  flush.execute(12);

  EXPECT_EQ(fixture.events,
            (std::vector<std::string>{"log:12", "flush:100", "write:12"}));
  ASSERT_EQ(fixture.pageLog.images.size(), 1U);
  EXPECT_EQ(fixture.pageLog.images[0].firstByte, 'M');
  EXPECT_EQ(pool.getFrame(0).getPageLsn(), 100U);
  EXPECT_FALSE(pool.getFrame(0).needsLogging());
}

TEST(WalOrderingTest, UnchangedLoggedPageIsNotLoggedAgain) {
  BufferPool pool(1);
  OrderingFixture fixture;
  OccupyModifiedFrame(pool, 12, 'M');
  FlushPageAction flush(pool, fixture.writePort, fixture.pageLog);

  flush.execute(12);
  flush.execute(12);

  EXPECT_EQ(fixture.pageLog.images.size(), 1U);
  EXPECT_EQ(fixture.writePort.writeCount, 2);
}

TEST(WalOrderingTest, RewrittenPageNeedsANewImageBeforeItsNextWrite) {
  BufferPool pool(1);
  OrderingFixture fixture;
  OccupyModifiedFrame(pool, 12, 'A');
  FlushPageAction flush(pool, fixture.writePort, fixture.pageLog);
  WritePageAction write(pool);

  flush.execute(12);
  write.execute(12, PageStartingWith('B'));
  EXPECT_TRUE(pool.getFrame(0).needsLogging());
  flush.execute(12);

  ASSERT_EQ(fixture.pageLog.images.size(), 2U);
  EXPECT_EQ(fixture.pageLog.images[1].firstByte, 'B');
  EXPECT_EQ(fixture.events.back(), "write:12");
  EXPECT_EQ(fixture.events[fixture.events.size() - 2], "flush:110");
}

TEST(WalOrderingTest, EvictionForFetchWritesDirtyVictimAfterItsImage) {
  BufferPool pool(1);
  OrderingFixture fixture;
  OrderingReadPagePort readPort;
  OrderingEvictionPolicy policy;
  policy.victim = 12;
  OccupyModifiedFrame(pool, 12, 'V');
  FetchPageAction fetch(pool, readPort, fixture.writePort, fixture.pageLog,
                        policy);

  fetch.execute(13);

  EXPECT_EQ(fixture.events,
            (std::vector<std::string>{"log:12", "flush:100", "write:12"}));
  EXPECT_EQ(pool.getFrame(0).getPageId(), 13U);
  EXPECT_EQ(pool.getFrame(0).getPageLsn(), NO_PAGE_LSN);
  EXPECT_FALSE(pool.getFrame(0).needsLogging());
}

TEST(WalOrderingTest, EvictionForNewPageWritesDirtyVictimAfterItsImage) {
  BufferPool pool(1);
  OrderingFixture fixture;
  OrderingAllocatePagePort allocatePort;
  OrderingEvictionPolicy policy;
  policy.victim = 12;
  OccupyModifiedFrame(pool, 12, 'V');
  NewPageAction newPage(pool, allocatePort, fixture.writePort, fixture.pageLog,
                        policy);

  const BufferPoolPageId created = newPage.execute();

  EXPECT_EQ(fixture.events,
            (std::vector<std::string>{"log:12", "flush:100", "write:12"}));
  EXPECT_EQ(pool.getFrame(0).getPageId(), created);
  // A new page has never been logged and must be before it can be written.
  EXPECT_TRUE(pool.getFrame(0).needsLogging());
  EXPECT_EQ(pool.getFrame(0).getPageLsn(), NO_PAGE_LSN);
}

TEST(WalOrderingTest, CleanVictimIsReplacedWithoutLoggingOrWriting) {
  BufferPool pool(1);
  OrderingFixture fixture;
  OrderingReadPagePort readPort;
  OrderingEvictionPolicy policy;
  policy.victim = 12;
  Frame &frame = pool.getFrame(0);
  frame.setPageId(12);
  frame.setOccupied(true);
  FetchPageAction fetch(pool, readPort, fixture.writePort, fixture.pageLog,
                        policy);

  fetch.execute(13);

  EXPECT_TRUE(fixture.events.empty());
}

TEST(WalOrderingTest, LogFailurePreventsThePageWriteAndKeepsItDirty) {
  BufferPool pool(1);
  OrderingFixture fixture;
  fixture.pageLog.failLog = true;
  OccupyModifiedFrame(pool, 12, 'M');
  FlushPageAction flush(pool, fixture.writePort, fixture.pageLog);

  EXPECT_THROW(flush.execute(12), std::runtime_error);

  EXPECT_EQ(fixture.writePort.writeCount, 0);
  EXPECT_TRUE(pool.getFrame(0).isDirty());
  EXPECT_TRUE(pool.getFrame(0).needsLogging());
}

TEST(WalOrderingTest, LogFlushFailurePreventsEvictionWriteAndRestoresVictim) {
  BufferPool pool(1);
  OrderingFixture fixture;
  fixture.pageLog.failFlush = true;
  OrderingReadPagePort readPort;
  OrderingEvictionPolicy policy;
  policy.victim = 12;
  OccupyModifiedFrame(pool, 12, 'V');
  FetchPageAction fetch(pool, readPort, fixture.writePort, fixture.pageLog,
                        policy);

  EXPECT_THROW(fetch.execute(13), std::runtime_error);

  EXPECT_EQ(fixture.writePort.writeCount, 0);
  EXPECT_EQ(pool.getFrame(0).getPageId(), 12U);
  EXPECT_TRUE(pool.getFrame(0).isDirty());
  EXPECT_EQ(pool.getFrame(0).getPage().data()[0], 'V');
}

TEST(WalOrderingTest, LogModifiedPagesLogsEachChangedPageOnceAndSyncsOnce) {
  BufferPool pool(3);
  OrderingFixture fixture;
  for (uint32_t frameId = 0; frameId < 2; ++frameId) {
    Frame &frame = pool.getFrame(frameId);
    frame.setPage(PageStartingWith(static_cast<char>('a' + frameId)));
    frame.setPageId(20 + frameId);
    frame.setOccupied(true);
    frame.setDirty(true);
  }
  Frame &clean = pool.getFrame(2);
  clean.setPageId(30);
  clean.setOccupied(true);
  LogModifiedPagesAction logModified(pool, fixture.pageLog);

  const BufferPoolLsn durable = logModified.execute();

  EXPECT_EQ(fixture.events,
            (std::vector<std::string>{"log:20", "log:21", "flush:110"}));
  EXPECT_EQ(durable, 110U);
  EXPECT_EQ(fixture.writePort.writeCount, 0);
  EXPECT_TRUE(pool.getFrame(0).isDirty());

  logModified.execute();
  EXPECT_EQ(fixture.pageLog.images.size(), 2U);
}

TEST(WalOrderingTest, LogModifiedPagesWithNothingChangedDoesNotTouchTheLog) {
  BufferPool pool(1);
  OrderingFixture fixture;
  LogModifiedPagesAction logModified(pool, fixture.pageLog);

  EXPECT_EQ(logModified.execute(), NO_PAGE_LSN);
  EXPECT_TRUE(fixture.events.empty());
}
