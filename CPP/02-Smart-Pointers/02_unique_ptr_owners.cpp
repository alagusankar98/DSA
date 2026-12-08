// [2] Experiment (stage 2): unique_ptr as the owner of a C handle and of a factory's object. MY CODE goes below.
// Build: g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined 02_unique_ptr_owners.cpp && ./a.out
//
// READ FIRST (aimed at the first three cold questions in README; skim the rest):
//   * learncpp 22.1  https://www.learncpp.com/cpp-tutorial/introduction-to-smart-pointers-move-semantics/
//       Read up to and including "std::auto_ptr, and why it was a bad idea". Skim "Move semantics": for now,
//       std::move just means "hand ownership over"; how it works is topic 3.
//   * learncpp 22.5  https://www.learncpp.com/cpp-tutorial/stdunique_ptr/
//       All of it except "Passing std::unique_ptr to a function" (skim: it leans on moves).
//       "Misusing std::unique_ptr" is the two cases from our chat (a unique_ptr built from &a, and two from one raw pointer).
//   * Custom deleters (learncpp doesn't cover them):
//       cppreference https://en.cppreference.com/w/cpp/memory/unique_ptr : the second template parameter, Deleter,
//       and the example's "custom deleter" part. Two ways to name a deleter type:
//         - a function pointer type: learncpp 20.1 https://www.learncpp.com/cpp-tutorial/function-pointers/
//           (`decltype(&closedir)` just means "the type of a pointer to closedir", i.e. int (*)(DIR*))
//         - a small struct with operator(): learncpp 21.10 https://www.learncpp.com/cpp-tutorial/overloading-the-parenthesis-operator/
//
// TASKS
//   A. Copy count_short_names() from 01_anchor_demo.cpp, and make the DIR* owned by a std::unique_ptr with closedir as
//      its deleter, so no manual closedir() is left in the function. Run it 5 times on "/proc/self" with maxLen = 12
//      (every call throws, as in [1]), printing the fd count before and after (copy fd_count() too).
//   B. Write the deleter both ways (a function pointer type, and an empty struct with operator()). Print sizeof of:
//      a raw DIR*, your unique_ptr with the function-pointer deleter, and your unique_ptr with the struct deleter.
//   C. Rewrite load_config() so it returns std::unique_ptr<Config>, built with std::make_unique. In a caller, use it
//      and return without any delete. Then add the line `auto copy = cfg;` once, note the compiler's error, comment it out.
//   D. Call your function from A on a directory that doesn't exist ("/no/such/dir"), so opendir returns nullptr.
//
// PREDICT BEFORE RUNNING:
//   Q1. A: the fd count before and after the 5 throws? And does ASan still report Act 1's 164 KB leak?
//   Q2. B: the three sizes, in bytes. Why might the two deleter styles differ?
//   Q3. C: what does the compiler say about `auto copy = cfg;`, in your own words? Why does unique_ptr refuse?
//   Q4. D: opendir returned nullptr. When the unique_ptr goes out of scope, does closedir(nullptr) get called?
//       (Decide what *should* happen, then find out what does: a struct deleter that prints a line before closing shows it.)
//   Q5. Compile A and B with -Wall -Wextra: 0 warnings, or not?
//
// PREDICTION:
// Q1. No leak report since dir is cleaned up on all paths
// Q2. I'm focused on the size of object itself, which means just the members. All 3 variants take up memory for the primary member which should be same
// First variant uses default deleter, so it may not allocate any memory for the deleter member.
// Function deleter involves the object knowing where it is, so the original member + address of deleter. Struct deleter, no idea.
// Q3. Unique pointer should be able to delete ITS own resource at any point since it is the OWNER.
// Allowing copies result in two different unique_ptrs assuming ownership for the same pointer which is wrong and
// unique_ptr has its default copy constructor + copy assignment operator deleted
// Q4. Default destructor calls the default/custom deleter only when member is non nullptr. So if member is nullptr, destructor is exits after non null check
// Though I believe no harm in calling delete nullptr, I'm not sure how other functions like ::closedir() or other system function handle nullptr
// Q5. No warnings I believe
//
// ACTUAL (Dec 8; 0 warnings in the final build, clean under ASan/UBSan, no LeakSanitizer report):
//   Q1. fds 3 -> 3 after the 5 throws; no leak report. The deleter printed 7 times: fd_count, 5 throws, fd_count.
//   Q2. Function-pointer deleter: 16. Struct deleter: 8. (This file prints 16 for the struct: its third line prints
//       sizeof(dirVariantFunction). With that fixed, the same build prints 8.) The default deleter didn't compile on
//       DIR at all: "invalid application of 'sizeof' to incomplete type '__dirstream'" (default_delete needs a complete
//       type to `delete`; DIR's layout is hidden by glibc, and it came from malloc anyway).
//   Q3. Uncommenting configObj3: "error: use of deleted function 'std::unique_ptr<...>::unique_ptr(const
//       std::unique_ptr<...>&)'".
//   Q4. /no/such/dir: "No such file or directory", and no "Deleter ... called" line before "main: returning normally":
//       the deleter is skipped when the pointer is null.
//   Q5. First build: 3 warnings: two "ignoring attributes on template argument 'int (*)(DIR*)' [-Wignored-attributes]"
//       from decltype(&::closedir) (closedir is declared __nonnull((1))), and one unused variable. 0 after switching to
//       my own deleters and dropping the variable.
//   At the end of main, the three DIR owners closed in reverse order: struct, then the two function-pointer ones.

