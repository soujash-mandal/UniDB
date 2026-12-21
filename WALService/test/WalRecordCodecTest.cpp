#include "../domain/WalRecordCodec.h"
#include "../domain/WalErrors.h"
#include "WalTestSupport.h"

#include <gtest/gtest.h>

#include <stdexcept>

TEST(WalRecordCodecTest, FileHeaderRoundTripsAndRejectsTampering) {
  const std::vector<std::byte> header = EncodeWalFileHeader();
  ASSERT_EQ(header.size(), WalFormat::FILE_HEADER_SIZE);
  EXPECT_NO_THROW(ValidateWalFileHeader(header));

  std::vector<std::byte> wrongMagic = header;
  wrongMagic[0] = std::byte{'X'};
  EXPECT_THROW(ValidateWalFileHeader(wrongMagic), WalCorruptionError);

  std::vector<std::byte> wrongVersion = header;
  wrongVersion[8] = std::byte{2};
  EXPECT_THROW(ValidateWalFileHeader(wrongVersion), WalCorruptionError);
}

TEST(WalRecordCodecTest, RecordRoundTripsThroughHeaderAndPayload) {
  const Lsn lsn = WalFormat::FILE_HEADER_SIZE;
  const WalRedoRecord record = PageImage(42, 0xAB);
  const std::vector<std::byte> bytes = EncodeWalRecord(lsn, record);
  ASSERT_EQ(bytes.size(), WalFormat::PAGE_IMAGE_RECORD_SIZE);

  const auto header = DecodeWalRecordHeader(bytes, lsn);
  ASSERT_TRUE(header.has_value());
  EXPECT_EQ(header->lsn, lsn);
  EXPECT_EQ(header->pageId, 42U);
  EXPECT_EQ(header->payloadLength, WAL_PAGE_SIZE);
  EXPECT_TRUE(WalRecordChecksumMatches(bytes));

  const WalRedoRecord decoded = DecodeWalRecordPayload(*header, bytes);
  EXPECT_EQ(decoded.pageId, record.pageId);
  EXPECT_EQ(decoded.pageImage, record.pageImage);
}

TEST(WalRecordCodecTest, ChecksumDetectsAnyFlippedByte) {
  const Lsn lsn = WalFormat::FILE_HEADER_SIZE;
  const std::vector<std::byte> bytes = EncodeWalRecord(lsn, PageImage(3, 7));
  for (const std::size_t offset :
       {std::size_t{0}, std::size_t{16}, std::size_t{40}, bytes.size() - 1}) {
    std::vector<std::byte> damaged = bytes;
    damaged[offset] ^= std::byte{0x01};
    EXPECT_FALSE(WalRecordChecksumMatches(damaged)) << "offset " << offset;
  }
}

TEST(WalRecordCodecTest, HeaderMustDescribeARecordAtItsOwnOffset) {
  const Lsn lsn = WalFormat::FILE_HEADER_SIZE;
  const std::vector<std::byte> bytes = EncodeWalRecord(lsn, PageImage(3, 7));
  EXPECT_FALSE(DecodeWalRecordHeader(bytes, lsn + 1).has_value());
  EXPECT_FALSE(
      DecodeWalRecordHeader(
          std::vector<std::byte>(bytes.begin(), bytes.begin() + 10), lsn)
          .has_value());
}

TEST(WalRecordCodecTest, RejectsMalformedRedoRecords) {
  EXPECT_THROW(EncodeWalRecord(INVALID_LSN, PageImage(1, 1)),
               std::invalid_argument);
  const WalRedoRecord tooShort{1, {std::byte{1}}};
  EXPECT_THROW(EncodeWalRecord(WalFormat::FILE_HEADER_SIZE, tooShort),
               std::invalid_argument);
}
