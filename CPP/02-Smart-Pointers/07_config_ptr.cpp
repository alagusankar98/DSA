// [7] Stage 3: write it from scratch. A minimal shared owner for Config: the counter that fixed case (b). MY CODE below.
// Build: g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined 07_config_ptr.cpp && ./a.out
//
// THE PROBLEM (where I saw it)
//   [1] case b: a registry and a caller both freed the same Config -> double free. The drill's Q2: a reload replaced
//   main's config while a worker thread still used the old one -> dangling. std::shared_ptr fixed both by counting
//   owners: the last one frees. Now build that counter myself, for one type: ConfigPtr, which owns a Config.
//   (Not a template: templates are topic 9. Turning ConfigPtr into SharedPtr<T> later is a mechanical change.)
//
// CONFIG (write this first; it's RAII from topic 1)
//   struct Config holds a std::string host and an int fd, opened in its constructor with ::open("/dev/null", O_RDONLY)
//   and closed in its destructor. A Config must not be copyable (two copies would close one fd twice).
//
// CONFIGPTR: REQUIREMENTS
//   * ConfigPtr()                      : empty, owns nothing.
//   * ConfigPtr(Config* p)             : takes ownership of a Config created with new. p may be nullptr (then empty).
//   * copy constructor                 : the copy shares the same Config; one more owner.
//   * copy assignment                  : *this lets go of what it owned (freeing it if it was the last owner), then
//                                        shares the other's Config. Must be correct for a = a, and for two ConfigPtrs
//                                        that already share the same Config.
//   * destructor                       : one owner fewer; the last owner deletes the Config.
//   * Config* get() const              : the raw pointer, or nullptr when empty (for reading; doesn't own).
//   * long use_count() const           : how many ConfigPtrs share this Config; 0 when empty.
//   * void reset()                     : let go now (freeing if last) and become empty.
//   Where the count is stored, and how, is my decision. Not required: weak references, threads, moves, make_shared.
//
// FAILURE PATH (forced, deterministic)
//   Add a global bool fail_next_count_alloc. Wherever ConfigPtr allocates anything for its count, check the flag
//   first: if true, set it back to false and throw std::bad_alloc. The requirement: if ConfigPtr(Config* p) throws,
//   the Config it was given must not leak and its fd must be closed (the caller never got an owner, so it can't free it).
//
// CHECKS (main prints each; open_fds() is my capstone's helper, ideally now with a unique_ptr + closedir deleter)
//   Print open_fds() at the start; it must be the same number at the end.
//   a. Two owners (case b): make one, copy it into a std::vector<ConfigPtr> registry. Let the caller's copy go out of
//      scope: the Config is still alive (fd still open, use_count 1). registry.clear(): its fd is closed.
//   b. Reload: worker = cfg; then cfg = ConfigPtr(new Config(...)). Two Configs alive (one extra fd each), the old
//      one's use_count is 1 (the worker). The worker's copy goes: the old Config is freed, one fd fewer.
//   c. Self-assignment: a single owner, a = a. Still alive, use_count 1.
//   d. Same Config: b = a, then a = b again. use_count unchanged by the second assignment.
//   e. Empty ones: a default ConfigPtr, a copy of it, assigning it over a non-empty one (which releases), and reset()
//      on an empty one. No crash; use_count 0 where empty.
//   f. Forced failure: set fail_next_count_alloc, then try { ConfigPtr p(new Config(...)); } catch it. The fd count
//      must be back to what it was before the try.
//
// DONE WHEN
//   * a-f print as described, and the fd count at the end equals the start.
//   * Clean under ASan/UBSan (no leak report), 0 warnings with -Wall -Wextra.
//   * Then ask for the strict review.
//
// PREDICT BEFORE CODING (at most three):
//   Q1. Where does the count live, and why can't it be a plain `long count_` member of ConfigPtr?
//   Q2. In copy assignment, does *this let go of its old Config first, or take a share of the other's first?
//       Which order breaks a = a, and how exactly?
//   Q3. In f, the count's allocation throws inside the constructor. Who frees the Config, and why won't ~ConfigPtr do it?
//
// PREDICTION:
//
//
// ACTUAL:
//
