// [6] Capstone (stage 5): debug a log pipeline that copies what it should move. Cold and unassisted.
//
// THE PAIN: everything this topic fixed, in one program. It compiles, runs and prints the right checksum, and it
// still copies log payloads it should hand over, and leaves moved-from batches lying about their contents.
// Only the counters show it.
//
// TOPIC MAP: what I do, and the README cold questions it serves (numbers from the list at the top).
//   Find and fix every planted bug in THE PIPELINE ..................... 1-8 (each bug is one of them)
//   DONE WHEN a: 0 Payload copies ...................................... 1, 2, 3, 5, 6, 8
//   DONE WHEN b: every moved-from Batch is empty ....................... 4
//   DONE WHEN c: 0 warnings (GCC flags one of the bugs) ................ 7
//   Q1 ..... 6    Q2 ..... 7    Q3 ..... 9
// GIVEN, not the topic: Payload (with its counters) and the harness. Don't change either.
//
// THE PROGRAM: a producer builds Batches of Records; each Batch is pushed into a Queue; a consumer pops them and adds
// up a checksum. A Record carries a Payload (4 KiB of log text on the heap). Nothing needs copying: every Record,
// Batch and Payload is used by one stage at a time, then handed on.
//
// TASK: change only the code between the "THE PIPELINE" markers so the harness ends with "ALL PASS". Keep every
// function and type; you may change signatures, add or remove special members, and change bodies.
//
// DONE WHEN (the harness checks each one)
//   a. 0 Payload copies, over the whole run.
//   b. Every Batch the harness has moved from reports size 0 and bytes 0.
//   c. 0 warnings with -Wall -Wextra, clean under ASan/UBSan/LSan.
//   d. The checksum is right.
//   Some bugs hide others: fixing one can make a count go UP before it goes down. Fix, rerun, repeat.
//   The Batch move count is printed for information only: there's more than one right design.
//
// PREDICT (before changing anything)
//   Q1. Record's destructor is "= default". Does that make Record any different from having no destructor line at all?
//   Q2. make_batch() ends in "return std::move(b);". How many Batch moves does that one line cost, and how many
//       would "return b;" cost?
//   Q3. Record also has a 256-byte header stored inside it (std::array). When the bugs are fixed, is moving a
//       Record as cheap as moving its Payload? Why or why not?
//
// PREDICTION:
//  Q1. I think, no. If I'm wrong, then Compiler does not generate moves, but copy exists.
//  Q2. Just one on the std::vector<> member, which triggers move on the Record as well.
//  Q3. Record is costly compared to Record, because array is just a continuous element without a separate container like vector
//
// ACTUAL: (filled in by the assistant from my runs)
//  ALL PASS, 0 warnings, sanitizer-clean. Payload copies 167 -> 0. All 8 planted bugs fixed (list in README section 4).
//  Q1. Wrong: "= default" is still user-declared, so the moves aren't declared. With only that bug left: 72 copies.
//  Q2. Half: 1 Batch move per call with std::move, 0 with "return b;". But the vector move doesn't move the Records:
//      Payload moves were 12 either way.
//  Q3. Right: sizeof(Record) 296 vs sizeof(Payload) 32; the 256-byte header is copied by every Record move.
//
// Build: g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined 06_capstone_pipeline.cpp && ./a.out

#include <array>
#include <cstddef>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

// ------------------------------------------ GIVEN: Payload, with counters ------------------------------------------

int g_payload_copies = 0;      // Payload copy constructor + copy assignment
int g_payload_moves = 0;       // Payload move constructor + move assignment
int g_batch_moves = 0;         // Batch's move constructor (counted in THE PIPELINE, keep that line)

