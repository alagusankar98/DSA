// [4] Stage 3: write it from scratch. ChunkList, a growable list of Buffers. Cold, like an interview (~45 min).
// Then ask for the strict review.
//
// THE PAIN: [2] showed std::vector moving my Buffers, but the vector made the choices. Here I make them: how push_back
// takes a chunk (the sink-parameter question), and how a whole list is handed over.
//
// TOPIC MAP: everything I write or predict, and the README cold question it serves (numbers from the list at the top).
//   push_back, my choice of parameter(s) ............ 8 (sink parameter), 1 (copy only when the chunk is still in use)
//   move constructor + move assignment ............... 4 (what's left in the source), 5 (noexcept)
//   Q1, Q2 ............................................ 8     Q3 ...................... 6 (Rule of 0), 4 (moved-from state)
// GIVEN, not the topic (don't write these): grow(), Buffer, alloc_chunks(). The copy of a whole list is deleted (that's
// RAII's deep copy, done in 01).
//
// TASK: write class ChunkList (at YOUR CODE HERE) with this interface, so the harness compiles:
//   ChunkList()                          empty; allocates nothing.
//   push_back(...)                       adds a chunk at the end. You choose the parameter(s). When the list is full,
//                                        call grow() below (it doubles the capacity: 0 -> 1 -> 2 -> 4 ...).
//   size(), capacity()                   std::size_t.
//   operator[](i), const and non-const   Buffer& / const Buffer&.
//   move constructor, move assignment    hand the whole list over. Copies: = delete.
//   destructor                           frees the array with delete[].
//
// DONE WHEN (the harness checks each one and ends with "ALL PASS"; clean under ASan/UBSan/LSan, 0 warnings)
//   a. Pushing 8 chunks that are about to die: 0 Buffer copies.
//   b. Pushing a chunk that is still in use: exactly 1 Buffer copy, and the original is unchanged.
//   c. list.push_back(list[0]) when the list is full: the new last chunk equals the old first one.
//   d. Moving a list: 0 Buffer copies and 0 Buffer moves; the source is empty and can be used again.
//
// PREDICT (before running)
//   Q1. In a, how many Buffer moves does your push_back make for 8 chunks, and where does each come from? Would the
//       other parameter choice (by value, or const& + && overloads) change that number? And in b?
//   Q2. In c, what goes wrong if push_back grows first and then reads its argument? Does your parameter choice avoid it?
//   Q3. Say m_chunk became a std::unique_ptr<Buffer[]>, and you deleted your move constructor, move assignment,
//       destructor and the "= delete" copies, so the compiler writes them all. Which checks in d still pass, which
//       don't, and why? (Predict it; don't build it.)
//
// PREDICTION:
//  Q1. 0 copies and each is moved from the rval reference. Absolutely:
//  By val : First copy to argument itself, then another copy if move constructor for Buffer does not exist
//  By T& : One copy
//  By T&& : No copies
//  Q2. Currently I do this, grow first and then read argument.
//  Q3. Don't know
// ACTUAL: (filled in by the assistant from my runs)
//  ALL PASS, clean under ASan/UBSan/LSan, after one fix: my first push_back(const Buffer&) grew first, then read
//  `other`. In c, `other` was list[0], inside the array grow() had just freed: heap-use-after-free (freed by grow,
//  read by Buffer's copy constructor). Fix: copy `other` into a local before growing, then move the local in.
//  a: 0 copies, 15 moves (8 chunks moved in + 7 during growth).  b: 1 copy + 1 move.  d: 0 copies, 0 moves.
//  Q1. Right for my overloads. The by-value line was wrong for a dying chunk: a by-value parameter is built straight
//      from the temporary (no copy, no move), so by value also gives 15 moves in a. It costs more only in b:
//      1 copy + 1 move (the same as my fixed const& overload now).
//  Q2. Right: I predicted the grow-then-read bug before running, and c caught it.
//  Q3. "Don't know"; then worked out: the generated moves null the unique_ptr, but moving a size_t just copies it.
//      Measured: after b = std::move(a), a.p null, a.size still 5. So "the sources are empty" fails, and
//      a.push_back then writes to slot 5 of a null array (SEGV, measured).
//
// Build: g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined 04_chunk_list.cpp && ./a.out

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <type_traits>
#include <utility>
#include <cassert>

// ------------------------------- GIVEN: my Buffer from 02, with counters and a default constructor --------------------

int g_copies = 0;          // Buffer copy constructor + copy assignment
int g_moves = 0;           // Buffer move constructor + move assignment

class Buffer {
    std::size_t size_ = 0;
    char* head_ = nullptr;
public:
    Buffer() = default;                                  // empty: the same state as a moved-from Buffer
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
    Buffer(Buffer&& other) noexcept
        : size_(std::exchange(other.size_, 0)), head_(std::exchange(other.head_, nullptr)) { ++g_moves; }
    Buffer& operator=(Buffer&& other) noexcept {
        if (this != &other) {
            delete[] head_;
            size_ = std::exchange(other.size_, 0);
            head_ = std::exchange(other.head_, nullptr);
        }
        ++g_moves;
        return *this;
    }
    ~Buffer() { delete[] head_; }

    std::size_t size() const { return size_; }
    char first() const { return size_ ? head_[0] : '-'; }
};

