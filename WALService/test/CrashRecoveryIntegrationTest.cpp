#include "../../DatabaseStartup.h"
#include "../../container/container.h"
#include "../domain/WalErrors.h"
#include "../domain/WalRecordCodec.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <string>
#include <variant>

// These tests simulate a process crash by destroying the Container without
// calling flushDirtyPages(): the destructor writes nothing, so modified pages
// that were never evicted exist only in the WAL. The buffer pool is large
// enough that no page is evicted during a test.
namespace {
using QueryResult = QueryExecutionService::QueryExecutionResult;
using QueryError = QueryExecutionService::QueryExecutionError;
constexpr uint32_t NO_EVICTION_POOL_SIZE = 64;

class CrashRecoveryTest : public ::testing::Test {
protected:
  void SetUp() override {
    databasePath =
        std::filesystem::temp_directory_path() /
        (std::string("unidb_wal_crash_") +
         ::testing::UnitTest::GetInstance()->current_test_info()->name() +
         ".db");
    walPath = databasePath.string() + ".wal";
    std::filesystem::remove(databasePath);
    std::filesystem::remove(walPath);
  }

  void TearDown() override {
    std::filesystem::remove(databasePath);
    std::filesystem::remove(walPath);
  }

  static void Execute(Container &container, const std::string &sql,
                      bool commit = true) {
    const auto outcome = container.executeQueryAction().execute(sql);
    ASSERT_TRUE(std::holds_alternative<QueryResult>(outcome))
        << std::get<QueryError>(outcome).message;
    if (commit) {
      container.commitDurably();
    }
  }

  static std::vector<std::int64_t> SelectIds(Container &container) {
    const auto outcome =
        container.executeQueryAction().execute("SELECT * FROM items;");
    EXPECT_TRUE(std::holds_alternative<QueryResult>(outcome));
    std::vector<std::int64_t> ids;
    if (const auto *result = std::get_if<QueryResult>(&outcome)) {
      for (const auto &row : result->rows) {
        ids.push_back(std::get<std::int64_t>(row[0]));
      }
    }
    return ids;
  }

  // Creates the database, commits three rows, and crashes.
  void CommitThreeRowsThenCrash() {
    Container container(databasePath.string(), NO_EVICTION_POOL_SIZE,
                        EvictionPolicyType::FIFO);
    ASSERT_TRUE(DatabaseStartup::execute(container));
    Execute(container, "CREATE TABLE items (id INT, name TEXT);");
    Execute(container, "INSERT INTO items (id, name) VALUES (1, 'one');");
    Execute(container, "INSERT INTO items (id, name) VALUES (2, 'two');");
    Execute(container, "INSERT INTO items (id, name) VALUES (3, 'three');");
  }

  std::filesystem::path databasePath;
  std::string walPath;
};
} // namespace

TEST_F(CrashRecoveryTest, CommittedRowsSurviveACrashWithoutAPageFlush) {
  CommitThreeRowsThenCrash();

  Container reopened(databasePath.string(), NO_EVICTION_POOL_SIZE,
                     EvictionPolicyType::FIFO);
  const WalRecoveryResult first = reopened.recoverDatabaseAction().execute();
  // The committed pages were never written to the database file, so the WAL
  // is their only copy.
  EXPECT_GT(first.pagesWritten, 0U);
  EXPECT_EQ(first.tailState, WalTailState::Clean);

  // Recovery is idempotent: a second pass finds every page current.
  const WalRecoveryResult second = reopened.recoverDatabaseAction().execute();
  EXPECT_EQ(second.pagesWritten, 0U);
  EXPECT_EQ(second.pagesAlreadyCurrent,
            first.pagesWritten + first.pagesAlreadyCurrent);

  ASSERT_FALSE(DatabaseStartup::execute(reopened));
  EXPECT_EQ(SelectIds(reopened), (std::vector<std::int64_t>{1, 2, 3}));
}

