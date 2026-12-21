#pragma once

#include <cstdint>
#include <stdexcept>
#include <string>

// A WAL region that must hold valid records does not. Recovery refuses to
// continue rather than skip records that may have been acknowledged durable.
class WalCorruptionError : public std::runtime_error {
public:
  WalCorruptionError(std::uint64_t offset, const std::string &reason)
      : std::runtime_error("WAL corruption at offset " +
                           std::to_string(offset) + ": " + reason),
        offset(offset) {}

  std::uint64_t corruptOffset() const { return offset; }

private:
  std::uint64_t offset;
};

// A previous write or sync failed. The on-disk state of unsynced bytes is
// unknown, so the log stops accepting work until the process restarts and
// recovery re-establishes a valid end of log.
class WalUnavailableError : public std::runtime_error {
public:
  using std::runtime_error::runtime_error;
};
