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
// Count lives in a separate block alloted on first successful constructor where uses passes *p to protect.
// Q1. This is necessary since count block is tied to the resource itself. Having a normal count will not work once
// I start copying like b = a;. At the line of copying b to a, resource *p is same, count should also be same.
// Further if I do c = b, count across all 3 a, b, c should be same so I don't accidentally delete the resource until
// all three a, b, c go out of scope
//
// Q2. *this should let go off its resource (decrement and check 0) before it copies the other resource, unless other is same as this.
// If I always released other, then a = a breaks. Another approach is to store other in a temporary.
// Swap this and temporary, while temporary deletes this at end
//
// Q3. Normally all members are RAII based, so they clean up even if constructor throws. But in this case, member is a raw pointer, so cleanup should be handled in constructor
// Either catch exception in constructor, delete raw pointer members and rethrow (or) make raw pointer members to be unique_ptr so they cleanup after themselves
// ACTUAL: (filled in by the assistant, Dec 10; final version: 0 warnings, ASan/UBSan clean, fds 4 at start and end)
//   Q1 right, on my own: a heap count every copy points to. A member count gives each copy its own number; when c
//      copies b there's no way to reach a's. First I pictured the count inside the "original" ConfigPtr, which the
//      copy constructor's const& couldn't update. But there is no original (in check a the first owner dies first),
//      and const protects an object's members, not what a pointer member points to.
//   Q2 right in the end (copy-and-swap: the share is taken before the old one is released, so a = a and two owners
//      of one Config need no special case), but the sentence names the wrong object: releasing *this* first is what
//      breaks a = a (the last owner deletes the Config and the count, then reads obj, which is itself). Before that,
//      the first version called `delete this`, which also frees the ConfigPtr's own memory (never new-ed).
//   Q3 half right, from a hint: the constructor frees p on the failure path and rethrows, because ~ConfigPtr never
//      runs for an object that was never fully built, and the caller has no variable holding p. The second option is
//      wrong as written: a unique_ptr *member* deletes when each ConfigPtr dies and can't be copied; the guard is a
//      *local* unique_ptr handed over with release(). libstdc++ does the try / delete / rethrow version by hand.
//   Bugs on the way (all measured): *p++ moving the pointer (3 places, -Wunused-value each time); a shared count of 0
//   for empties (use-after-free); postfix -- and `*c = (*c)++` cancelling each other for exactly two owners (leak at
//   one owner, double free at three); `- 1` never stored (fds 4 -> 7); an extra ++ after copy-and-swap (counts 3);
//   `cfg = new Config(...)` silently building a temporary owner (fixed with explicit); try/catch around ::open
//   (C functions don't throw: check -1). Fuzzed against std::shared_ptr, 2000 x 60 random steps: every use_count matched.

#include <iostream>
#include <string>
#include <memory>
#include <fcntl.h>
#include <unistd.h>
#include <filesystem>
#include <mutex>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <cstring>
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
    std::string hostName;
    int fd;

    Config(std::string_view host, const std::string& filePath) : hostName(host), fd(-1) {
        if(fd = ::open(filePath.c_str(), O_RDONLY); fd == -1) {
            throw std::runtime_error(strerror(errno));
        }
    }
    Config (const Config&) = delete;
    Config& operator=(const Config&) = delete;
    ~Config() {
        std::cout << "Deleted Config Object " << hostName << std::endl;
        ::close(fd);
    }
};
bool fail_next_count_alloc = false;

long* alloc(int count) {
    if(fail_next_count_alloc) {
        fail_next_count_alloc = false;
        throw std::bad_alloc();
    }
    return new long(count);
}

class ConfigPtr {
    private:
        Config* m_member;
        long* m_countOwners;

        void release() {
            if(!this->m_countOwners) return;
            (*this->m_countOwners)--;
            if (*this->m_countOwners == 0) {
                delete m_member;
                delete m_countOwners;
            }
        }
    public:
        ConfigPtr() : m_member(nullptr), m_countOwners(nullptr) {}

        explicit ConfigPtr(Config* p) : m_member(p), m_countOwners(nullptr) {
            try {
                m_countOwners = alloc(1); // nullptr resource gets a default 1 count like shared_ptr
            } catch (...) {
                delete p; // Delete acquired resource before failing
                throw;
            }
        }

        ConfigPtr (const ConfigPtr& obj) {
            this->m_member = obj.m_member;
            this->m_countOwners = obj.m_countOwners;
            if(this->m_countOwners) (*this->m_countOwners)++;
        }

