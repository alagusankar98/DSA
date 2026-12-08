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
//
//
// ACTUAL:
//
