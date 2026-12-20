// [2] Stage 2: fix the log collector's wasted copies.
//
// THE PAIN (from [1], Act 1): storing 8 MiB of chunks made 15 deep copies. In every one, the source died right after.
//
// TASK
//   Change class Buffer so a chunk that is about to die hands its array over instead of being deep-copied, both when
//   it creates a new Buffer and when it's assigned to an existing one. Don't touch the harness, and no reserve().
//   Copying a chunk that is still in use must stay a deep copy.
//
// DONE WHEN (the harness prints each of these)
//   a. Collector: 8 chunks stored with 0 deep copies. If your first version prints another number, work out which
//      copies are left and why the vector still makes them, before looking anything up.
//      If it prints 0 straight away: find the one word in your code that the vector depends on, by removing it.
//   b. A moved-from chunk is safe: size 0, print() prints nothing, and it can be given a new value and used again.
//   c. Assigning a dying chunk to an existing one: 0 deep copies, and the existing chunk's old array isn't leaked.
//   d. A real copy is still independent of the original.
//   * Clean under ASan/UBSan/LSan, 0 warnings.
//
// PREDICT (before running your version)
//   Q1. How many deep copies does the collector make with your first version, and where is each one?
//   Q2. In c, the existing chunk already owns an array. What happens to it in your version, and at which line?
//
// PREDICTION:
//  Q1. Collector does not make any deep copies since I have a move constructor now. On rellocation, vector moves now.
//  Q2. When move assignment operator is used, I need to do two things: First check if it is the same object and return if it is.
//  Then delete existing raw pointers in LHS object before I steal from RHS. In case where RHS and LHS are same, if I deleted first
//  before checking if they are same, I've now lost the resource forever.
// ACTUAL: (filled in by the assistant from my runs)
//  Q1. Wrong: 7 copies with the first version (pushes 2, 3, 5: 1 + 2 + 4). The fresh chunks were moved in, but growth still
//  copied, because my move constructor wasn't noexcept. With noexcept on it: 0.
//  Q2. Right: delete[] frees the old array before I take the new one, and the self-check protects a = std::move(a).
//
// Build: g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined 02_buffer_moves.cpp && ./a.out

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <utility>
#include <vector>

int g_copies = 0;

// Starting point: the Buffer from 01_anchor_demo.cpp, unchanged except for size() and print().
class Buffer {
    std::size_t size_;
    char* head_;
public:
    Buffer(std::size_t n, char fill) : size_(n), head_(new char[n]) { std::fill_n(head_, n, fill); }

    Buffer(const Buffer& other) : size_(other.size_), head_(new char[other.size_]) {
        std::copy_n(other.head_, size_, head_);
        ++g_copies;
    }

    Buffer& operator=(const Buffer& other) {
        Buffer tmp(other);
        std::swap(tmp.head_, head_);
        std::swap(tmp.size_, size_);
        return *this;
    }

    ~Buffer() { delete[] head_; }

    // YOUR CODE HERE
    Buffer(Buffer&& other) noexcept {
        size_ = other.size_;
        head_ = other.head_;

        other.size_ = 0;
        other.head_ = nullptr;
    }

    Buffer& operator=(Buffer&& other) noexcept {
        if(&other == this) return *this;
        delete[] this->head_;
        
        size_ = other.size_;
        head_ = other.head_;

        other.size_ = 0;
        other.head_ = nullptr;
        return *this;
    }



    std::size_t size() const { return size_; }
    char& operator[](std::size_t i) { return head_[i]; }
    void print(const char* name) const {
        std::printf("  %s (size %zu): \"", name, size_);
        for (std::size_t i = 0; i < size_; ++i) std::putchar(head_[i]);
        std::printf("\"\n");
    }
};

// ------------------------------------------------ harness, don't change ------------------------------------------------

void collector() {
    constexpr std::size_t MiB = 1024 * 1024;
    std::vector<Buffer> chunks;
    g_copies = 0;
    for (int i = 1; i <= 8; ++i) {
        int before = g_copies;
        chunks.push_back(Buffer(MiB, 'x'));
        std::printf("  push %d: capacity %zu, deep copies: %d\n", i, chunks.capacity(), g_copies - before);
    }
    std::printf("  total deep copies: %d (want 0)\n", g_copies);
}

int main() {
    std::printf("a. collector\n");
    collector();

    std::printf("b. a moved-from chunk\n");
    Buffer a(3, 'a');
    Buffer b = std::move(a);
    b.print("b");
    a.print("a, moved from");        // want: size 0, ""
    a = Buffer(2, 'n');
    a.print("a, reused");            // want: size 2, "nn"

    std::printf("c. assign a dying chunk to an existing one\n");
    Buffer c(5, 'c');
    g_copies = 0;
    c = std::move(b);
    c.print("c");                    // want: size 3, "aaa"
    std::printf("  deep copies: %d (want 0)\n", g_copies);

    std::printf("d. a real copy\n");
    Buffer d = c;
    d[0] = 'D';
    c.print("c");                    // want: "aaa"
    d.print("d");                    // want: "Daa"
}