#include <iostream>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <dirent.h>
#include <stdexcept>
#include <string>
#include <vector>
#include <memory>

struct customStructDirDeleter {
    public:
        void operator() (DIR* dir) const {
            std::cout << "Deleter Struct Function called" << std::endl;
            ::closedir(dir);
        }
};

void customFunctionDirDeleter(DIR* dir) {
    std::cout << "Deleter Custom Function called" << std::endl;
    ::closedir(dir);
}

// The careful version (same shape as my capstone's open_fds): closedir on every path. Used to measure.
int fd_count() {
    std::unique_ptr<DIR, decltype(&customFunctionDirDeleter)> dir(::opendir("/proc/self/fd"), &customFunctionDirDeleter);
    if (dir == nullptr) throw std::runtime_error(std::strerror(errno));
    int n = 0;
    while (dirent* e = ::readdir(dir.get())) {
        if (std::strcmp(e->d_name, ".") != 0 && std::strcmp(e->d_name, "..") != 0) ++n;
    }
    return n - 1;   // don't count the fd this function's own DIR* is using
}

// Same shape, plus a new requirement added later: "reject any name longer than maxLen".
// The throw was added inside the loop, and the closedir below it was forgotten.
int count_short_names(const char* path, std::size_t maxLen) {
    std::unique_ptr<DIR, decltype(&customFunctionDirDeleter)> dir(::opendir(path), &customFunctionDirDeleter);
    if (dir == nullptr) throw std::runtime_error(std::strerror(errno));
    int n = 0;
    while (dirent* e = ::readdir(dir.get())) {
        if (std::strlen(e->d_name) > maxLen) {
            throw std::runtime_error(std::string("name too long: ") + e->d_name);   // closedir skipped
        }
        ++n;
    }
    return n;
}

void act1() {
    std::printf("Act 1: fds before = %d\n", fd_count());
    for (int i = 0; i < 5; ++i) {
        try {
            count_short_names("/proc/self", 12);   // /proc/self has names like "coredump_filter" (15 chars)
        } catch (const std::exception& ex) {
            if (i == 0) std::printf("  caught: %s\n", ex.what());
        }
    }
    std::printf("Act 1: fds after  = %d\n\n", fd_count());
}

struct Config {
    std::string host;
    int port;
};

std::unique_ptr<Config> load_config(const std::string& host, int port) {   // a factory: creates it, hands it back, caller frees it
    return std::make_unique<Config>(host, port);
}

int main() {
    act1();
    const char* path = "/proc/self/fd";
    std::unique_ptr<DIR, decltype(&customFunctionDirDeleter)> dirVariantNormal(::opendir(path), &customFunctionDirDeleter);
    std::cout << "Size of normal unique pointer object" << sizeof(dirVariantNormal) << std::endl;

    std::unique_ptr<DIR, decltype(&customFunctionDirDeleter)> dirVariantFunction(::opendir(path), &customFunctionDirDeleter);
    std::cout << "Size of custom function deleter unique pointer object" << sizeof(dirVariantFunction) << std::endl;

    std::unique_ptr<DIR, customStructDirDeleter> dirVariantStruct(::opendir(path));
    std::cout << "Size of custom struct deleter unique pointer object" << sizeof(dirVariantFunction) << std::endl;

    std::unique_ptr<Config> configObj(load_config("localhost", 8080));
    std::unique_ptr<Config> configObj2 = load_config("localhost", 8080);
    // std::unique_ptr<Config> configObj3 = configObj2;

    try {
        count_short_names("/no/such/dir", 10);
    } catch (const std::exception& ex) {
        std::cout << ex.what() << std::endl;
    }

    std::printf("main: returning normally\n");
}