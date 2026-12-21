#include "../adapter/FileLogStorageAdapter.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <stdexcept>
#include <vector>

namespace {
std::filesystem::path TestFile(const char *name) {
  return std::filesystem::temp_directory_path() / name;
}
} // namespace

TEST(FileLogStorageAdapterTest, WritesAndReadsBinaryBytesAtAnOffset) {
  const auto path = TestFile("unidb_wal_storage_binary_test.log");
  std::filesystem::remove(path);

  {
    FileLogStorageAdapter storage(path.string());
    const std::vector<std::byte> expected = {std::byte{0x00}, std::byte{0x7f},
                                             std::byte{0x80}, std::byte{0xff}};
    storage.writeAt(11, expected);
    storage.sync();

    EXPECT_EQ(storage.readAt(11, expected.size()), expected);
  }

  std::filesystem::remove(path);
}

TEST(FileLogStorageAdapterTest, KeepsWritesAtDifferentOffsetsIndependent) {
  const auto path = TestFile("unidb_wal_storage_offsets_test.log");
  std::filesystem::remove(path);

  {
    FileLogStorageAdapter storage(path.string());
    const std::vector<std::byte> first = {std::byte{'A'}, std::byte{'B'}};
    const std::vector<std::byte> second = {std::byte{'X'}};

    storage.writeAt(0, first);
    storage.writeAt(8, second);
    storage.sync();

    EXPECT_EQ(storage.readAt(0, 2), first);
    EXPECT_EQ(storage.readAt(8, 1), second);
  }

  std::filesystem::remove(path);
}

TEST(FileLogStorageAdapterTest, RejectsReadsBeyondTheAvailableFileBytes) {
  const auto path = TestFile("unidb_wal_storage_short_read_test.log");
  std::filesystem::remove(path);

  {
    FileLogStorageAdapter storage(path.string());
    const std::vector<std::byte> bytes = {std::byte{0x01}};
    storage.writeAt(0, bytes);
    storage.sync();

    EXPECT_THROW(storage.readAt(0, 2), std::runtime_error);
  }

  std::filesystem::remove(path);
}

TEST(FileLogStorageAdapterTest, PreservesBytesWhenReopened) {
  const auto path = TestFile("unidb_wal_storage_reopen_test.log");
  std::filesystem::remove(path);

  const std::vector<std::byte> expected = {std::byte{0x10}, std::byte{0x20},
                                           std::byte{0x30}};

  {
    FileLogStorageAdapter storage(path.string());
    storage.writeAt(4, expected);
    storage.sync();
  }

  {
    FileLogStorageAdapter storage(path.string());
    EXPECT_EQ(storage.readAt(4, expected.size()), expected);
  }

  std::filesystem::remove(path);
}

TEST(FileLogStorageAdapterTest, EmptyReadAndWriteAreNoOps) {
  const auto path = TestFile("unidb_wal_storage_empty_test.log");
  std::filesystem::remove(path);

  {
    FileLogStorageAdapter storage(path.string());
    const std::vector<std::byte> empty;

    EXPECT_NO_THROW(storage.writeAt(0, empty));
    EXPECT_TRUE(storage.readAt(0, 0).empty());
  }

  std::filesystem::remove(path);
}

TEST(FileLogStorageAdapterTest, ReportsSizeAndTruncatesWithoutChangingPrefix) {
  const auto path = TestFile("unidb_wal_storage_truncate_test.log");
  std::filesystem::remove(path);

  {
    FileLogStorageAdapter storage(path.string());
    const std::vector<std::byte> bytes = {std::byte{1}, std::byte{2},
                                          std::byte{3}, std::byte{4}};
    storage.writeAt(0, bytes);
    EXPECT_EQ(storage.size(), 4U);

    storage.truncate(2);
    storage.sync();

    EXPECT_EQ(storage.size(), 2U);
    EXPECT_EQ(storage.readAt(0, 2),
              (std::vector<std::byte>{std::byte{1}, std::byte{2}}));
    EXPECT_THROW(storage.readAt(2, 1), std::runtime_error);
  }

  std::filesystem::remove(path);
}

TEST(FileLogStorageAdapterTest, OpeningAnExistingFileNeverTruncatesIt) {
  const auto path = TestFile("unidb_wal_storage_existing_test.log");
  std::filesystem::remove(path);
  const std::vector<std::byte> expected = {std::byte{9}, std::byte{8}};

  {
    FileLogStorageAdapter storage(path.string());
    storage.writeAt(0, expected);
    storage.sync();
  }
  {
    FileLogStorageAdapter storage(path.string());
    EXPECT_EQ(storage.size(), expected.size());
    EXPECT_EQ(storage.readAt(0, expected.size()), expected);
  }

  std::filesystem::remove(path);
}

TEST(FileLogStorageAdapterTest, SyncStillSucceedsAfterAHandledShortRead) {
  const auto path = TestFile("unidb_wal_storage_short_read_sync_test.log");
  std::filesystem::remove(path);

  {
    FileLogStorageAdapter storage(path.string());
    storage.writeAt(0, {std::byte{0x01}});
    EXPECT_THROW(storage.readAt(0, 2), std::runtime_error);
    EXPECT_NO_THROW(storage.sync());
    EXPECT_NO_THROW(storage.sync());
  }

  std::filesystem::remove(path);
}
