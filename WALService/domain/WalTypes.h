#pragma once

#include <cstddef>
#include <cstdint>

// Log sequence number. An LSN is the byte offset of a record's first byte in
// the WAL file, so LSNs are unique, strictly increasing, and seekable. LSN 0 is
// never a record (the file header occupies offset 0) and means "no record".
using Lsn = std::uint64_t;
inline constexpr Lsn INVALID_LSN = 0;

// WAL-owned database page identifier. Its width matches the database page ID
// used by the storage services; Container verifies the page size contract.
using WalPageId = std::uint32_t;

inline constexpr std::size_t WAL_PAGE_SIZE = 8192;
