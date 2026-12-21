#include "Crc32c.h"

#include <array>

namespace {
constexpr std::uint32_t POLYNOMIAL = 0x82F63B78U;

constexpr std::array<std::uint32_t, 256> BuildTable() {
  std::array<std::uint32_t, 256> table{};
  for (std::uint32_t index = 0; index < table.size(); ++index) {
    std::uint32_t value = index;
    for (int bit = 0; bit < 8; ++bit) {
      value = (value & 1U) != 0U ? (value >> 1U) ^ POLYNOMIAL : value >> 1U;
    }
    table[index] = value;
  }
  return table;
}

constexpr std::array<std::uint32_t, 256> TABLE = BuildTable();
} // namespace

std::uint32_t Crc32c(const std::byte *data, std::size_t size,
                     std::uint32_t seed) {
  std::uint32_t crc = ~seed;
  for (std::size_t index = 0; index < size; ++index) {
    const auto byte = static_cast<std::uint32_t>(data[index]);
    crc = TABLE[(crc ^ byte) & 0xFFU] ^ (crc >> 8U);
  }
  return ~crc;
}
