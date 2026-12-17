// tests/test_disk_manager.cpp
#include "../include/disk_manager.hpp"
#include "../include/page.hpp"

#include <cassert>
#include <cstdio>
#include <cstring>
#include <iostream>

int main() {
  const std::string db_path = "test_day1.db";
  std::remove(db_path.c_str()); // Start clean

  {
    storage::DiskManager dm(db_path);

    // 1. Allocate 3 pages (0, 1, 2)
    const storage::page_id_t p0 = dm.AllocatePage();
    const storage::page_id_t p1 = dm.AllocatePage();
    const storage::page_id_t p2 = dm.AllocatePage();
    assert(p0 == 0 && p1 == 1 && p2 == 2);

    // 2. Pack raw strings and integers into 4KB Page buffers
    storage::Page frame_a;
    storage::Page frame_b;

    const char *msg0 = "Page 0: Root Metadata Header";
    const char *msg2 = "Page 2: B+ Tree Leaf Node Payload";
    std::memcpy(frame_a.GetData(), msg0, std::strlen(msg0) + 1);
    std::memcpy(frame_b.GetData(), msg2, std::strlen(msg2) + 1);

    // Notice we write Page 0 and Page 2, skipping Page 1 (creates a sparse
    // hole!)
    dm.WritePage(p0, frame_a.GetData());
    dm.WritePage(p2, frame_b.GetData());

    // 3. Test reading back Page 1 (unwritten hole between Page 0 and Page 2)
    storage::Page read_frame;
    std::memset(read_frame.GetData(), 0xFF,
                storage::PAGE_SIZE); // Fill with garbage first
    dm.ReadPage(p1, read_frame.GetData());
    for (std::size_t i = 0; i < storage::PAGE_SIZE; ++i) {
      assert(read_frame.GetData()[i] == 0); // Must be cleanly zero-filled
    }

    // 4. Test DeallocatePage + AllocatePage reuse
    dm.DeallocatePage(p1);
    const storage::page_id_t reused = dm.AllocatePage();
    assert(reused == 1);
  } // dm goes out of scope here -> triggers fsync() and close()

  // 5. Re-open the existing database file from disk and verify persistence
  {
    storage::DiskManager dm_reopened(db_path);

    // Since Page 2 was written, file size is 3 * 4096 = 12,288 bytes.
    // Next brand-new page_id must automatically be 3!
    const storage::page_id_t p3 = dm_reopened.AllocatePage();
    assert(p3 == 3);

    storage::Page verify_p0;
    storage::Page verify_p2;
    dm_reopened.ReadPage(0, verify_p0.GetData());
    dm_reopened.ReadPage(2, verify_p2.GetData());

    assert(std::strcmp(verify_p0.GetData(), "Page 0: Root Metadata Header") ==
           0);
    assert(std::strcmp(verify_p2.GetData(),
                       "Page 2: B+ Tree Leaf Node Payload") == 0);
  }

  std::remove(db_path.c_str());
  std::cout << "[PASS] Day 1 DiskManager & 4KB Page persistence verified.\n";
  return 0;
}