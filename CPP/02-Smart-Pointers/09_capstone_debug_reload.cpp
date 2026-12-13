// Capstone, part 2 (debug): THE ASSISTANT'S PROGRAM, with planted bugs. I find and fix them, cold and unassisted.
// Build: g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined 09_capstone_debug_reload.cpp && ./a.out
//
// THE TASK
//   This program runs one reload of the topic's config problem: a factory, a worker that keeps the config it started
//   with, a status line and an admin page that watch it, an audit line per reload, and a small server (a manager and
//   one health checker). It compiles with 0 warnings. It has SIX planted bugs, every one an ownership bug from this
//   topic. open_fds() and DirCloser are correct and not part of the hunt.
//
//   For each bug: find it (when it crashes, gdb first: `bt` to the line, then the sanitizer report), name the
//   ownership mistake in one line, and fix it with the right tool for that part, not by deleting the feature.
//   Fix one, rerun, find the next: a sanitizer stops at the first report, so they show up one at a time.
//
// WHAT EACH PART MUST DO (the intended behaviour)
//   * The audit line is built in a buffer and written to a log file; both are released on every path.
//   * The worker keeps the config it started with alive across the reload, until worker.reset().
//   * The status line and the admin page must never keep a config alive. When theirs is gone, the status line prints
//     "status: config gone" and the admin page "admin: config reloaded, refresh".
//   * The server's manager and checker are destroyed when run_server_once() returns.
//
// DONE WHEN
//   * It prints, in this order: "reload alpha.internal -> beta.internal", "worker still uses alpha.internal",
//     "status: config gone", "admin: config reloaded, refresh", "server: disk checks gamma.internal", and finally
//     "fds at start S, at end S" with the same S twice.
//   * ASan/UBSan clean, no LeakSanitizer report, 0 warnings.
//   * FOUND: a numbered list below, one line per bug: where, the mistake, the fix. Then ask for the check.
//
// FOUND:
//
// log did not have a custom destructor to call counterpart for open
// line allocated an array, so char[] should be used so that unique_ptr's default destructor uses delete[]
// Both Manager and Checker were storing references as shared_ptr which results in a cycle.
// Will result in either a large recursive call in destructor or resources not getting released.
// Replaced with weak_ptr
// Same for admin_view and status_view
// worker_config() creates a shared_ptr on a raw pointer resource.
// This is valid ONLY if no one else owns the same raw pointer which isn't the case here.
// cfg already owns the same resource. 
// If both own the same resource separately, the first one to go out of scope deletes the resource.
// (This is why I had concerns calling worker.reset(), which normally clears raw resource. What if cfg also had ownership to this at the same point?)
// Access status_view and admin_view correctly after checking expiry
// 

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <dirent.h>
#include <fcntl.h>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <unistd.h>
#include <vector>

// ---- helper (correct; not part of the hunt) ----
struct DirCloser { void operator()(DIR* d) const { ::closedir(d); } };
int open_fds() {
    std::unique_ptr<DIR, DirCloser> dir(::opendir("/proc/self/fd"));
    if (!dir) throw std::runtime_error(std::strerror(errno));
    int n = 0;
    errno = 0;
    while (dirent* e = ::readdir(dir.get()))
        if (std::strcmp(e->d_name, ".") != 0 && std::strcmp(e->d_name, "..") != 0) ++n;
    if (errno != 0) throw std::runtime_error(std::strerror(errno));
    return n;
}

// ---- the config ----
struct Config {
    std::string host;
    int fd;
    Config(const std::string& h, const std::string& path) : host(h), fd(::open(path.c_str(), O_RDONLY)) {
        if (fd == -1) throw std::runtime_error(path + ": " + std::strerror(errno));
    }
    Config(const Config&) = delete;
    Config& operator=(const Config&) = delete;
    ~Config() { ::close(fd); }
};

std::unique_ptr<Config> load_config(const std::string& host) {
    return std::make_unique<Config>(host, "/dev/null");
}

struct CustomFileCloser {
    void operator() (FILE* ptr) {
        std::fclose(ptr);
    }
};

// ---- an audit line for every reload ----
void audit(const std::string& from, const std::string& to) {
    std::unique_ptr<char[]> line(new char[128]);
    std::snprintf(line.get(), 128, "reload %s -> %s", from.c_str(), to.c_str());
    std::unique_ptr<FILE, CustomFileCloser> log(std::fopen("/dev/null", "a"));
    if (log) std::fprintf(log.get(), "%s\n", line.get());
    std::cout << line.get() << "\n";
}

// ---- a worker keeps the config it started with, even across a reload ----
std::shared_ptr<Config> worker_config(const std::shared_ptr<Config>& active) {
    return std::shared_ptr<Config>(active);
}

// ---- the server: a manager and its health checkers ----
struct Checker;
struct Manager {
    std::shared_ptr<Config> current;
    std::vector<std::weak_ptr<Checker>> checkers;
};
struct Checker {
    std::string name;
    std::weak_ptr<Manager> manager;
};

void run_server_once() {
    auto manager = std::make_shared<Manager>();
    manager->current = load_config("gamma.internal");
    auto checker = std::make_shared<Checker>();
    checker->name = "disk";
    checker->manager = manager;
    manager->checkers.push_back(checker);
    std::cout << "server: " << checker->name << " checks " << manager->current->host << "\n";
}

int main() {
    const int fds_at_start = open_fds();

    std::shared_ptr<Config> cfg = load_config("alpha.internal");
    std::weak_ptr<Config> admin_view = cfg;          // the admin page: must never keep a config alive
    std::weak_ptr<Config> status_view = cfg;           // the status line: watches the config it was set up with

    std::shared_ptr<Config> worker = worker_config(cfg);
    audit(cfg->host, "beta.internal");
    cfg = load_config("beta.internal");
    std::cout << "worker still uses " << worker->host << "\n";
    worker.reset();                              // the worker finished its run

    auto status_view_shared = status_view.lock();
    std::cout << "status: " << (!status_view_shared.get() ? "config gone" : status_view_shared->host) << "\n";
    auto admin_view_shared = admin_view.lock();
    std::cout << "admin: " << (!admin_view_shared.get() ? "config reloaded, refresh" : admin_view_shared->host) << "\n";

    run_server_once();

    cfg.reset();
    std::cout << "fds at start " << fds_at_start << ", at end " << open_fds() << "\n";
}
