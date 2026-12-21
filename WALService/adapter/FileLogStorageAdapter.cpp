#include "FileLogStorageAdapter.h"

#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <filesystem>
#include <limits>
#include <stdexcept>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <utility>

namespace {
std::runtime_error SystemError(const std::string &message) {
  return std::runtime_error(message + ": " + std::strerror(errno));
}

off_t ToFileOffset(std::uint64_t offset) {
  if (offset > static_cast<std::uint64_t>(std::numeric_limits<off_t>::max())) {
    throw std::out_of_range("Log offset exceeds supported file range");
  }
  return static_cast<off_t>(offset);
}

void SyncDescriptor(int descriptor, const char *what) {
#ifdef __APPLE__
  if (::fcntl(descriptor, F_FULLFSYNC) == 0) {
    return;
  }
  // Some file systems do not support F_FULLFSYNC; fall back to fsync.
#endif
  if (::fsync(descriptor) != 0) {
    throw SystemError(std::string("Could not sync ") + what);
  }
}

// A newly created file's directory entry is durable only after the parent
// directory is synced.
void SyncParentDirectory(const std::string &filePath) {
  std::filesystem::path parent = std::filesystem::path(filePath).parent_path();
  if (parent.empty()) {
    parent = ".";
  }
  const int directory = ::open(parent.c_str(), O_RDONLY | O_CLOEXEC);
  if (directory < 0) {
    throw SystemError("Could not open WAL directory for sync");
  }
  try {
    SyncDescriptor(directory, "WAL directory");
  } catch (...) {
    ::close(directory);
    throw;
  }
  ::close(directory);
}
} // namespace

FileLogStorageAdapter::FileLogStorageAdapter(std::string path)
    : filePath(std::move(path)) {
  bool created = false;
  fileDescriptor =
      ::open(filePath.c_str(), O_RDWR | O_CREAT | O_EXCL | O_CLOEXEC, 0644);
  if (fileDescriptor >= 0) {
    created = true;
  } else if (errno == EEXIST) {
    // Never truncate an existing log here: it may hold records to recover.
    fileDescriptor = ::open(filePath.c_str(), O_RDWR | O_CLOEXEC);
  }
  if (fileDescriptor < 0) {
    throw SystemError("Could not open WAL storage file");
  }

  if (created) {
    try {
      SyncParentDirectory(filePath);
    } catch (...) {
      ::close(fileDescriptor);
      fileDescriptor = -1;
      throw;
    }
  }
}

FileLogStorageAdapter::~FileLogStorageAdapter() {
  if (fileDescriptor >= 0) {
    ::close(fileDescriptor);
  }
}

void FileLogStorageAdapter::writeAt(std::uint64_t offset,
                                    const std::vector<std::byte> &bytes) {
  std::size_t written = 0;
  while (written < bytes.size()) {
    const ssize_t result =
        ::pwrite(fileDescriptor, bytes.data() + written, bytes.size() - written,
                 ToFileOffset(offset + written));
    if (result < 0) {
      if (errno == EINTR) {
        continue;
      }
      throw SystemError("Could not write WAL bytes");
    }
    written += static_cast<std::size_t>(result);
  }
}

std::vector<std::byte> FileLogStorageAdapter::readAt(std::uint64_t offset,
                                                     std::size_t byteCount) {
  std::vector<std::byte> bytes(byteCount);
  std::size_t read = 0;
  while (read < byteCount) {
    const ssize_t result =
        ::pread(fileDescriptor, bytes.data() + read, byteCount - read,
                ToFileOffset(offset + read));
    if (result < 0) {
      if (errno == EINTR) {
        continue;
      }
      throw SystemError("Could not read WAL bytes");
    }
    if (result == 0) {
      throw std::runtime_error("Requested WAL bytes are not available");
    }
    read += static_cast<std::size_t>(result);
  }
  return bytes;
}

std::uint64_t FileLogStorageAdapter::size() {
  struct stat status{};
  if (::fstat(fileDescriptor, &status) != 0) {
    throw SystemError("Could not read WAL file size");
  }
  return static_cast<std::uint64_t>(status.st_size);
}

void FileLogStorageAdapter::truncate(std::uint64_t newSize) {
  while (::ftruncate(fileDescriptor, ToFileOffset(newSize)) != 0) {
    if (errno != EINTR) {
      throw SystemError("Could not truncate WAL file");
    }
  }
}

void FileLogStorageAdapter::sync() { SyncDescriptor(fileDescriptor, "WAL"); }
