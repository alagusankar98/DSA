// Capstone, part 1 (build from scratch): config hot-reload, finished. Cold and unassisted. MY CODE below.
// Build: g++ -std=c++20 -Wall -Wextra -Werror -g -fsanitize=address,undefined 08_capstone_config_reload.cpp && ./a.out
//
// THE PROBLEM (where I saw it)
//   The running problem of this topic. [1]: a factory's config leaked, was freed twice, or dangled. [6] Q2: a reload
//   must not pull the config out from under a part that is still using it. [6] Q3: the admin page must never keep a
//   replaced config alive. [6] Q5 (revisited): on a reload, the components should be told, but the list of components
//   must not keep a removed one alive. Here all of it runs together in one program. No threads: a check that is
//   "in flight" during a reload is simulated by holding on to the config a checker gave out.
//
// THE PARTS (every type and every pointer choice is mine; the requirements say what each part needs, not how)
//   * Config: a host name and an fd opened on a path (use "/dev/null" for a good one). Not copyable. If the open
//     fails, the constructor throws. (Reuse [7]'s Config.)
//   * load_config(host, path): the factory. Builds one Config and hands it to the caller.
//   * HealthChecker: has a name and the config it checks against. It needs its config alive for as long as it uses
//     it. on_reload(new config) switches it to the new one and prints "<name>: now on <host>". config() hands out
//     the config it is currently on (a caller holding that = a check in flight). Keep a global count of live
//     HealthCheckers (constructor +1, destructor -1) so removal can be measured.
//   * ConfigManager: owns the current config. reload(host, path) loads a new one and makes it current, then tells
//     every registered checker that is still alive, and drops the entries of checkers that are gone.
//     register a checker; current(); and listener_count() (how many entries its list holds right now).
//       - the manager's list must not keep a checker alive, but must know when one is gone.
//       - if load_config throws, reload lets the exception reach the caller and changes nothing: same current
//         config, same list, no fd opened or lost.
//   * The server (main) owns the checkers. Removing a checker from the server must destroy it.
//   * The admin page shows the current host. It must never keep a replaced config alive, and must not crash when the
//     config it was showing is gone: then it prints "admin: config reloaded, refresh".
//
// CHECKS: main, step by step (open_fds() from [7]; S = open_fds() at the very start). Every reload below is
//   reload(host, "/dev/null") unless the path is given. The manager starts EMPTY: no config until the first reload
//   (current() is empty until then). "Print the admin page" = one line: "admin: <host>" if the config it was set to is
//   still alive, else "admin: config reloaded, refresh". After each step print the fd count (and the counts named).
//   a. Make the manager. reload("alpha"). Make checkers "disk" and "net" on the manager's current config (the server,
//      i.e. main, owns them) and register both. Set the admin page to the manager's current config. Print the admin
//      page -> "admin: alpha". Expect: fds S+1, listener_count 2, live checkers 2.
//   b. pinned = disk's config() (a check in flight; keep it in a variable that main can end later). reload("beta"):
//      both checkers print "now on beta". Print the admin page -> "admin: alpha" (still alive: pinned holds it).
//      Expect: fds S+2.
//   c. End the pin (let go of pinned). Print the admin page -> "admin: config reloaded, refresh". Expect: fds S+1
//      (alpha's fd closed exactly here). Then set the admin page to the new current config (beta), as a real page
//      does after a refresh.
//   d. The server removes "net" (main lets go of it). Expect: live checkers 1, listener_count still 2 (nothing has
//      looked at the list yet). reload("gamma"): only disk prints "now on gamma". Expect: listener_count 1, fds S+1.
//   e. reload("delta", "/no/such/file") inside try; catch it and print the message. Expect: current host still gamma,
//      listener_count 1, fds S+1.
//   f. Everything goes out of scope (put a-e in one inner scope, print after it). Expect: fds S.
//
// DONE WHEN
//   * a-f print as described; the fd count at the end equals S.
//   * ASan/UBSan clean and no LeakSanitizer report; 0 warnings with -Werror.
//   * Then ask for the strict review.
//
// PREDICT BEFORE CODING (at most three):
//   Q1. In b, right after reload("beta") with the pin held: what is alpha's use_count, who holds it, and why does
//       the admin page still show alpha though it holds nothing that keeps alpha alive?
//   Q2. In c, the admin page's pointer is the only thing left that refers to alpha. Is alpha's Config destroyed and
//       its fd closed at that moment? What memory (if any) stays allocated until the admin page lets go, and would
//       the answer change if load_config had built the Config with make_shared?
//   Q3. Why must the manager's list be weak? What would d show (live checkers, who prints "now on gamma") if it
//       held owning pointers? And what would leak if, on top of that, each checker kept an owning pointer to the
//       manager?
//
// PREDICTION:
//	Q1. Before reload, alpha's use count is 3 and after reload it is 1, tethered to our 'pinned'.
//  'adminPage' is a weak ptr to alpha's shared ptr which is still kept alive because of 'pinned'
//	Q2. Weak ptr references to shared ptr doesn't stop it from getting destroyed. ON reset of pinned,
//  alpha's shared_ptr is freed and its fd closed, even though its control block may be still alive till adminPage lets go.
//	Ooooh, I think since I use make_unique and promote to shared_ptr later, control block also goes unlike make_shared?
//  Q3: If Manager's list is shared, it will keep all the configs alive itself instead of letting them expire on new reloads.
//  No idea
//
// ACTUAL: (filled in by the assistant, Dec 13; final version: -Werror clean, ASan/UBSan/LSan clean, also clean under
//   -D_GLIBCXX_DEBUG, every check a-f as specified, fds 4 at start and end)
//   Q1 right: alpha's count is 3 at a (manager, disk, net), 4 once pinned copies it, 1 after reload("beta"). The admin
//      page's weak_ptr adds nothing; it sees alpha exactly as long as someone else keeps it alive.
//   Q2 half right: destroyed and fd closed at pinned.reset(), yes. But the control block stays in BOTH cases (the
//      weak_ptr needs it to answer "expired?"); what differs is the object's own bytes: freed at count 0 when the
//      Config was its own allocation (make_unique, then promoted), kept with the block until the last weak_ptr goes
//      under make_shared. Third time this point has come up ([4], [6] Q4).
//   Q3 wrong: the list holds checkers, not configs. An owning list keeps removed "net" alive (live 2, still notified,
//      list never shrinks). Checkers owning the manager on top of that = a cycle: nothing destroyed, LSan, fds end at
//      S+1. The same cycle was bug 6 of part 2, found and fixed the same day.
//   Review: (1) pruning erased with saved iterators: after the first erase they point one slot off; with c1 and c2
//   removed it dropped live c3 and kept dead c2 (count still "2"). Second round dropped erase's return value: right
//   output by luck, caught only by -D_GLIBCXX_DEBUG ("singular iterator"). Fixed: it = erase(it). (2) A copied
//   HealthChecker wrapped liveCount to 18446744073709551615: made non-copyable. (3) Unchecked lock()-> on the admin
//   page in a and b: one helper that locks once. (4) shared_ptr<const Config>, const member functions.

