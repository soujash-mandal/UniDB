#include "WalRecordCodec.h"

#include "Crc32c.h"
#include "WalErrors.h"

#include <array>
#include <stdexcept>

namespace {
constexpr std::array<char, 8> MAGIC = {'U', 'N', 'I', 'D', 'B', 'W', 'A', 'L'};

template <typename T>
void WriteLittleEndian(std::vector<std::byte> &bytes, std::size_t offset,
                       T value) {
  for (std::size_t index = 0; index < sizeof(T); ++index) {
    bytes[offset + index] = static_cast<std::byte>(
        (static_cast<std::uint64_t>(value) >> (8U * index)) & 0xFFU);
  }
}

template <typename T>
T ReadLittleEndian(const std::vector<std::byte> &bytes, std::size_t offset) {
  std::uint64_t value = 0;
  for (std::size_t index = 0; index < sizeof(T); ++index) {
    value |= static_cast<std::uint64_t>(bytes[offset + index]) << (8U * index);
  }
  return static_cast<T>(value);
}

std::uint32_t RecordChecksum(const std::vector<std::byte> &recordBytes) {
  const std::array<std::byte, 4> zeroField{};
  std::uint32_t crc = Crc32c(recordBytes.data(), WalFormat::CRC_FIELD_OFFSET);
  crc = Crc32c(zeroField.data(), zeroField.size(), crc);
  const std::size_t afterCrc = WalFormat::CRC_FIELD_OFFSET + zeroField.size();
  return Crc32c(recordBytes.data() + afterCrc, recordBytes.size() - afterCrc,
                crc);
}
} // namespace

std::vector<std::byte> EncodeWalFileHeader() {
  std::vector<std::byte> bytes(WalFormat::FILE_HEADER_SIZE);
  for (std::size_t index = 0; index < MAGIC.size(); ++index) {
    bytes[index] = static_cast<std::byte>(MAGIC[index]);
  }
  WriteLittleEndian<std::uint32_t>(bytes, 8, WalFormat::FORMAT_VERSION);
  WriteLittleEndian<std::uint32_t>(
      bytes, 12, static_cast<std::uint32_t>(WalFormat::FILE_HEADER_SIZE));
  WriteLittleEndian<std::uint32_t>(bytes, 16,
                                   static_cast<std::uint32_t>(WAL_PAGE_SIZE));
  WriteLittleEndian<std::uint32_t>(bytes, 20, Crc32c(bytes.data(), 20));
  return bytes;
}

void ValidateWalFileHeader(const std::vector<std::byte> &bytes) {
  if (bytes.size() != WalFormat::FILE_HEADER_SIZE) {
    throw WalCorruptionError(0, "WAL file header has the wrong size");
  }
  for (std::size_t index = 0; index < MAGIC.size(); ++index) {
    if (bytes[index] != static_cast<std::byte>(MAGIC[index])) {
      throw WalCorruptionError(0, "file is not a UniDB WAL");
    }
  }
  if (ReadLittleEndian<std::uint32_t>(bytes, 20) != Crc32c(bytes.data(), 20)) {
    throw WalCorruptionError(0, "WAL file header checksum mismatch");
  }
  if (ReadLittleEndian<std::uint32_t>(bytes, 8) != WalFormat::FORMAT_VERSION) {
    throw WalCorruptionError(0, "unsupported WAL format version");
  }
  if (ReadLittleEndian<std::uint32_t>(bytes, 12) !=
      WalFormat::FILE_HEADER_SIZE) {
    throw WalCorruptionError(0, "unexpected WAL file header size");
  }
  if (ReadLittleEndian<std::uint32_t>(bytes, 16) != WAL_PAGE_SIZE) {
    throw WalCorruptionError(0, "WAL page size does not match database");
  }
}

