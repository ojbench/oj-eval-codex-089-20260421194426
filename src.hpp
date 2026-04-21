// Buddy Allocator implementation for ACMOJ 2199
// - Minimal block size is a byte size, not an exponent.
// - Block sizes are min_block_size * 2^k.
// - Keep per-level free lists; allocate at minimal address; coalesce on free.

#ifndef SJTU_BUDDY_ALLOCATOR_HPP
#define SJTU_BUDDY_ALLOCATOR_HPP

#include <set>
#include <vector>

namespace sjtu {

class BuddyAllocator {
public:
  BuddyAllocator(int ram_size, int min_block_size) {
    ram_size_ = ram_size < 0 ? 0 : ram_size;
    min_block_size_ = min_block_size <= 0 ? 1 : min_block_size;

    int units = (min_block_size_ == 0) ? 0 : (ram_size_ / min_block_size_);
    if (units <= 0) {
      levels_ = 0;
    } else {
      levels_ = ilog2_floor(units);
      if ((1 << levels_) < units) ++levels_;
    }
    free_lists_.assign(levels_ + 1, {});
    if (levels_ >= 0) free_lists_[levels_].insert(0);
  }

  int malloc(int size) {
    if (!valid_size(size)) return -1;
    int need_level = level_for_size(size);
    if (need_level < 0 || need_level > levels_) return -1;

    int choose_level = -1;
    int best_addr = -1;
    for (int l = need_level; l <= levels_; ++l) {
      if (!free_lists_[l].empty()) {
        int cand = *free_lists_[l].begin();
        if (choose_level == -1 || cand < best_addr) {
          choose_level = l;
          best_addr = cand;
        }
      }
    }
    if (choose_level == -1) return -1;

    free_lists_[choose_level].erase(free_lists_[choose_level].begin());
    int base = best_addr;
    for (int l = choose_level; l > need_level; --l) {
      int half = size_of_level(l - 1);
      int right_buddy = base + half;
      free_lists_[l - 1].insert(right_buddy);
    }
    return base;
  }

  int malloc_at(int addr, int size) {
    if (!valid_size(size)) return -1;
    if (addr < 0 || addr >= ram_size_) return -1;
    int need_level = level_for_size(size);
    if (need_level < 0 || need_level > levels_) return -1;

    int blk_size = size_of_level(need_level);
    if ((addr % blk_size) != 0) return -1;
    if (addr + blk_size > ram_size_) return -1;

    int L_found = -1;
    int base = -1;
    for (int L = need_level; L <= levels_; ++L) {
      int sizeL = size_of_level(L);
      int baseL = (addr / sizeL) * sizeL;
      auto it = free_lists_[L].find(baseL);
      if (it != free_lists_[L].end()) {
        L_found = L;
        base = baseL;
        free_lists_[L].erase(it);
        break;
      }
    }
    if (L_found == -1) return -1;

    int cur_base = base;
    for (int L = L_found; L > need_level; --L) {
      int half = size_of_level(L - 1);
      int mid = cur_base + half;
      if (addr < mid) {
        free_lists_[L - 1].insert(mid);
      } else {
        free_lists_[L - 1].insert(cur_base);
        cur_base = mid;
      }
    }
    return cur_base == addr ? addr : -1;
  }

  void free_at(int addr, int size) {
    if (!valid_size(size)) return;
    if (addr < 0 || addr >= ram_size_) return;
    int lvl = level_for_size(size);
    if (lvl < 0 || lvl > levels_) return;

    int cur_addr = addr;
    int cur_level = lvl;
    for (; cur_level < levels_; ++cur_level) {
      int blk_size = size_of_level(cur_level);
      int buddy = cur_addr ^ blk_size;
      if ((buddy % blk_size) != 0) break;
      auto it = free_lists_[cur_level].find(buddy);
      if (it == free_lists_[cur_level].end()) break;
      free_lists_[cur_level].erase(it);
      if (buddy < cur_addr) cur_addr = buddy;
      // else keep cur_addr
    }
    free_lists_[cur_level].insert(cur_addr);
  }

private:
  int ram_size_ = 0;
  int min_block_size_ = 1;
  int levels_ = -1; // highest level index
  std::vector<std::set<int>> free_lists_;

  static int ilog2_floor(int x) {
    int r = -1;
    while (x > 0) { x >>= 1; ++r; }
    return r;
  }

  bool valid_size(int size) const {
    return size > 0 && min_block_size_ > 0;
  }

  int level_for_size(int size) const {
    int units = (size + min_block_size_ - 1) / min_block_size_;
    if (units <= 1) return 0;
    int l = 0, p = 1;
    while (p < units) { p <<= 1; ++l; }
    return l;
  }

  int size_of_level(int l) const { return min_block_size_ << l; }
};

} // namespace sjtu

#endif // SJTU_BUDDY_ALLOCATOR_HPP

