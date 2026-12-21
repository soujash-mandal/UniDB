#pragma once

#include <cstdint>

// LSN of the newest WAL image logged for a resident page. 0 means no image of
// the frame's current residency has been logged.
using BufferPoolLsn = uint64_t;
inline constexpr BufferPoolLsn NO_PAGE_LSN = 0;
