#pragma once

#include "config.hpp"
#include <mutex>
#include <string>
#include <vector>

namespace storage {

class DiskManager {
public:
  explicit DiskManager(const std::string &db_file);
  ~DiskManager();

  // Disable copying (we own a raw Linux file descriptor!)
  DiskManager(const DiskManager &) = delete;
  DiskManager &operator=(const DiskManager &) = delete;

  // Read a 4KB page from disk into the caller's 4096-byte buffer
  void ReadPage(page_id_t page_id, char *page_data);

  // Write a 4KB page from the caller's 4096-byte buffer to disk
  void WritePage(page_id_t page_id, const char *page_data);

  // Hand out the next available page_id (reuses freed pages first, otherwise
  // increments next_page_id_)
  page_id_t AllocatePage();

  // Mark a page_id as free so future AllocatePage() calls can reuse its 4KB
  // slot on disk
  void DeallocatePage(page_id_t page_id);

  // Force OS kernel page cache to flush to physical NVMe flash
  void Flush();

private:
  int db_fd_{-1};
  page_id_t next_page_id_{0};
  std::vector<page_id_t> free_pages_;
  std::mutex alloc_latch_; // Protects next_page_id_ and free_pages_
};

} // namespace storage