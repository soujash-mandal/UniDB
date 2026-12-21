#pragma once

#include <cstddef>
#include <cstdint>

// CRC-32C (Castagnoli, reflected polynomial 0x82F63B78).
std::uint32_t Crc32c(const std::byte *data, std::size_t size,
                     std::uint32_t seed = 0);