#include <iostream>
#include <memory>
#include <string>
#include <fcntl.h>
#include <unistd.h>
#include <filesystem>
#include <errno.h>
#include <string.h>
#include <dirent.h>
#include <cstring>
#include <cassert>
#include <vector>

struct CustomCloseDir {
    void operator() (DIR* dir) const {
        ::closedir(dir);
    }
};

int open_fds() {
    int fdCount = 0;
    std::string dirPath = "/proc/self/fd";
    std::unique_ptr<DIR, CustomCloseDir> dir(::opendir(dirPath.c_str()));
    if(dir.get()) {
        errno = 0;
        for(dirent* dirStruct = ::readdir(dir.get()); dirStruct != nullptr; errno = 0, dirStruct = ::readdir(dir.get())) {
            if(std::strcmp(dirStruct->d_name, ".") != 0 && std::strcmp(dirStruct->d_name, "..") != 0) {
                fdCount++;
            }
        }

        if(errno != 0) {
            throw std::runtime_error(strerror(errno));
        }
    } else {
        throw std::runtime_error(strerror(errno));
    }
    return fdCount;
}

struct Config {
        std::string m_hostName;
        int m_fd;

        Config(std::string_view name, const std::string& path) : m_hostName(name), m_fd(-1) {
            if(m_fd = ::open(path.c_str(), O_RDONLY); m_fd == -1) {
                throw std::runtime_error(strerror(errno));
            }
        }

        Config (const Config&) = delete;
        Config& operator=(const Config&) = delete;

        ~Config() {
            ::close(m_fd);
        }
};

