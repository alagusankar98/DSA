// [1] Anchor demo (stage 1). WRITTEN BY THE ASSISTANT, not me: the breaking demo for README §3 [1].
// The running problem of this topic: a log collector. Each log chunk is a Buffer (my Rule-of-3 class from
// CPP/01-RAII/07_buffer_rule_of_3.cpp, plus counters), and the collector keeps the chunks in a std::vector.
// Act 1: the collector stores 8 chunks of 1 MiB. It works, but count the bytes it copies.
// Act 2: the collector also needs a log FILE, which must not be copied. Now it can't be handed over at all.
//
// Build: g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined 01_anchor_demo.cpp
// Run:   ./a.out                     (Act 1)
// Act 2 must NOT compile. The vector line prints pages of template noise; only these two lines matter:
//        g++ -std=c++20 -DACT2 01_anchor_demo.cpp 2>&1 | grep 'use of deleted function'
//
// PREDICT BEFORE RUNNING (write the answers below, then run):
//   Q1. Act 1 pushes 8 chunks into a vector that starts empty (no reserve). How many deep copies of a chunk happen
//       in total: 8, or more? Where does each one come from?
//   Q2. For each of those copies, what happens to the chunk that was copied FROM, right afterwards? So what could be
//       done instead of copying 1 MiB, given that a Buffer is just a pointer and a size?
//   Q3. Act 2: make_log() returns a LogFile by name, and main pushes one into a vector. LogFile's copy is deleted,
//       because two owners would close the same file twice. Why does each of those two lines need a copy at all?
//
// PREDICTION:
// Q1. Default two argument constructor is called 8 times. Even before data reaches push_back's input argument, it is constructed first.
// I hope push_back's function argument uses const reference input argument, which would avoid a copy. But within push_back, the temporary object
// gets copied again. So, 8 deep copies in total and 8 temporaries, each of which is discarded as soon as the act1's push_back(); is finished.
// Q2. Partly answered above. Instead of discarding copies, we can use std::move(rvalue) to make sure the copy gets moved. I'm a little confused though.
// Buffer itself has no move constructor or move assignment operator. In that case would BufferVectorObj.push_back(std::move(Buffer(some_val))) work?
// Q3. Both those two lines don't need a copy. A move could work as well. But since copy & copy assignment are deleted, they don't compile right now.
// Does compiler generate default move in this case? And How does move work in the case of return log; I remember that something called NRVO applies
// and me actually moving would disable it or something?
//
// ACTUAL: (filled in by the assistant from a run)
// Q1. 15 deep copies: my 8, plus 7 when the vector grew (1 + 2 + 4 old chunks copied to the new block).
//    push 1: capacity 0 -> 1, deep copies: 1
//    push 2: capacity 1 -> 2, deep copies: 2
//    push 3: capacity 2 -> 4, deep copies: 3
//    push 4: capacity 4 -> 4, deep copies: 1
//    push 5: capacity 4 -> 8, deep copies: 5
//    push 6: capacity 8 -> 8, deep copies: 1
//    push 7: capacity 8 -> 8, deep copies: 1
//    push 8: capacity 8 -> 8, deep copies: 1
//    stored 8 MiB, copied 15 MiB in 15 deep copies
//    I knew the capacity doubles. What I didn't expect: growth COPIES the old elements, then destroys them. I assumed it moves.
// Q2. The source is destroyed right after, every time. push_back(std::move(Buffer(..))) compiles but still copies (15):
//    Buffer has no move constructor, so the call falls back to the copy constructor.
// Q3. Right, a move would do. None is generated, because LogFile declares its destructor and (deleted) copies:
//    01_anchor_demo.cpp:114:12: error: use of deleted function 'LogFile::LogFile(const LogFile&)'
//    /usr/include/c++/11/bits/stl_construct.h:96:17: error: use of deleted function 'LogFile::LogFile(const LogFile&)'
//    NRVO: with a move constructor, "return log;" made 0 moves and "return std::move(log);" made 1.

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <utility>
#include <vector>

// ---------------------------------------------------------------------------------------------------------------
// Act 1: the chunk. Constructor, destructor, deep copy, copy-and-swap assignment. No moves.
// ---------------------------------------------------------------------------------------------------------------

int g_copies = 0;
std::size_t g_bytes_copied = 0;

class Buffer {
    std::size_t size_;
    char* head_;
public:
    Buffer(std::size_t n, char fill) : size_(n), head_(new char[n]) { std::fill_n(head_, n, fill); }

    Buffer(const Buffer& other) : size_(other.size_), head_(new char[other.size_]) {
        std::copy_n(other.head_, size_, head_);
        ++g_copies;
        g_bytes_copied += size_;
    }

    Buffer& operator=(const Buffer& other) {
        Buffer tmp(other);
        std::swap(tmp.head_, head_);
        std::swap(tmp.size_, size_);
        return *this;
    }

    ~Buffer() { delete[] head_; }
};

void act1() {
    constexpr std::size_t MiB = 1024 * 1024;
    std::vector<Buffer> chunks;
    for (int i = 1; i <= 8; ++i) {
        int before = g_copies;
        std::size_t cap = chunks.capacity();
        chunks.push_back(Buffer(MiB, 'x'));      // a fresh chunk that nobody else will ever use
        std::printf("push %d: capacity %zu -> %zu, deep copies: %d\n", i, cap, chunks.capacity(), g_copies - before);
    }
    std::printf("stored 8 MiB, copied %zu MiB in %d deep copies\n", g_bytes_copied / MiB, g_copies);
}

// ---------------------------------------------------------------------------------------------------------------
// Act 2: an owner that must not be copied (like RAII's TempFile). Does not compile, on purpose.
// ---------------------------------------------------------------------------------------------------------------
#ifdef ACT2

class LogFile {
    std::FILE* file_;
public:
    explicit LogFile(const char* path) : file_(std::fopen(path, "w")) {}
    LogFile(const LogFile&) = delete;
    LogFile& operator=(const LogFile&) = delete;
    ~LogFile() { if (file_ != nullptr) std::fclose(file_); }
    void line(const char* text) { if (file_ != nullptr) std::fprintf(file_, "%s\n", text); }
};

LogFile make_log(const char* path) {
    LogFile log(path);
    log.line("header");
    return log;                                  // error 1: can't hand it to the caller
}

void act2() {
    std::vector<LogFile> logs;
    logs.push_back(LogFile("/dev/null"));        // error 2: can't hand it to the vector
}

#endif

int main() {
    act1();
#ifdef ACT2
    LogFile log = make_log("/dev/null");
    act2();
#endif
}
