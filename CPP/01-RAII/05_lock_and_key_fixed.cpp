// [5] Fix both traps from 01_anchor_demo.cpp.
//
// TASK
//   * Start from a copy of 01_anchor_demo.cpp. Keep Act 1, report() and main.
//   * Replace LockAndKey with:
//       - a std::lock_guard member, declared first;
//       - a key-guard member, declared second: my own small class that inserts the key, remembers whether IT
//         inserted it, rolls back in its destructor unless commit() was called, and cannot be copied.
//   * register_raii calls commit() just before "return 0".
//   * Extra case in main: insert "e" into g_keys by hand, then call register_raii("e", 2). It fails, but "e"
//     must still be there afterwards (the guard didn't add it, so it must not erase it).
//
// DONE WHEN
//   fail at step 2          -> mutex free, keys=0
//   success                 -> mutex free, keys=1
//   add_key("") throws      -> mutex FREE, keys unchanged
//   pre-existing "e" case   -> "e" still in the set
//
// PREDICTION:
//
// ACTUAL:
//
// Build: g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined 05_lock_and_key_fixed.cpp && ./a.out
