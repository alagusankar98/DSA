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
//
// PREDICTION:
//
// ACTUAL:
