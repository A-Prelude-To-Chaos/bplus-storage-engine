// include/page.hpp
#pragma once

#include "config.hpp"
#include <cstring>
#include <shared_mutex>

namespace storage {

class Page {
public:
  Page() { ResetMemory(); }
  ~Page() = default;

  // Disable copy (each Page represents a physical 4KB frame in RAM)
  Page(const Page &) = delete;
  Page &operator=(const Page &) = delete;

  // Raw pointer to the 4096-byte payload
  inline char *GetData() noexcept { return data_; }
  inline const char *GetData() const noexcept { return data_; }

  inline page_id_t GetPageId() const noexcept { return page_id_; }
  inline int GetPinCount() const noexcept { return pin_count_; }
  inline bool IsDirty() const noexcept { return is_dirty_; }

  // Reader-Writer Latch for Phase 3 (Multithreaded B+ Tree Latch Crabbing)
  inline void RLatch() { rwlatch_.lock_shared(); }
  inline void RUnlatch() { rwlatch_.unlock_shared(); }
  inline void WLatch() { rwlatch_.lock(); }
  inline void WUnlatch() { rwlatch_.unlock(); }

private:
  // Give BufferPoolManager direct access to frame metadata
  friend class BufferPoolManager;

  inline void ResetMemory() noexcept { std::memset(data_, 0, PAGE_SIZE); }

  alignas(64) char data_[PAGE_SIZE]{};
  page_id_t page_id_{INVALID_PAGE_ID};
  int pin_count_{0};
  bool is_dirty_{false};
  std::shared_mutex rwlatch_;
};

} // namespace storage