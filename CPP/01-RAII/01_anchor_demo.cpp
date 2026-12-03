// [1] Anchor demo (stage 1). WRITTEN BY THE ASSISTANT, not me: the breaking demo for README §3 [1].
// Act 1: C-style cleanup, one failure path forgets unlock(). Act 2: naive RAII that locks + adds the key in its
// constructor, which shows trap (a) (constructor throws -> no destructor -> mutex stays locked) and trap (b)
// (the destructor rolls back a *successful* registration).
// Build: g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined 01_anchor_demo.cpp && ./a.out
//
// ACTUAL (Dec 3; my 6 predictions all matched, but I read line 4 as normal, see README):
//   Act1 C-style, fail at step 1:          mutex free    keys=0
//   Act1 C-style, fail at step 3:          mutex LOCKED  keys=0
//   Act2 RAII, fail at step 2:             mutex free    keys=0
//   Act2 RAII, success:                    mutex free    keys=0
//     caught: empty key
//   Act2 RAII, add_key throws:             mutex LOCKED  keys=0

#include <cstdio>
#include <mutex>
#include <set>
#include <stdexcept>
#include <string>
#include <thread>

std::mutex g_mtx;
std::set<std::string> g_keys;

void add_key(const std::string& k) {
    if (k.empty()) throw std::invalid_argument("empty key");
    g_keys.insert(k);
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

// ---- Act 2: naive RAII, "lock + add key in one constructor" ----
struct LockAndKey {
    std::string key;
    explicit LockAndKey(const std::string& k) : key(k) {
        g_mtx.lock();
        add_key(k);                       // may throw
    }
    ~LockAndKey() {
        g_keys.erase(key);
        g_mtx.unlock();
    }
};
int register_raii(const std::string& k, int failAt) {
    LockAndKey guard(k);
    if (!step(1, failAt)) return -1;
    if (!step(2, failAt)) return -2;
    if (!step(3, failAt)) return -3;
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
}
