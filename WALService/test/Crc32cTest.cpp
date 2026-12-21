#include "../domain/Crc32c.h"

#include <gtest/gtest.h>

#include <string>
#include <vector>

TEST(Crc32cTest, MatchesTheStandardCheckValue) {
  const std::string input = "123456789";
  std::vector<std::byte> bytes;
  for (const char character : input) {
    bytes.push_back(static_cast<std::byte>(character));
  }
  EXPECT_EQ(Crc32c(bytes.data(), bytes.size()), 0xE3069283U);
}

TEST(Crc32cTest, EmptyInputHasZeroChecksum) {
  EXPECT_EQ(Crc32c(nullptr, 0), 0U);
}

TEST(Crc32cTest, ChainingWithASeedEqualsOneShotChecksum) {
  const std::vector<std::byte> bytes = {std::byte{1}, std::byte{2},
                                        std::byte{3}, std::byte{4}};
  const std::uint32_t first = Crc32c(bytes.data(), 2);
  EXPECT_EQ(Crc32c(bytes.data() + 2, 2, first),
            Crc32c(bytes.data(), bytes.size()));
}
