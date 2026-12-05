// [7] Stage 3: the Rule of 3 with a real copy (deep copy, not = delete). Do it cold, ~30 min, like an interview; then stage 4 follow-ups on it.
//
// TASK
//   Write class Buffer, which owns a heap array of chars.
//   1. Buffer(std::size_t n, char fill): allocate n chars, all set to fill. Members: a char* and the size.
//   2. ~Buffer(): free the array.
//   3. Copy constructor: a DEEP copy (its own new array with the same contents).
//   4. Copy assignment: a = b must
//        - leave a with its own copy of b's contents (any sizes: smaller, equal, bigger),
//        - work for a = a,
//        - leave a UNCHANGED if allocating the new array throws (the "strong guarantee").
//   5. size(), operator[] (const and non-const), and print() for the harness.
//   Do all allocation through one helper you write, char* alloc(std::size_t n), which throws std::bad_alloc
//   when a global bool fail_next_alloc is true (and resets it). That lets the harness force a failure.
//
// TEST HARNESS (yours, in main)
//   a. Buffer a(3,'x'); Buffer b = a; change b[0]. Print both: a must be unchanged.
//   b. Buffer c(5,'y'); c = a; then change a[0]. Print both: c must be unchanged.
//   c. a = a; print a.
//   d. Buffer d(4,'z'); set fail_next_alloc = true; try { d = a; } catch the bad_alloc; print d: still "zzzz".
//
// DONE WHEN
//   * a-d print what's described; clean under ASan/UBSan; 0 warnings with -Wall -Wextra.
//
// PREDICT (before writing the copy members)
//   * With only the constructor and destructor (no copy members), what does case a do, and what does ASan report,
//     at which line?
//   * The naive assignment is "delete[] mine; allocate; copy". What happens in c with it? And in d: what is left in
//     d after the throw, and what happens when d's destructor runs?
//   * What order of steps makes both c and d safe without an if (this == &other) check?
//
// PREDICTION:
//
// ACTUAL:
//
// Build: g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined 07_buffer_rule_of_3.cpp && ./a.out

#include <iostream>

bool fail_next_alloc = false;

char* alloc(std::size_t n) {
    if(fail_next_alloc) {
        fail_next_alloc = false;
        throw std::bad_alloc();
    }
    char* ptr = new char[n];
    return ptr;
}

class Buffer {
    private:
        char* head_;
        std::size_t size_;
    public:
        Buffer(std::size_t n, char fill) : head_(alloc(n)), size_(n) {
            for(std::size_t i = 0; i < n; i++){
                head_[i] = fill;
            }
        }

        std::size_t size() const {
            return size_;
        }

        const char& operator[](std::size_t i) const {
            return *(head_ + i);
        }

        char& operator[](std::size_t i) {
            return *(head_ + i);
        }

        Buffer(const Buffer& buf) : size_(buf.size()), head_(alloc(buf.size())) {
            for(std::size_t i = 0; i < buf.size(); i++) {
                head_[i] = buf[i];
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

        ~Buffer() {
            delete[] head_;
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