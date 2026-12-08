// [1] Anchor demo (stage 1). WRITTEN BY THE ASSISTANT, not me: the breaking demo for README §3 [1].
// Act 1: my capstone's opendir/closedir pattern, plus one new rule that throws inside the loop -> closedir is skipped.
// Act 2: a factory that returns a raw new-ed pointer, and the three ways that goes wrong: (a) nobody frees it,
//        (b) two places both free it, (c) a copy of the pointer is used after the owner freed it.
// ASan stops the program at the first memory error, so (b) and (c) each run on their own:
// Build: g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined 01_anchor_demo.cpp
// Run:   ./a.out        (Act 1, then Act 2 case a)
//        ./a.out b      (Act 2 case b)
//        ./a.out c      (Act 2 case c)
//
// PREDICT BEFORE RUNNING (write the answers below, then run):
//   Q1. Act 1 calls count_short_names() 5 times, and every call throws. The fd count is printed before and after.
//       What are the two numbers, roughly? Why?
//   Q2. Case a: does the program crash or finish normally? Does ASan say anything, and if so, *when* (at the bad
//       line, or somewhere else)?
//   Q3. Case b: what happens at the second delete? What name do you expect ASan to give it?
//   Q4. Case c: the observer reads cfg->port after the delete. Crash, garbage, or the old value? What would happen
//       *without* -fsanitize=address?
//   Q5. In each of a / b / c, look only at the line `Config* load_config(...)`. Is there anything in that
//       declaration that tells the caller "you must delete this, exactly once"?
//
// PREDICTION:
// 1. If I assume "Act 1: fds before = x", and Number of "  caught: name too long: " as 'y', then "Act 1: fds after  = (x + y)"
// This is because for each throw after acquiring dir due to long name, we don't call the corresponding cleanup and it leaves behind an open fd
// 2. This program does not crash and will finish normally since I'm just leaking heap and not segfaulting it.
// ASan might warn me during runtime after program is done for leaking heap?
// 3. Second delete inside 'shutdown_registry' will segfault since it's unauthorized memory write and Asan throw double free. 
// 4. It might not crash, since it's read. As for garbage/old, it depends on whether OS alloted same memory slot to someone else within delete and report call.
// But either way it is undefined behaviour?
// 5. Config* by itself doesn't tell me if I'm getting a new resource by ownership transfer (or) I'm just having a temporary. Take this example:
// int b = new int(0);
// int* c = &b;
// int* d = new int(b);
// In the above example, 'c' is just a temporary pointer which I should not ideally free since 'b' is the owner, but I have to clear 'd' since I'm the owner.
// I think in most cases, I'll encounter the example of 'd'. Just looking at the line "`Config* load_config(...)" does not give me enough context.
// ACTUAL:
// 1. Act 1: fds before = 3
//   caught: name too long: timens_offsets
// Act 1: fds after  = 8

// Case a: using localhost:8080, then returning without delete
// main: returning normally

// =================================================================
// ==28890==ERROR: LeakSanitizer: detected memory leaks

// Direct leak of 164080 byte(s) in 5 object(s) allocated from:
//     #0 0x7278dd2b4887 in __interceptor_malloc ../../../../src/libsanitizer/asan/asan_malloc_linux.cpp:145
//     #1 0x7278dc2e624a in __alloc_dir ../sysdeps/unix/sysv/linux/opendir.c:115
//     #2 0x7278dc2e624a in opendir_tail ../sysdeps/unix/sysv/linux/opendir.c:63
//     #3 0x7278dc2e624a in __opendir ../sysdeps/unix/sysv/linux/opendir.c:86

// Direct leak of 40 byte(s) in 1 object(s) allocated from:
//     #0 0x7278dd2b61e7 in operator new(unsigned long) ../../../../src/libsanitizer/asan/asan_new_delete.cpp:99
//     #1 0x5b18cfdfe403 in load_config(std::__cxx11::basic_string<char, std::char_traits<char>, std::allocator<char> > const&, int) /home/alagusankar/DSA/CPP/02-Smart-Pointers/01_anchor_demo.cpp:101
//     #2 0x5b18cfdfe60e in case_a() /home/alagusankar/DSA/CPP/02-Smart-Pointers/01_anchor_demo.cpp:106
//     #3 0x5b18cfdff1ee in main /home/alagusankar/DSA/CPP/02-Smart-Pointers/01_anchor_demo.cpp:146
//     #4 0x7278dc229d8f in __libc_start_call_main ../sysdeps/nptl/libc_start_call_main.h:58