        ConfigPtr& operator=(const ConfigPtr& obj) {
            ConfigPtr copyObj(obj);
            std::swap(this->m_member, copyObj.m_member);
            std::swap(this->m_countOwners, copyObj.m_countOwners);
            return *this;
        }

        Config* get() const {
            return m_member;
        }

        long use_count() const {
            return m_countOwners ? *m_countOwners : 0;
        }

        void reset() {
            release();
            this->m_countOwners = nullptr;
            this->m_member = nullptr;
        }

        ~ConfigPtr() {
            release();
        }
};

int main() {
    std::cout << "Number of Open Fds before Case A scope : " << open_fds() << std::endl;
    std::vector<ConfigPtr> registry;
    Config* p = new Config("caseAConfig", "/dev/null");
    std::cout << "Number of Open Fds before Case A scope : " << open_fds() << std::endl;
    {
        ConfigPtr configObj1(p);
        registry.push_back(configObj1);
    } // 'p' still alive since one more reference in vector
    std::cout << "Number of Open Fds after Case A scope : " << open_fds() << std::endl;

    registry.clear(); // 'p' gets deleted here since vector is the last reference
    std::cout << "Number of Open Fds after Case A clear : " << open_fds() << std::endl;

    {
        ConfigPtr cfg(new Config("caseBInitialConfig", "/dev/null"));
        std::cout << "Number of Open Fds before case B Scope : " << open_fds() << std::endl;
        {
            ConfigPtr worker(cfg); // Initial Config is copied to worker
            cfg = ConfigPtr(new Config("caseBFinalConfig", "/dev/null")); // Config changed
            std::cout << "Number of Open Fds during case B Scope after new config : " << open_fds() << std::endl;
        } // Initial Config dies here, but final config survives
        std::cout << "Number of Open Fds after case B Scope : " << open_fds() << std::endl;
    }
    
    
    {
        ConfigPtr configObj(new Config("caseCObject", "/dev/null"));
        std::cout << "Number of references before case C assignment : " << configObj.use_count()  << std::endl;
        configObj = configObj;
        std::cout << "Number of references after case C assignment : " << configObj.use_count()  << std::endl;
        std::cout << "Number of Open Fds during case C Scope after new config : " << open_fds() << std::endl;
    }

    std::cout << "Number of Open Fds after case C Scope : " << open_fds() << std::endl;

    {
        ConfigPtr configObjA(new Config("caseDObjectA", "/dev/null"));
        std::cout << "Number of references in configObjA : " << configObjA.use_count()  << std::endl;
        ConfigPtr configObjB = configObjA;
        std::cout << "Number of references in configObjA after copy constructor : " << configObjA.use_count()  << std::endl;
        std::cout << "Number of references in configObjB after copy constructor : " << configObjB.use_count()  << std::endl;
        configObjA = configObjB;
        std::cout << "Number of references in configObjA after assignment : " << configObjA.use_count()  << std::endl;
        std::cout << "Number of references in configObjB after assignment : " << configObjB.use_count()  << std::endl;
    }

    std::cout << "Number of Open Fds after case D Scope : " << open_fds() << std::endl;

    {
        ConfigPtr configObjEmpty;
        std::cout << "Number of references in configObjEmpty : " << configObjEmpty.use_count()  << std::endl;
        ConfigPtr configObjEmptyCopy = configObjEmpty;
        std::cout << "Number of references in configObjEmptyCopy : " << configObjEmptyCopy.use_count()  << std::endl;
        std::cout << "Number of references in configObjEmpty : " << configObjEmpty.use_count()  << std::endl;


        ConfigPtr configObj(new Config("caseEObject", "/dev/null"));
        std::cout << "Number of references in configObj : " << configObj.use_count()  << std::endl;
        configObj = configObjEmpty;
        std::cout << "Number of references in configObj after empty assignment: " << configObj.use_count()  << std::endl;

        configObjEmpty.reset();
        std::cout << "Number of references in configObjEmpty after reset : " << configObjEmpty.use_count()  << std::endl;
    }

    std::cout << "Number of Open Fds after case E Scope : " << open_fds() << std::endl;


    try {
        fail_next_count_alloc = true;
        ConfigPtr configObj(new Config("sayName", "/dev/null"));
    } catch (const std::exception& ex) {
        std::cout << ex.what() << std::endl;
    }
    std::cout << "Number of Open Fds after Case F scope : " << open_fds() << std::endl;
    
    std::cout << "Main function exit" << std::endl;
}