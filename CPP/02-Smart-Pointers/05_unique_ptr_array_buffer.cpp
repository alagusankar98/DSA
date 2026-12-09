// [5] Experiment (stage 2): std::unique_ptr<T[]> as an owning member: RAII's Buffer, rebuilt. MY CODE goes below.
//     (The last Carry-forward item from 01-RAII: `[9]` Q2's "the ready-made member is std::unique_ptr<char[]>".)
// Build: g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined 05_unique_ptr_array_buffer.cpp
// Run:   ./a.out      (tasks A and B)
//        ./a.out c    (task C only: ASan stops the program at its first memory error)
//
// READ FIRST:
//   * learncpp 22.5, "std::unique_ptr and arrays" (re-read; it's short).
//   * cppreference https://en.cppreference.com/w/cpp/memory/unique_ptr/make_unique : the difference between
//     make_unique<T[]>(n) and make_unique_for_overwrite<T[]>(n) (C++20).
//   * Your own CPP/01-RAII/07_buffer_rule_of_3.cpp and README [7]: what each special member did there.
//
// TASKS
//   A. Copy Buffer (and alloc() / fail_next_alloc) from 01-RAII's 07 into this file. Change head_ from char* to
//      std::unique_ptr<char[]>, and delete ~Buffer() entirely.
//        1. First also delete your copy constructor and copy assignment, so Buffer declares none of them. Write
//           `Buffer b = a;` once, note the compiler error, then comment it out.
//        2. Put the copy constructor (deep copy) and copy assignment (copy-and-swap) back, adapted to the new member.
//           To swap two unique_ptrs, use the member function: head_.swap(other.head_).
//        3. Run 07's cases a-d (copy, assign, self-assign, forced bad_alloc during assignment) and print as 07 did.
//   B. Print sizeof(Buffer). (07's version: a char* and a size_t.)
//   C. (only when argv[1] is "c") The wrong form: std::unique_ptr<char> p(new char[16]); (no [] in the type).
//   D. Allocation cost. In a separate scratch file (not this one), write two functions that each return a
//      std::unique_ptr<char[]> of n chars all set to 'x' with std::memset: one allocates with
//      std::make_unique<char[]>(n), the other with std::make_unique_for_overwrite<char[]>(n). Then:
//        g++ -std=c++20 -O2 -S scratch.cpp -o - | grep call
//      and count the memset calls in each function.
//
// PREDICT BEFORE RUNNING:
//   Q1. A1: what does the compiler say about `Buffer b = a;`, and why? Of RAII's five special members, which do you
//       still have to write in A2, and why is the destructor no longer one of them?
//   Q2. A3: do cases a-d print the same as in 07, including d (the strong guarantee)? Can head_.swap() throw?
//   Q3. B: sizeof(Buffer), compared with 07's.
//   Q4. C: does it compile? What happens at the end of the scope, and what will ASan call it?
//   Q5. D: how many memset calls in each function? Why would make_unique<char[]>(n) do any extra work?
//
// PREDICTION:
// Q1. Destructor is not needed since unique_ptr's default destructor frees each node
// 
// Q2: Exactly the same
// Q3: Exactly the same since default destructor is used and member takes up same space?
// No idea on others
// ACTUAL (Dec 8; 0 warnings, clean under ASan/UBSan):
//   Q1. A1 isn't in this file; the assistant's scratch run of this Buffer with both copy members removed:
//       "error: use of deleted function 'Buffer::Buffer(const Buffer&)'" / "note: 'Buffer::Buffer(const Buffer&)' is
//       implicitly deleted because the default definition would be ill-formed". Written in A2: copy constructor and
//       copy assignment; no destructor.
//   Q2. a: "aaa" / "baa"; b: "aaa" / "caa"; c: "aaa"; d: "std::bad_alloc" then "zzzz". Same as 07, strong guarantee held.
//   Q3. sizeof(Buffer) = 16, the same as 07's char* + size_t (16).
//   Q4. C isn't in this file; scratch run: compiles with 0 warnings, then at scope end
//       "AddressSanitizer: alloc-dealloc-mismatch (operator new [] vs operator delete)".
//   Q5. D, scratch run at -O2: make_unique<char[]>(n) + memset -> 2 memset calls; make_unique_for_overwrite -> 1.

#include <iostream>
#include <string>
#include <memory>
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <new>
#include <memory>
bool fail_next_alloc = false;

std::unique_ptr<char[]> alloc(std::size_t n) {
    if(fail_next_alloc) {
        fail_next_alloc = false;
        throw std::bad_alloc();
    }
    std::unique_ptr<char[]> ptr = std::make_unique<char[]>(n);
    return ptr;
}

class Buffer {
    private:
        std::unique_ptr<char[]> head_;
        std::size_t size_;
    public:
        Buffer(std::size_t n, char fill) : head_(alloc(n)), size_(n) {
            for(std::size_t i = 0; i < n; i++){
                head_.get()[i] = fill;
            }
        }

        std::size_t size() const {
            return size_;
        }

        const char& operator[](std::size_t i) const {
            return *(head_.get() + i);
        }

        char& operator[](std::size_t i) {
            return *(head_.get() + i);
        }

        Buffer(const Buffer& buf) : head_(alloc(buf.size())), size_(buf.size()) {
            for(std::size_t i = 0; i < buf.size(); i++) {
                head_.get()[i] = buf[i];
            }
        }

        Buffer& operator=(const Buffer& buf) {
            Buffer bufCopy(buf);
            std::swap(bufCopy.head_, head_);
            std::swap(bufCopy.size_, size_);
            return *this;
        }

        void print() const {
            for(std::size_t i = 0; i < size_; i++) {
                std::cout << head_[i];
            }
            std::cout << std::endl;
        }
};

int main() {
    //   a. Buffer a(3,'x'); Buffer b = a; change b[0]. Print both: a must be unchanged.
    Buffer a(3,'a');
    Buffer b = a; // Copy Constructor
    b[0] = 'b';
    a.print();
    b.print();
    //   b. Buffer c(5,'y'); c = a; then change a[0]. Print both: c must be unchanged.
    Buffer c(5,'y');
    c = a; // Copy Assignement operator
    c[0] = 'c';
    a.print();
    c.print();
    //   c. a = a; print a.
    a = a;
    a.print();
    //   d. Buffer d(4,'z'); set fail_next_alloc = true; try { d = a; } catch the bad_alloc; print d: still "zzzz".
    Buffer d(4,'z');
    fail_next_alloc = true;
    try { 
        d = a; 
    } catch (const std::exception& ex) {
        std::cerr << ex.what() << std::endl;
    }
    d.print();
}