// SUMMARY: AddressSanitizer: 164120 byte(s) leaked in 6 allocation(s).
// 3. Case b: caller deletes its config
// Case b: registry shuts down
// =================================================================
// ==29131==ERROR: AddressSanitizer: heap-use-after-free on address 0x504000000010 at pc 0x5de513527817 bp 0x7ffc0c10e6c0 sp 0x7ffc0c10e6b0
// READ of size 8 at 0x504000000010 thread T0
//     #0 0x5de513527816 in std::__cxx11::basic_string<char, std::char_traits<char>, std::allocator<char> >::_M_data() const /usr/include/c++/11/bits/basic_string.h:195
//     #1 0x5de513527c02 in std::__cxx11::basic_string<char, std::char_traits<char>, std::allocator<char> >::_M_is_local() const /usr/include/c++/11/bits/basic_string.h:230
//     #2 0x5de51352798d in std::__cxx11::basic_string<char, std::char_traits<char>, std::allocator<char> >::_M_dispose() /usr/include/c++/11/bits/basic_string.h:239
//     #3 0x5de513525f10 in std::__cxx11::basic_string<char, std::char_traits<char>, std::allocator<char> >::~basic_string() /usr/include/c++/11/bits/basic_string.h:672
//     #4 0x5de513525993 in Config::~Config() /home/alagusankar/DSA/CPP/02-Smart-Pointers/01_anchor_demo.cpp:95
//     #5 0x5de513524a33 in shutdown_registry() /home/alagusankar/DSA/CPP/02-Smart-Pointers/01_anchor_demo.cpp:114
//     #6 0x5de513524d1f in case_b() /home/alagusankar/DSA/CPP/02-Smart-Pointers/01_anchor_demo.cpp:124
//     #7 0x5de5135251fb in main /home/alagusankar/DSA/CPP/02-Smart-Pointers/01_anchor_demo.cpp:148
//     #8 0x7ef850e29d8f in __libc_start_call_main ../sysdeps/nptl/libc_start_call_main.h:58
//     #9 0x7ef850e29e3f in __libc_start_main_impl ../csu/libc-start.c:392
//     #10 0x5de513523764 in _start (/home/alagusankar/DSA/CPP/02-Smart-Pointers/a.out+0x10764)

// 0x504000000010 is located 0 bytes inside of 40-byte region [0x504000000010,0x504000000038)
// freed by thread T0 here:
//     #0 0x7ef851eb724f in operator delete(void*, unsigned long) ../../../../src/libsanitizer/asan/asan_new_delete.cpp:172
//     #1 0x5de513524d0b in case_b() /home/alagusankar/DSA/CPP/02-Smart-Pointers/01_anchor_demo.cpp:122
//     #2 0x5de5135251fb in main /home/alagusankar/DSA/CPP/02-Smart-Pointers/01_anchor_demo.cpp:148
//     #3 0x7ef850e29d8f in __libc_start_call_main ../sysdeps/nptl/libc_start_call_main.h:58

// previously allocated by thread T0 here:
//     #0 0x7ef851eb61e7 in operator new(unsigned long) ../../../../src/libsanitizer/asan/asan_new_delete.cpp:99
//     #1 0x5de513524403 in load_config(std::__cxx11::basic_string<char, std::char_traits<char>, std::allocator<char> > const&, int) /home/alagusankar/DSA/CPP/02-Smart-Pointers/01_anchor_demo.cpp:101
//     #2 0x5de513524c1a in case_b() /home/alagusankar/DSA/CPP/02-Smart-Pointers/01_anchor_demo.cpp:119
//     #3 0x5de5135251fb in main /home/alagusankar/DSA/CPP/02-Smart-Pointers/01_anchor_demo.cpp:148
//     #4 0x7ef850e29d8f in __libc_start_call_main ../sysdeps/nptl/libc_start_call_main.h:58