std::vector<std::byte> EncodeWalRecord(Lsn lsn, const WalRedoRecord &record) {
  if (lsn == INVALID_LSN) {
    throw std::invalid_argument("WAL record LSN must be valid");
  }
  if (record.pageImage.size() != WAL_PAGE_SIZE) {
    throw std::invalid_argument("WAL page image must be exactly one page");
  }

  std::vector<std::byte> bytes(WalFormat::PAGE_IMAGE_RECORD_SIZE);
  WriteLittleEndian<std::uint32_t>(
      bytes, 0, static_cast<std::uint32_t>(WalFormat::PAGE_IMAGE_RECORD_SIZE));
  WriteLittleEndian<std::uint16_t>(bytes, 4, WalFormat::PAGE_IMAGE_RECORD_TYPE);
  WriteLittleEndian<std::uint16_t>(bytes, 6, 0);
  WriteLittleEndian<std::uint64_t>(bytes, 8, lsn);
  WriteLittleEndian<std::uint32_t>(bytes, 16, record.pageId);
  WriteLittleEndian<std::uint32_t>(bytes, 20,
                                   static_cast<std::uint32_t>(WAL_PAGE_SIZE));
  WriteLittleEndian<std::uint32_t>(bytes, 28, 0);
  for (std::size_t index = 0; index < WAL_PAGE_SIZE; ++index) {
    bytes[WalFormat::RECORD_HEADER_SIZE + index] = record.pageImage[index];
  }
  WriteLittleEndian<std::uint32_t>(bytes, WalFormat::CRC_FIELD_OFFSET,
                                   RecordChecksum(bytes));
  return bytes;
}

std::optional<WalRecordHeader>
DecodeWalRecordHeader(const std::vector<std::byte> &bytes, Lsn expectedLsn) {
  if (bytes.size() < WalFormat::RECORD_HEADER_SIZE) {
    return std::nullopt;
  }

  WalRecordHeader header;
  header.totalLength = ReadLittleEndian<std::uint32_t>(bytes, 0);
  header.recordType = ReadLittleEndian<std::uint16_t>(bytes, 4);
  const auto reserved = ReadLittleEndian<std::uint16_t>(bytes, 6);
  header.lsn = ReadLittleEndian<std::uint64_t>(bytes, 8);
  header.pageId = ReadLittleEndian<std::uint32_t>(bytes, 16);
  header.payloadLength = ReadLittleEndian<std::uint32_t>(bytes, 20);
  header.checksum =
      ReadLittleEndian<std::uint32_t>(bytes, WalFormat::CRC_FIELD_OFFSET);
  const auto reservedTail = ReadLittleEndian<std::uint32_t>(bytes, 28);

  if (header.recordType != WalFormat::PAGE_IMAGE_RECORD_TYPE || reserved != 0 ||
      reservedTail != 0 || header.payloadLength != WAL_PAGE_SIZE ||
      header.totalLength != WalFormat::PAGE_IMAGE_RECORD_SIZE ||
      header.lsn != expectedLsn || header.lsn == INVALID_LSN) {
    return std::nullopt;
  }
  return header;
}

bool WalRecordChecksumMatches(const std::vector<std::byte> &recordBytes) {
  if (recordBytes.size() < WalFormat::RECORD_HEADER_SIZE) {
    return false;
  }
  return ReadLittleEndian<std::uint32_t>(recordBytes,
                                         WalFormat::CRC_FIELD_OFFSET) ==
         RecordChecksum(recordBytes);
}

WalRedoRecord
DecodeWalRecordPayload(const WalRecordHeader &header,
                       const std::vector<std::byte> &recordBytes) {
  if (recordBytes.size() != header.totalLength) {
    throw std::invalid_argument("WAL record bytes do not match header length");
  }
  WalRedoRecord record;
  record.pageId = header.pageId;
  record.pageImage.assign(recordBytes.begin() + WalFormat::RECORD_HEADER_SIZE,
                          recordBytes.end());
  return record;
}
