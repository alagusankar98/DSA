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
// Act1 C-style, fail at step 1: mutex free keys=0
// Act1 C-style, fail at step 3:: mutex LOCKED keys=0
// Act2 RAII, fail at step 2: mutex free keys=0
// Act2 RAII, success: mutex free keys=1
//   caught: empty key
// Act2 RAII, add_key throws: mutex free keys=1
// Added key e manually : mutex free keys=2
// After registering e for manual key : mutex free keys=2
// ACTUAL:
// Act1 C-style, fail at step 1:          mutex free    keys=0
// Act1 C-style, fail at step 3:          mutex LOCKED  keys=0
// Act2 RAII, fail at step 2:             mutex free    keys=0
// Act2 RAII, success:                    mutex free    keys=1
//   caught: empty key
// Act2 RAII, add_key throws:             mutex free    keys=1
// Added key e manually :                 mutex free    keys=2
// After registering e for manual key :   mutex free    keys=2
// Build: g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined 05_lock_and_key_fixed.cpp && ./a.out

#include <cstdio>
#include <mutex>
#include <set>
#include <stdexcept>
#include <string>
#include <thread>

std::mutex g_mtx;
std::set<std::string> g_keys;

bool add_key(const std::string& k) {
    if (k.empty()) throw std::invalid_argument("empty key");
    auto [_, isSuccess] = g_keys.insert(k);
    return isSuccess;
}
bool step(int n, int failAt) { return n != failAt; }   // fake work that can fail

// ---- Act 1: the C way. Every failure path must undo by hand. ----
int register_c_style(const std::string& k, int failAt) {
    g_mtx.lock();
    add_key(k);
    if (!step(1, failAt)) { g_keys.erase(k); g_mtx.unlock(); return -1; }
    if (!step(2, failAt)) { g_keys.erase(k); g_mtx.unlock(); return -2; }
    if (!step(3, failAt)) { g_keys.erase(k);                 return -3; } // path 3 forgot one
    g_mtx.unlock();
    return 0;
}

class KeyGuard {
    private:
        std::string key;
        bool commitFlag;
        bool isInserted;
    public:
        KeyGuard(std::string_view key_) : key(key_), commitFlag(false) {
            isInserted = add_key(key);
        }

        KeyGuard (const KeyGuard&) = delete;
        KeyGuard& operator=(const KeyGuard&) = delete;

        void commit() {
            commitFlag = true;
        }

        ~KeyGuard() {
            if(!commitFlag && isInserted) g_keys.erase(key);
        }
};

struct LockAndKey {
    std::lock_guard<std::mutex> lockMutexVar;
    KeyGuard key;

    LockAndKey(std::string_view key_) : lockMutexVar(g_mtx), key(key_) {}
    void commit() {
        key.commit();
    }
};
int register_raii(const std::string& k, int failAt) {
    LockAndKey guard(k);
    if (!step(1, failAt)) return -1;
    if (!step(2, failAt)) return -2;
    if (!step(3, failAt)) return -3;
    guard.commit();
    return 0;                             // success
}

void report(const char* what) {
    bool free_now = false;                // ask from another thread, like a second client would
    std::thread([&] { free_now = g_mtx.try_lock(); if (free_now) g_mtx.unlock(); }).join();
    std::printf("%-38s mutex %-7s keys=%zu\n", what, free_now ? "free" : "LOCKED", g_keys.size());
}

int main() {
    register_c_style("a", 1);  report("Act1 C-style, fail at step 1:");
    register_c_style("b", 3);  report("Act1 C-style, fail at step 3:");
    g_mtx.unlock(); g_keys.clear();   // reset the damage

    register_raii("c", 2);     report("Act2 RAII, fail at step 2:");
    register_raii("d", 0);     report("Act2 RAII, success:");
    try { register_raii("", 0); } catch (const std::exception& e) { std::printf("  caught: %s\n", e.what()); }
    report("Act2 RAII, add_key throws:");

    add_key("e");   report("Added key e manually : ");
    register_raii("e", 3); report("After registering e for manual key : ");
}