// SUMMARY: AddressSanitizer: heap-use-after-free /usr/include/c++/11/bits/basic_string.h:195 in std::__cxx11::basic_string<char, std::char_traits<char>, std::allocator<char> >::_M_data() const
// Shadow bytes around the buggy address:
//   0x0a087fff7fb0: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
//   0x0a087fff7fc0: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
//   0x0a087fff7fd0: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
//   0x0a087fff7fe0: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
//   0x0a087fff7ff0: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
// =>0x0a087fff8000: fa fa[fd]fd fd fd fd fa fa fa fa fa fa fa fa fa
//   0x0a087fff8010: fa fa fa fa fa fa fa fa fa fa fa fa fa fa fa fa
//   0x0a087fff8020: fa fa fa fa fa fa fa fa fa fa fa fa fa fa fa fa
//   0x0a087fff8030: fa fa fa fa fa fa fa fa fa fa fa fa fa fa fa fa
//   0x0a087fff8040: fa fa fa fa fa fa fa fa fa fa fa fa fa fa fa fa
//   0x0a087fff8050: fa fa fa fa fa fa fa fa fa fa fa fa fa fa fa fa
// Shadow byte legend (one shadow byte represents 8 application bytes):
//   Addressable:           00
//   Partially addressable: 01 02 03 04 05 06 07
//   Heap left redzone:       fa
//   Freed heap region:       fd
//   Stack left redzone:      f1
//   Stack mid redzone:       f2
//   Stack right redzone:     f3
//   Stack after return:      f5
//   Stack use after scope:   f8
//   Global redzone:          f9
//   Global init order:       f6
//   Poisoned by user:        f7
//   Container overflow:      fc
//   Array cookie:            ac
//   Intra object redzone:    bb
//   ASan internal:           fe
//   Left alloca redzone:     ca
//   Right alloca redzone:    cb
//   Shadow gap:              cc
// ==29131==ABORTING

// 4. (base) alagusankar@Dobby:~/DSA/CPP/02-Smart-Pointers$ ./a.out c
// Case c: watcher sees port 6379
// Case c: owner deletes the config
// =================================================================
// ==29219==ERROR: AddressSanitizer: heap-use-after-free on address 0x504000000030 at pc 0x63e1f2f59a9b bp 0x7ffccf473c10 sp 0x7ffccf473c00
// READ of size 4 at 0x504000000030 thread T0
//     #0 0x63e1f2f59a9a in Watcher::report() const /home/alagusankar/DSA/CPP/02-Smart-Pointers/01_anchor_demo.cpp:130
//     #1 0x63e1f2f59009 in case_c() /home/alagusankar/DSA/CPP/02-Smart-Pointers/01_anchor_demo.cpp:139
//     #2 0x63e1f2f59208 in main /home/alagusankar/DSA/CPP/02-Smart-Pointers/01_anchor_demo.cpp:150
//     #3 0x7b6423829d8f in __libc_start_call_main ../sysdeps/nptl/libc_start_call_main.h:58
//     #4 0x7b6423829e3f in __libc_start_main_impl ../csu/libc-start.c:392
//     #5 0x63e1f2f57764 in _start (/home/alagusankar/DSA/CPP/02-Smart-Pointers/a.out+0x10764)

// 0x504000000030 is located 32 bytes inside of 40-byte region [0x504000000010,0x504000000038)
// freed by thread T0 here:
//     #0 0x7b64248b724f in operator delete(void*, unsigned long) ../../../../src/libsanitizer/asan/asan_new_delete.cpp:172
//     #1 0x63e1f2f58ffd in case_c() /home/alagusankar/DSA/CPP/02-Smart-Pointers/01_anchor_demo.cpp:138
//     #2 0x63e1f2f59208 in main /home/alagusankar/DSA/CPP/02-Smart-Pointers/01_anchor_demo.cpp:150
//     #3 0x7b6423829d8f in __libc_start_call_main ../sysdeps/nptl/libc_start_call_main.h:58

// previously allocated by thread T0 here:
//     #0 0x7b64248b61e7 in operator new(unsigned long) ../../../../src/libsanitizer/asan/asan_new_delete.cpp:99
//     #1 0x63e1f2f58403 in load_config(std::__cxx11::basic_string<char, std::char_traits<char>, std::allocator<char> > const&, int) /home/alagusankar/DSA/CPP/02-Smart-Pointers/01_anchor_demo.cpp:101
//     #2 0x63e1f2f58f15 in case_c() /home/alagusankar/DSA/CPP/02-Smart-Pointers/01_anchor_demo.cpp:134
//     #3 0x63e1f2f59208 in main /home/alagusankar/DSA/CPP/02-Smart-Pointers/01_anchor_demo.cpp:150
//     #4 0x7b6423829d8f in __libc_start_call_main ../sysdeps/nptl/libc_start_call_main.h:58

