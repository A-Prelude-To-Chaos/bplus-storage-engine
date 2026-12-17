#pragma once

#include <cstddef>
#include <cstdint>

namespace storage {

constexpr std::size_t PAGE_SIZE = 4096; /// 4096 bytes is each page size

using page_id_t = std::int32_t; // just a 32 bit int

constexpr page_id_t INVALID_PAGE_ID =
    -1; /// -1 will represent an invalid page id

} // namespace storage