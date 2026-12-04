// [2] Audit of my old file-lock guard from a gRPC file service, README §3 [2].
// NOT the original project code: a fresh re-creation of the same design and the same three bugs, with new names
// and structure (HolderTable = the resource -> holder table, ReleaseOnExit = the guard in the write handler).
// The design: a lock RPC claims a resource for a client; the write RPC that follows creates a guard that
// releases the claim on every exit. The guard acquires nothing itself.
// Build: g++ -std=c++20 -Wall -Wextra -Wdeprecated-copy-dtor -g -fsanitize=address,undefined 02_scoped_file_lock_audit.cpp && ./a.out
//
// ACTUAL (Dec 4, re-created version; same results as the original):
//   warning: implicitly-declared 'ReleaseOnExit::ReleaseOnExit(const ReleaseOnExit&)' is deprecated
//            (only with -Wdeprecated-copy-dtor; -Wall -Wextra alone print 0 warnings)
//   A's 2nd claim returned 1
//   A's inner guard gone, outer still alive:   holder of f.txt = ''
//   B claims while A still holds -> 1
//                                              holder of f.txt = 'B'    <- two writers on one file
//   g.txt holder after both guards died: ''                           <- the "move" was a copy: drop ran twice

#include <cstdio>
#include <map>
#include <optional>
#include <shared_mutex>
#include <mutex>
#include <string>
#include <utility>

// The bug pattern, re-created: a table of "resource -> holder", and a guard that only releases.
class HolderTable {
public:
    std::optional<std::string> holder(const std::string& res) const {
        std::lock_guard g(mu_);                                  // bug 3: exclusive lock for a pure read
        if (auto it = owners_.find(res); it != owners_.end()) return it->second;
        return std::nullopt;
    }
    bool claim(const std::string& res, const std::string& who) {
        std::lock_guard g(mu_);
        auto [it, fresh] = owners_.try_emplace(res, who);
        return fresh || it->second == who;                       // same holder again -> "granted" (no count)
    }
    void drop(const std::string& res) {
        std::lock_guard g(mu_);
        owners_.erase(res);
    }
private:
    mutable std::shared_mutex mu_;
    std::map<std::string, std::string> owners_;
};

// Acquires nothing; releases unconditionally; copy constructor left to the compiler.
struct ReleaseOnExit {
    HolderTable& table;
    std::string res;
    ~ReleaseOnExit() { table.drop(res); }
};

// --- test harness ---
HolderTable table;
void show(const char* label) {
    auto h = table.holder("f.txt");
    std::printf("%-42s holder of f.txt = '%s'\n", label, h ? h->c_str() : "");
}

int main() {
    // Scenario 1: client A claims twice (both succeed), so A ends up with two guards.
    table.claim("f.txt", "A");
    ReleaseOnExit outer{table, "f.txt"};
    {
        bool again = table.claim("f.txt", "A");
        ReleaseOnExit inner{table, "f.txt"};
        std::printf("A's 2nd claim returned %d\n", again);
    }
    show("A's inner guard gone, outer still alive:");
    std::printf("B claims while A still holds -> %d\n", table.claim("f.txt", "B"));
    show("");

    // Scenario 2: "moving" a guard.
    table.drop("f.txt");
    table.claim("g.txt", "C");
    {
        ReleaseOnExit a{table, "g.txt"};
        ReleaseOnExit b = std::move(a);   // no move constructor exists: this is a copy
    }                                     // both run drop("g.txt")
    auto g = table.holder("g.txt");
    std::printf("g.txt holder after both guards died: '%s'\n", g ? g->c_str() : "");
}
