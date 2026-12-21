#pragma once

#include "WalRecord.h"
#include "WalTypes.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

// On-disk WAL format, version 1. All integers are little-endian.
//
// File header (24 bytes, at offset 0):
//   [0, 8)   magic "UNIDBWAL"
//   [8, 12)  format version (1)
//   [12, 16) header size (24)
//   [16, 20) database page size (8192)
//   [20, 24) CRC-32C of bytes [0, 20)
//
// Record (32-byte header + payload, at offset == its LSN):
//   [0, 4)   total record length (header + payload)
//   [4, 6)   record type (1 = full page after-image)
//   [6, 8)   reserved, 0
//   [8, 16)  LSN (must equal the record's file offset)
//   [16, 20) page ID
//   [20, 24) payload length (database page size)
//   [24, 28) CRC-32C of the whole record with this field set to 0
//   [28, 32) reserved, 0
namespace WalFormat {
inline constexpr std::uint32_t FORMAT_VERSION = 1;
inline constexpr std::size_t FILE_HEADER_SIZE = 24;
inline constexpr std::size_t RECORD_HEADER_SIZE = 32;
inline constexpr std::uint16_t PAGE_IMAGE_RECORD_TYPE = 1;
inline constexpr std::size_t PAGE_IMAGE_RECORD_SIZE =
    RECORD_HEADER_SIZE + WAL_PAGE_SIZE;
inline constexpr std::size_t CRC_FIELD_OFFSET = 24;
} // namespace WalFormat

struct WalRecordHeader {
  std::uint32_t totalLength = 0;
  std::uint16_t recordType = 0;
  Lsn lsn = INVALID_LSN;
  WalPageId pageId = 0;
  std::uint32_t payloadLength = 0;
  std::uint32_t checksum = 0;
};

std::vector<std::byte> EncodeWalFileHeader();

// Throws WalCorruptionError if bytes are not a version-1 UniDB WAL header for
// WAL_PAGE_SIZE pages.
void ValidateWalFileHeader(const std::vector<std::byte> &bytes);

// Throws std::invalid_argument if the record is not a well-formed REDO record.
std::vector<std::byte> EncodeWalRecord(Lsn lsn, const WalRedoRecord &record);

// Returns the decoded header if it is structurally valid for a record that
// starts at expectedLsn; std::nullopt otherwise. Does not verify the checksum.
std::optional<WalRecordHeader>
DecodeWalRecordHeader(const std::vector<std::byte> &bytes, Lsn expectedLsn);

// True if the complete record bytes match the checksum in their header.
bool WalRecordChecksumMatches(const std::vector<std::byte> &recordBytes);

WalRedoRecord DecodeWalRecordPayload(const WalRecordHeader &header,
                                     const std::vector<std::byte> &recordBytes);
