// [6] (optional, ~10 min) Can I tell that an iterator dangles?
//
// TASK
//   * std::set<std::string> with a few keys. Save an iterator to one key with find().
//   * Erase that key BY VALUE (as "someone else" would), then call erase(it) with the saved iterator.
//   * Build and run it three ways:
//       1. no extra flags:            g++ -std=c++20 -g 06_stale_iterator.cpp && ./a.out
//       2. AddressSanitizer:          add -fsanitize=address
//       3. libstdc++ debug mode:      add -D_GLIBCXX_DEBUG
//
// PREDICT (before running): what happens in each of the three builds?
// 1. No extra flags: Nothing, I try to erase a pointer whose ownership was already relinquished
// 2. Address Sanitizer: Double free?
// 3. No idea
// ACTUAL:
// 1. Segmentation Fault
// 2. AddressSanitizer:DEADLYSIGNAL
// =================================================================
// ==81197==ERROR: AddressSanitizer: SEGV on unknown address 0x000000000000 (pc 0x7924300c6b05 bp 0x7fff40b74c40 sp 0x7fff40b74b98 T0)
// ==81197==The signal is caused by a READ memory access.
// ==81197==Hint: address points to the zero page.
// 3. /usr/include/c++/11/debug/safe_iterator.h:179:
// In function:
//     gnu_debug::_Safe_iterator<_Iterator, _Sequence,
//     _Category>::_Safe_iterator(const gnu_debug::_Safe_iterator<_Iterator,
//     _Sequence, _Category>&) [with _Iterator =
//     std::_Rb_tree_const_iterator<int>; _Sequence = std::debug::set<int>;
//     _Category = std::forward_iterator_tag]

// Error: attempt to copy-construct an iterator from a singular iterator.

// Objects involved in the operation:
//     iterator "this" @ 0x7ffeabb9a9e0 {
//       type = std::_Rb_tree_const_iterator<int> (constant iterator);
//       state = singular;
//     }
//     iterator "other" @ 0x7ffeabb9a990 {
//       type = std::_Rb_tree_const_iterator<int> (constant iterator);
//       state = singular;
//       references sequence with type 'std::debug::set<int, std::less<int>, std::allocator<int> >' @ 0x7ffeabb9ab80
//     }
// Aborted (core dumped)

#include <set>
// #include <iostream>
#include <vector>
#include <cassert>

int main(){
    std::vector<int> numVector{1,2,3,4,5,6};
    std::set<int> numSet(numVector.begin(), numVector.end());

    int keyToDelete = 3;
    auto savedKeyIterator = numSet.find(keyToDelete);
    numSet.insert(10);
    numSet.insert(-1);
    assert(*savedKeyIterator == keyToDelete); // Adding new keys to set does not affect earlier assigned node for 'keyToDelete' in numSet

    numSet.erase(keyToDelete);
    numSet.erase(savedKeyIterator);
}