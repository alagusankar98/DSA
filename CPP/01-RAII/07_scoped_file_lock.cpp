// [7] A file-lock table + an adopting write guard (stage 3: strict review when done).
// Background: README §3 [2] (the original guard's audit). Write it fresh; don't paste the old project code.
//
// THE PROTOCOL (as the original server worked)
//   * LockFile RPC: a client asks for a file's lock. Granted if free, granted again if that client already holds
//     it, refused if another client holds it. Nothing is released here.
//   * StoreFile / DeleteFile RPC: runs only if the client holds the lock. The lock is released when this write
//     ends, on EVERY exit (success, error, exception, cancelled stream).
//   * So the lock outlives any one C++ scope: between the two RPCs its only owner is the table entry.
//
// TWO DIFFERENT LOCKS (don't merge them)
//   * The table's mutex protects the map's memory. Held for microseconds, inside each LockTable method.
//   * A FILE lock is a logical lease: a <file, client> entry. Held across RPCs. Never hold the table's mutex
//     for the length of a write.
//
// REQUIREMENTS
//   1. LockTable::try_acquire(file, client) returns one of three results: Granted, AlreadyYours, HeldByOther.
//   2. Lookups take a std::shared_lock, changes a std::unique_lock. Readers never use operator[].
//   3. WriteGuard(table, file, client), created at the start of a write, ADOPTS the lock (like
//      std::adopt_lock): its constructor checks that this client holds the lock (throws if not) and registers
//      itself as an active writer. Its destructor unregisters, and removes the entry only when no writer of
//      that file is left. (The same client can have two writes in flight: a direct write and a sync.)
//   4. WriteGuard can't be copied.
//   5. Out of scope: lease expiry for a client that crashes between the two RPCs (Concurrency track).
//
// DONE WHEN (single-threaded: simulate overlap with nested scopes)
//   a. A acquires; B's try_acquire -> HeldByOther. A again -> AlreadyYours.
//   b. A has two WriteGuards (nested). Inner ends -> B still HeldByOther. Outer ends -> B Granted.
//   c. A WriteGuard for B while A holds the lock -> throws, and A's lock is untouched.
//   d. A write that throws inside the guard's scope -> lock released.
//   e. Clean under ASan/UBSan, no warnings with -Wall -Wextra -Wdeprecated-copy-dtor.
//
// PREDICT (before running)
//   * For each of a-d, what does it print?
//   * If WriteGuard's constructor did "check the holder" and "count++" as two separate locked calls, what
//     could go wrong between them with real threads?
//
// PREDICTION:
//
// ACTUAL:
//
// Build: g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined 07_scoped_file_lock.cpp && ./a.out
#include <cstdio>
#include <mutex>
#include <shared_mutex>
#include <string>
#include <unordered_map>
#include <utility>




int main() {

    return 0;
}