// SUMMARY: AddressSanitizer: heap-use-after-free /home/alagusankar/DSA/CPP/02-Smart-Pointers/01_anchor_demo.cpp:130 in Watcher::report() const
// Shadow bytes around the buggy address:
//   0x0a087fff7fb0: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
//   0x0a087fff7fc0: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
//   0x0a087fff7fd0: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
//   0x0a087fff7fe0: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
//   0x0a087fff7ff0: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
// =>0x0a087fff8000: fa fa fd fd fd fd[fd]fa fa fa fa fa fa fa fa fa
//   0x0a087fff8010: fa fa fa fa fa fa fa fa fa fa fa fa fa fa fa fa
//   0x0a087fff8020: fa fa fa fa fa fa fa fa fa fa fa fa fa fa fa fa
//   0x0a087fff8030: fa fa fa fa fa fa fa fa fa fa fa fa fa fa fa fa
//   0x0a087fff8040: fa fa fa fa fa fa fa fa fa fa fa fa fa fa fa fa
//   0x0a087fff8050: fa fa fa fa fa fa fa fa fa fa fa fa fa fa fa fa
// Shadow byte legend (one shadow byte represents 8 application bytes):
//   Addressable:           00
//   Partially addressable: 01 02 03 04 05 06 07
//   Heap left redzone:       fa
//   Freed heap region:       fd
//   Stack left redzone:      f1
//   Stack mid redzone:       f2
//   Stack right redzone:     f3
//   Stack after return:      f5
//   Stack use after scope:   f8
//   Global redzone:          f9
//   Global init order:       f6
//   Poisoned by user:        f7
//   Container overflow:      fc
//   Array cookie:            ac
//   Intra object redzone:    bb
//   ASan internal:           fe
//   Left alloca redzone:     ca
//   Right alloca redzone:    cb
//   Shadow gap:              cc
// ==29219==ABORTING

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <dirent.h>
#include <stdexcept>
#include <string>
#include <vector>

// ---------------------------------------------------------------------------------------------------------------
// Act 1: opendir is a factory too. It hands back a DIR*, and closedir is the caller's job on every way out.
// ---------------------------------------------------------------------------------------------------------------

// The careful version (same shape as my capstone's open_fds): closedir on every path. Used to measure.
int fd_count() {
    DIR* dir = ::opendir("/proc/self/fd");
    if (dir == nullptr) throw std::runtime_error(std::strerror(errno));
    int n = 0;
    while (dirent* e = ::readdir(dir)) {
        if (std::strcmp(e->d_name, ".") != 0 && std::strcmp(e->d_name, "..") != 0) ++n;
    }
    ::closedir(dir);
    return n - 1;   // don't count the fd this function's own DIR* is using
}

// Same shape, plus a new requirement added later: "reject any name longer than maxLen".
// The throw was added inside the loop, and the closedir below it was forgotten.
int count_short_names(const char* path, std::size_t maxLen) {
    DIR* dir = ::opendir(path);
    if (dir == nullptr) throw std::runtime_error(std::strerror(errno));
    int n = 0;
    while (dirent* e = ::readdir(dir)) {
        if (std::strlen(e->d_name) > maxLen) {
            throw std::runtime_error(std::string("name too long: ") + e->d_name);   // closedir skipped
        }
        ++n;
    }
    ::closedir(dir);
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

// ---------------------------------------------------------------------------------------------------------------
// Act 2: my own factory, returning a raw pointer to a new-ed object.
// ---------------------------------------------------------------------------------------------------------------

struct Config {
    std::string host;
    int port;
};

Config* load_config(const std::string& host, int port) {   // a factory: creates it, hands it back, caller frees it
    return new Config{host, port};
}

// (a) Nobody frees it: the caller used the config and simply returned.
void case_a() {
    Config* cfg = load_config("localhost", 8080);
    std::printf("Case a: using %s:%d, then returning without delete\n", cfg->host.c_str(), cfg->port);
}

// (b) Two owners: a registry that frees everything it holds at shutdown, and a caller that also frees "its" config.
std::vector<Config*> g_registry;

void shutdown_registry() {
    for (Config* c : g_registry) delete c;
    g_registry.clear();
}

void case_b() {
    Config* cfg = load_config("db", 5432);
    g_registry.push_back(cfg);           // the registry thinks it owns it now
    std::printf("Case b: caller deletes its config\n");
    delete cfg;                          // ...and so does the caller
    std::printf("Case b: registry shuts down\n");
    shutdown_registry();
}

// (c) An observer: a second pointer to the same object, kept after the owner freed it.
struct Watcher {
    Config* watched;                     // just looks at the config, never frees it
    void report() const { std::printf("Case c: watcher sees port %d\n", watched->port); }
};

void case_c() {
    Config* cfg = load_config("cache", 6379);
    Watcher w{cfg};
    w.report();
    std::printf("Case c: owner deletes the config\n");
    delete cfg;
    w.report();                          // nothing told the watcher
}

int main(int argc, char** argv) {
    char which = (argc > 1) ? argv[1][0] : 'a';
    if (which == 'a') {
        act1();
        case_a();
    } else if (which == 'b') {
        case_b();
    } else if (which == 'c') {
        case_c();
    }
    std::printf("main: returning normally\n");
}