// GIVEN: an array of n empty Buffers. Free it with delete[].
Buffer* alloc_chunks(std::size_t n) { return new Buffer[n]; }

// GIVEN: the growth step. Makes an array of new_capacity Buffers, moves the first `size` chunks of `old` into it,
// frees `old` (nullptr is fine) and returns the new array. One Buffer move per chunk carried over.
Buffer* grow(Buffer* old, std::size_t size, std::size_t new_capacity) {
    Buffer* fresh = alloc_chunks(new_capacity);
    for (std::size_t i = 0; i < size; ++i) fresh[i] = std::move(old[i]);
    delete[] old;
    return fresh;
}

// ------------------------------------------------------------------------------------------------------------------------

// YOUR CODE HERE: class ChunkList

class ChunkList {
private:
    Buffer* m_chunk;
    std::size_t m_size;
    std::size_t m_capacity;
public:
    ChunkList() : m_chunk(nullptr), m_size(0), m_capacity(0) {}

    void push_back(Buffer&& other) {
        if((m_size + 1) > m_capacity) {
            auto newCapacity = (m_size == 0) ? 1 : (m_size * 2);
            m_chunk = grow(m_chunk, m_size, newCapacity);
            m_capacity = newCapacity;
        }
        m_chunk[m_size] = std::move(other);
        m_size++;
    }

    void push_back(const Buffer& other) {
        Buffer copy = other;
        push_back(std::move(copy));
    }

    const Buffer& operator[](std::size_t i) const {
        assert(i < m_size);
        return *(m_chunk + i);
    }

    Buffer& operator[](std::size_t i) {
        assert(i < m_size);
        return *(m_chunk + i);
    }

    ChunkList (const ChunkList&) = delete;
    ChunkList& operator=(const ChunkList&) = delete;

    ChunkList (ChunkList&& other) noexcept : m_chunk(std::exchange(other.m_chunk, nullptr)), m_size(std::exchange(other.m_size, 0)), m_capacity(std::exchange(other.m_capacity, 0)) {}

    ChunkList& operator=(ChunkList&& other) noexcept {
        if(&other == this) return *this;
        delete[] m_chunk;

        m_chunk = std::exchange(other.m_chunk, nullptr);
        m_size = std::exchange(other.m_size, 0);
        m_capacity = std::exchange(other.m_capacity, 0);

        return *this;
    }

    std::size_t size() const noexcept {
        return m_size;
    }

    std::size_t capacity() const noexcept {
        return m_capacity;
    }

    ~ChunkList() {
        delete[] m_chunk;
    }
};


// ------------------------------------------------ harness, don't change ------------------------------------------------

static_assert(std::is_nothrow_move_constructible_v<ChunkList>, "moving a ChunkList must promise not to throw");
static_assert(!std::is_copy_constructible_v<ChunkList>, "copying a ChunkList is deleted in this exercise");

int g_failed = 0;
void check(bool ok, const char* what) {
    std::printf("  %s %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok) ++g_failed;
}

// chunk i is 4 bytes of the letter 'a' + i
ChunkList make_list(int n) {
    ChunkList list;
    for (int i = 0; i < n; ++i) list.push_back(Buffer(4, char('a' + i)));
    return list;
}

bool holds(const ChunkList& list, const char* letters) {
    std::size_t n = 0;
    for (; letters[n] != '\0'; ++n)
        if (n >= list.size() || list[n].first() != letters[n]) return false;
    return n == list.size();
}

int main() {
    std::printf("a. pushing chunks that are about to die\n");
    {
        ChunkList list;
        g_copies = g_moves = 0;
        for (int i = 0; i < 8; ++i) list.push_back(Buffer(1024, 'x'));
        std::printf("  8 pushes: %d copies, %d moves, capacity %zu\n", g_copies, g_moves, list.capacity());
        check(g_copies == 0, "0 copies");
        check(list.size() == 8 && list.capacity() == 8, "size 8, capacity 8");
    }

    std::printf("b. pushing a chunk still in use\n");
    {
        ChunkList list;
        Buffer keep(16, 'k');
        g_copies = g_moves = 0;
        list.push_back(keep);
        std::printf("  1 push: %d copies, %d moves\n", g_copies, g_moves);
        check(g_copies == 1, "exactly 1 copy");
        check(keep.size() == 16 && keep.first() == 'k', "the original is unchanged");
    }

    std::printf("c. pushing the list's own element when it's full\n");
    {
        ChunkList list = make_list(4);             // a b c d, capacity 4: the next push grows it
        list.push_back(list[0]);
        check(holds(list, "abcda"), "holds a b c d a");
    }

    std::printf("d. moving a list\n");
    {
        ChunkList a = make_list(5);
        g_copies = g_moves = 0;
        ChunkList b = std::move(a);
        ChunkList c;
        c = std::move(b);
        check(g_copies == 0 && g_moves == 0, "0 Buffer copies and 0 Buffer moves");
        check(holds(c, "abcde") && a.size() == 0 && b.size() == 0, "the sources are empty");
        a.push_back(Buffer(4, 'n'));
        check(holds(a, "n"), "a moved-from list can be used again");
    }

    std::printf(g_failed == 0 ? "ALL PASS\n" : "%d FAILED\n", g_failed);
}