std::unique_ptr<Config> load_config(std::string_view name, const std::string& pathName) {
    return std::make_unique<Config>(name, pathName);
}

std::size_t liveCount;
class HealthChecker {
    private:
        std::string m_name;
        std::shared_ptr<const Config> m_config;
    public:
        HealthChecker(std::string_view name, const std::shared_ptr<const Config>& configPtr) : m_name(name), m_config(configPtr) {
            liveCount++;
        }

        HealthChecker (const HealthChecker&) = delete;
        HealthChecker& operator=(const HealthChecker&) = delete;

        void on_reload(const std::shared_ptr<const Config>& configPtr) {
            m_config = configPtr;
            std::cout << m_name << " now on " << m_config->m_hostName << std::endl;
        }

        std::shared_ptr<const Config> config() const {
            return m_config;
        }

        ~HealthChecker() {
            liveCount--;
        }

};

class ConfigManager {
    private:
        std::shared_ptr<const Config> m_config;
        std::vector<std::weak_ptr<HealthChecker>> m_members;
    public:
        ConfigManager() {

        }

        void reload(std::string_view hostName, const std::string& pathName) {
            m_config = load_config(hostName, pathName);
            for(auto it = m_members.begin(); it != m_members.end();) {
                auto sharedMember = it->lock();
                if(!sharedMember.get()) {
                    // Expired
                    it = m_members.erase(it);
                } else {
                    sharedMember->on_reload(m_config);
                    it++;
                }
            }
        }

        std::shared_ptr<const Config> current() const {
            return m_config;
        }

        void register_checker(const std::shared_ptr<HealthChecker>& referenceConfig) {
            m_members.push_back(referenceConfig);
        }

        std::size_t listener_count() const {
            return m_members.size();
        }
};

void printWeakPtr(const std::weak_ptr<const Config>& adminPage) {
    std::shared_ptr<const Config> adminPageShared = adminPage.lock();
    std::cout << "admin : " << ((adminPageShared.get()) ? adminPageShared->m_hostName : "config reloaded, refresh") << std::endl;
}

int main() {
    const int fds_at_start = open_fds();
    {
        ConfigManager managerObj;
        assert(managerObj.current().get() == nullptr);
        managerObj.reload("alpha", "/dev/null");

        std::shared_ptr<HealthChecker> diskCheckerObj = std::make_shared<HealthChecker>("disk", managerObj.current());
        std::shared_ptr<HealthChecker> netCheckerObj = std::make_shared<HealthChecker>("net", managerObj.current());

        managerObj.register_checker(diskCheckerObj);
        managerObj.register_checker(netCheckerObj);

        std::weak_ptr<const Config> adminPage = managerObj.current();
        // std::cout << "admin : " << adminPage.lock()->m_hostName << std::endl;
        printWeakPtr(adminPage);
        assert(managerObj.listener_count() == 2);
        assert(liveCount == 2);

        auto pinned = diskCheckerObj->config(); // Keeps disk config alive
        managerObj.reload("beta", "/dev/null");

        // std::cout << "admin : " << adminPage.lock()->m_hostName << std::endl;
        printWeakPtr(adminPage);
        assert(open_fds() == (fds_at_start + 2));

        pinned.reset();
        // std::shared_ptr<const Config> adminPageShared = adminPage.lock();
        // std::cout << "admin : " << ((adminPageShared.get()) ? adminPageShared->m_hostName : "config reloaded, refresh") << std::endl;
        printWeakPtr(adminPage);
        assert(open_fds() == (fds_at_start + 1));

        adminPage = managerObj.current();

        netCheckerObj.reset();
        assert(liveCount == 1);
        assert(managerObj.listener_count() == 2);

        managerObj.reload("gamma", "/dev/null");
        assert(managerObj.listener_count() == 1);
        assert(open_fds() == (fds_at_start + 1));

        try {
            managerObj.reload("delta", "/no/such/file");
        } catch (const std::exception& ex) {
            std::cout << ex.what() << std::endl;
            std::cout << "manager host name : " << managerObj.current()->m_hostName << std::endl;
            assert(managerObj.listener_count() == 1);
            assert(open_fds() == (fds_at_start + 1));
        }
    }

    std::cout << "fds at start " << fds_at_start << ", at end " << open_fds() << "\n";
    assert(open_fds() == fds_at_start);
}