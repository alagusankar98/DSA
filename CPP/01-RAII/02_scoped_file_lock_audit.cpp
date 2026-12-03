// [2] Audit of my old ScopedFileLock + ThreadSafeMap (gRPC file service), README §3 [2].
// The two classes are MY ORIGINAL CODE, unchanged apart from the method bodies being inlined.
// main() is THE ASSISTANT'S test harness: scenario 1 = same-client re-acquire, scenario 2 = std::move of a guard.
// Build: g++ -std=c++20 -Wall -Wextra -Wdeprecated-copy-dtor -g -fsanitize=address,undefined 02_scoped_file_lock_audit.cpp && ./a.out
//
// ACTUAL (Dec 3):
//   warning: implicitly-declared 'ScopedFileLock::ScopedFileLock(const ScopedFileLock&)' is deprecated
//            (only with -Wdeprecated-copy-dtor; -Wall -Wextra alone print 0 warnings)
//   A's 2nd acquire returned 1
//   A's inner guard gone, outer still alive: holder of f.txt = ''
//   B acquire while A still holds -> 1
//                                            holder of f.txt = 'B'      <- two writers on one file
//   g.txt holder after both guards died: ''                            <- the move was a copy: remove ran twice

#include <cstdio>
#include <mutex>
#include <shared_mutex>
#include <string>
#include <unordered_map>
#include <utility>
// --- my original classes ---
class ThreadSafeMap {
    std::unordered_map<std::string, std::string> map_;
    mutable std::shared_mutex map_mutex_;
public:
    std::string get(const std::string& key) const {
        std::unique_lock lock(map_mutex_);
        auto it = map_.find(key);
        return (it != map_.end()) ? it->second : "";
    }
    bool insert(const std::string& key, const std::string& value) {
        std::unique_lock lock(map_mutex_);
        if (auto it = map_.find(key); it != map_.end()) return it->second == value;
        map_.emplace(key, value);
        return true;
    }
    void remove(const std::string& key) { std::unique_lock lock(map_mutex_); map_.erase(key); }
};
class ScopedFileLock {
    ThreadSafeMap& map_;
    std::string key_;
public:
    ScopedFileLock(ThreadSafeMap& map, const std::string& key) : map_(map), key_(key) {}
    ~ScopedFileLock() { map_.remove(key_); }
};
// --- assistant test harness ---
ThreadSafeMap locks;
void show(const char* s) { std::printf("%-40s holder of f.txt = '%s'\n", s, locks.get("f.txt").c_str()); }

int main() {
    // Scenario 1: client A acquires twice (insert returns true: same value)
    bool ok1 = locks.insert("f.txt", "A");
    ScopedFileLock g1(locks, "f.txt");
    {
        bool ok2 = locks.insert("f.txt", "A");
        ScopedFileLock g2(locks, "f.txt");
        std::printf("A's 2nd acquire returned %d\n", ok2);
    }
    show("A's inner guard gone, outer still alive:");
    bool okB = locks.insert("f.txt", "B");
    std::printf("B acquire while A still holds -> %d\n", okB);
    show("");
    (void)ok1;

    // Scenario 2: a copy (or a 'move') of a guard
    locks.remove("f.txt");
    locks.insert("g.txt", "C");
    {
        ScopedFileLock a(locks, "g.txt");
        ScopedFileLock b = std::move(a);   // compiles? copies?
    }
    std::printf("g.txt holder after both guards died: '%s'\n", locks.get("g.txt").c_str());
}