class Payload {
    std::string text_;         // 4 KiB: always on the heap
public:
    explicit Payload(char c) : text_(4096, c) {}
    Payload(const Payload& o) : text_(o.text_) { ++g_payload_copies; }
    Payload(Payload&& o) noexcept : text_(std::move(o.text_)) { ++g_payload_moves; }
    Payload& operator=(const Payload& o) { text_ = o.text_; ++g_payload_copies; return *this; }
    Payload& operator=(Payload&& o) noexcept { text_ = std::move(o.text_); ++g_payload_moves; return *this; }
    ~Payload() = default;
    std::size_t size() const { return text_.size(); }
    char first() const { return text_.empty() ? '-' : text_[0]; }
};

// ================================================ THE PIPELINE ==========================================================

struct Record {
    int id;
    std::array<char, 256> header{};
    Payload payload;

    Record(int i, char c) : id(i), payload(c) { header[0] = c; }
    // ~Record() = default;
};

class Batch {
    std::vector<Record> records_;
    std::size_t bytes_ = 0;                          // total payload bytes in records_
public:
    Batch() = default;
    Batch(const Batch&) = default;
    Batch& operator=(const Batch&) = default;
    Batch(Batch&& other) noexcept : records_(std::move(other.records_)), bytes_(std::exchange(other.bytes_, 0)) { ++g_batch_moves; }
    Batch& operator=(Batch&& other) noexcept {
        if(&other == this) return *this;
        records_.clear();

        records_ = std::move(other.records_);
        bytes_ = std::exchange(other.bytes_, 0);

        ++g_batch_moves;
        return *this;
    }
    ~Batch() = default;

    void add(Record&& r) {
        bytes_ += r.payload.size();
        records_.push_back(std::move(r));
    }
    std::size_t size() const { return records_.size(); }
    std::size_t bytes() const { return bytes_; }
    long checksum() const {
        long sum = 0;
        for (const Record& r : records_) sum += r.id * 31 + r.payload.first() + r.header[0];
        return sum;
    }
};

Batch make_batch(int first_id, int n) {
    Batch b;
    for (int i = 0; i < n; ++i) b.add(Record(first_id + i, char('a' + (first_id + i) % 26)));
    return b;
}

class Queue {
    std::vector<Batch> batches_;
public:
    void push(Batch&& b) { batches_.push_back(std::move(b)); }
    bool empty() const { return batches_.empty(); }
    Batch pop() {
        Batch b = std::move(batches_.back());
        batches_.pop_back();
        return b;
    }
};

// ================================================ END OF THE PIPELINE ===================================================

// ------------------------------------------------ harness, don't change ------------------------------------------------

int g_failed = 0;
void check(bool ok, const char* what) {
    std::printf("  %s %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok) ++g_failed;
}

int main() {
    constexpr int kBatches = 6, kPerBatch = 5;

    Queue queue;
    bool sources_empty = true;
    for (int i = 0; i < kBatches; ++i) {
        Batch b = make_batch(i * kPerBatch, kPerBatch);
        queue.push(std::move(b));
        sources_empty = sources_empty && b.size() == 0 && b.bytes() == 0;   // b was handed over
    }

    long total = 0;
    Batch last;
    while (!queue.empty()) {
        Batch b = queue.pop();
        total += b.checksum();
        last = std::move(b);
        sources_empty = sources_empty && b.size() == 0 && b.bytes() == 0;   // b was handed over again
    }
    Batch taken = std::move(last);
    sources_empty = sources_empty && last.size() == 0 && last.bytes() == 0;

    long expected = 0;
    for (int id = 0; id < kBatches * kPerBatch; ++id) expected += id * 31 + 2 * ('a' + id % 26);

    std::printf("Payload copies %d, Payload moves %d, Batch moves %d (information only)\n",
                g_payload_copies, g_payload_moves, g_batch_moves);
    check(g_payload_copies == 0, "a. 0 Payload copies");
    check(sources_empty, "b. every moved-from Batch is empty (size 0, bytes 0)");
    check(total == expected && taken.size() == kPerBatch, "d. checksum right");
    std::printf("  (c: check the compiler output above for warnings)\n");
    std::printf(g_failed == 0 ? "ALL PASS\n" : "%d FAILED\n", g_failed);
}