TEST_F(CrashRecoveryTest, StatementThatWasNeverMadeDurableIsNotRecovered) {
  {
    Container container(databasePath.string(), NO_EVICTION_POOL_SIZE,
                        EvictionPolicyType::FIFO);
    ASSERT_TRUE(DatabaseStartup::execute(container));
    Execute(container, "CREATE TABLE items (id INT, name TEXT);");
    Execute(container, "INSERT INTO items (id, name) VALUES (1, 'one');");
    Execute(container, "INSERT INTO items (id, name) VALUES (2, 'two');",
            /*commit=*/false);
  }

  Container reopened(databasePath.string(), NO_EVICTION_POOL_SIZE,
                     EvictionPolicyType::FIFO);
  ASSERT_FALSE(DatabaseStartup::execute(reopened));
  EXPECT_EQ(SelectIds(reopened), (std::vector<std::int64_t>{1}));
}

TEST_F(CrashRecoveryTest, RecoveredDatabaseKeepsAcceptingDurableWrites) {
  CommitThreeRowsThenCrash();
  {
    Container reopened(databasePath.string(), NO_EVICTION_POOL_SIZE,
                       EvictionPolicyType::FIFO);
    ASSERT_FALSE(DatabaseStartup::execute(reopened));
    Execute(reopened, "INSERT INTO items (id, name) VALUES (4, 'four');");
  }

  Container again(databasePath.string(), NO_EVICTION_POOL_SIZE,
                  EvictionPolicyType::FIFO);
  ASSERT_FALSE(DatabaseStartup::execute(again));
  EXPECT_EQ(SelectIds(again), (std::vector<std::int64_t>{1, 2, 3, 4}));
}

TEST_F(CrashRecoveryTest, TornWalTailIsTruncatedAndCommittedRowsSurvive) {
  CommitThreeRowsThenCrash();
  const auto durableWalSize = std::filesystem::file_size(walPath);
  {
    std::ofstream wal(walPath, std::ios::binary | std::ios::app);
    const std::string partialRecord(100, '\x5A');
    wal.write(partialRecord.data(),
              static_cast<std::streamsize>(partialRecord.size()));
  }

  Container reopened(databasePath.string(), NO_EVICTION_POOL_SIZE,
                     EvictionPolicyType::FIFO);
  const WalRecoveryResult result = reopened.recoverDatabaseAction().execute();
  EXPECT_EQ(result.tailState, WalTailState::IncompleteTailTruncated);
  EXPECT_EQ(result.truncatedTailBytes, 100U);
  EXPECT_EQ(std::filesystem::file_size(walPath), durableWalSize);

  ASSERT_FALSE(DatabaseStartup::execute(reopened));
  EXPECT_EQ(SelectIds(reopened), (std::vector<std::int64_t>{1, 2, 3}));
}

TEST_F(CrashRecoveryTest, DamagedRecordInsideTheWalStopsStartup) {
  CommitThreeRowsThenCrash();
  {
    std::fstream wal(walPath, std::ios::binary | std::ios::in | std::ios::out);
    wal.seekp(static_cast<std::streamoff>(WalFormat::FILE_HEADER_SIZE + 100));
    wal.put('\x01');
  }

  Container reopened(databasePath.string(), NO_EVICTION_POOL_SIZE,
                     EvictionPolicyType::FIFO);
  EXPECT_THROW(DatabaseStartup::execute(reopened), WalCorruptionError);
}

TEST_F(CrashRecoveryTest, NewDatabaseNeverReplaysAnOrphanedWal) {
  CommitThreeRowsThenCrash();
  std::filesystem::remove(databasePath);

  Container fresh(databasePath.string(), NO_EVICTION_POOL_SIZE,
                  EvictionPolicyType::FIFO);
  ASSERT_TRUE(DatabaseStartup::execute(fresh));
  const auto outcome =
      fresh.executeQueryAction().execute("SELECT * FROM items;");
  EXPECT_TRUE(std::holds_alternative<QueryError>(outcome));
}
