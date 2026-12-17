// src/disk_manager.cpp
#include "../include/disk_manager.hpp"

#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <stdexcept>
#include <sys/stat.h>
#include <unistd.h>

namespace storage {

DiskManager::DiskManager(const std::string &db_file) {
  // O_RDWR: Open for both reading and writing
  // O_CREAT: Create the file if it does not exist yet
  // 0644: Owner can read/write (6), group/others can read (4)
  db_fd_ = ::open(db_file.c_str(), O_RDWR | O_CREAT, 0644);
  if (db_fd_ < 0) {
    throw std::runtime_error("Failed to open database file '" + db_file +
                             "': " + std::strerror(errno));
  }

  // Inspect the existing file size on disk using fstat()
  struct stat stat_buf{};
  if (::fstat(db_fd_, &stat_buf) < 0) {
    ::close(db_fd_);
    throw std::runtime_error("Failed to fstat database file: " +
                             std::string(std::strerror(errno)));
  }

  // If the file already has 40,960 bytes on disk, pages 0..9 already exist,
  // so next_page_id_ starts at 10.
  next_page_id_ = static_cast<page_id_t>(stat_buf.st_size / PAGE_SIZE);
}

DiskManager::~DiskManager() {
  if (db_fd_ >= 0) {
    ::fsync(db_fd_);
    ::close(db_fd_);
  }
}

void DiskManager::ReadPage(page_id_t page_id, char *page_data) {
  if (page_id < 0) {
    throw std::invalid_argument("Cannot read negative page_id");
  }

  // 64-bit offset calculation to prevent 32-bit signed integer overflow past 2
  // GB
  const off_t offset = static_cast<off_t>(page_id) * PAGE_SIZE;

  std::size_t total_read = 0;
  while (total_read < PAGE_SIZE) {
    const ssize_t bytes_read =
        ::pread(db_fd_, page_data + total_read, PAGE_SIZE - total_read,
                offset + static_cast<off_t>(total_read));

    if (bytes_read < 0) {
      // If interrupted by a Linux signal (EINTR), retry immediately
      if (errno == EINTR) {
        continue;
      }
      throw std::runtime_error("I/O error during pread: " +
                               std::string(std::strerror(errno)));
    }

    if (bytes_read == 0) {
      // Hit EOF (e.g., page was allocated via AllocatePage() but never flushed
      // yet). Zero-fill the rest of the 4KB buffer so the caller gets clean
      // memory.
      std::memset(page_data + total_read, 0, PAGE_SIZE - total_read);
      break;
    }

    total_read += static_cast<std::size_t>(bytes_read);
  }
}

void DiskManager::WritePage(page_id_t page_id, const char *page_data) {
  if (page_id < 0) {
    throw std::invalid_argument("Cannot write negative page_id");
  }

  const off_t offset = static_cast<off_t>(page_id) * PAGE_SIZE;

  std::size_t total_written = 0;
  while (total_written < PAGE_SIZE) {
    const ssize_t bytes_written =
        ::pwrite(db_fd_, page_data + total_written, PAGE_SIZE - total_written,
                 offset + static_cast<off_t>(total_written));

    if (bytes_written < 0) {
      if (errno == EINTR) {
        continue;
      }
      throw std::runtime_error("I/O error during pwrite: " +
                               std::string(std::strerror(errno)));
    }

    total_written += static_cast<std::size_t>(bytes_written);
  }
}

page_id_t DiskManager::AllocatePage() {
  std::lock_guard<std::mutex> lock(alloc_latch_);
  if (!free_pages_.empty()) {
    const page_id_t reused_id = free_pages_.back();
    free_pages_.pop_back();
    return reused_id;
  }
  return next_page_id_++;
}

void DiskManager::DeallocatePage(page_id_t page_id) {
  if (page_id < 0) {
    return;
  }
  std::lock_guard<std::mutex> lock(alloc_latch_);
  free_pages_.push_back(page_id);
}

void DiskManager::Flush() {
  if (db_fd_ >= 0) {
    ::fsync(db_fd_);
  }
}

} // namespace storage