// [7] Rewrite ScopedFileLock + ThreadSafeMap (stage 3: strict review when done).
// The original and its bugs: 02_scoped_file_lock_audit.cpp and README §3 [2].
//
// REQUIREMENTS
//   1. The guard's constructor acquires the lock (calls insert). The caller never calls insert separately.
//   2. The guard knows whether it owns the key. A same-client re-acquire must not release early: either a
//      per-holder count or fail loudly. My choice; justify it in a comment.
//   3. Copying the guard does not compile. If I allow moves, the moved-from guard owns nothing.
//   4. get() takes a shared (reader) lock.
//   5. If another client holds the key, the constructor fails (throws). No waiting (that's the Concurrency track).
//
// DONE WHEN
//   * Both scenarios from 02 pass: B cannot take f.txt while A still holds it, and the std::move case does not
//     release twice.
//   * Clean under ASan/UBSan, and no warnings with -Wall -Wextra -Wdeprecated-copy-dtor.
//
// PREDICTION (for my two scenarios, before running):
//
// ACTUAL:
//
// Build: g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined 07_scoped_file_lock.cpp && ./a.out
