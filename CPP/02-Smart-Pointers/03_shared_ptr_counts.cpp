// [3] Experiment (stage 2): std::shared_ptr: the reference count, the control block, what it costs. MY CODE goes below.
// Build: g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined 03_shared_ptr_counts.cpp
// Run:   ./a.out      (tasks A-D)
//        ./a.out e    (task E only: ASan stops the program at its first memory error)
//
// READ FIRST:
//   * learncpp 22.6  https://www.learncpp.com/cpp-tutorial/stdshared_ptr/
//       All of it. Skim "Shared pointers can be created from unique pointers" (it uses std::move: topic 3).
//       "Digging into std::shared_ptr" is the control block; "The perils of std::shared_ptr" is task E.
//   * cppreference https://en.cppreference.com/w/cpp/memory/shared_ptr : the "Implementation notes" section only
//       (what a shared_ptr holds, and what the control block holds).
//
// TASKS
//   Write a struct Tracer { std::string name; ... } whose constructor and destructor each print a line with the name.
//   A. Make one with std::make_shared. Then share it: copy it into a std::vector<std::shared_ptr<Tracer>> registry,
//      and into a second shared_ptr inside a nested { } scope. Print use_count() after every step, including after
//      the nested scope ends and after registry.clear(). Mark in the output exactly where ~Tracer prints.
//      (This is [1]'s case b, registry + caller, done with shared ownership.)
//   B. Print sizeof of: a raw Tracer*, a std::unique_ptr<Tracer>, a std::shared_ptr<Tracer>.
//   C. Paste the measuring helper below (the assistant's, not part of the exercise: it replaces the global operator
//      new so every heap allocation prints its size). Then, each in its own { } scope, print a label and create:
//        1. std::shared_ptr<Tracer> p(new Tracer("n"));
//        2. auto p = std::make_shared<Tracer>("m");
//      Also print sizeof(Tracer) once, so you can tell which allocation is which.
//   D. Write two functions, one taking std::shared_ptr<Tracer> by value and one by const reference. Each prints
//      use_count() of its parameter. Call both with the same shared_ptr.
//   E. (only when argv[1] is "e") Tracer* raw = new Tracer("x"); then build two shared_ptrs, each from raw.
//      Print both use_count()s, then let them go out of scope.
//
// MEASURING HELPER (copy it in above main; it needs <cstdio>, <cstdlib>, <new>):
//   void* operator new(std::size_t n) {
//       std::printf("  [heap alloc: %zu bytes]\n", n);
//       if (void* p = std::malloc(n)) return p;
//       throw std::bad_alloc();
//   }
//   void operator delete(void* p) noexcept { std::free(p); }
//   void operator delete(void* p, std::size_t) noexcept { std::free(p); }
//   It prints *every* allocation in the program, so the vector in A shows up too. Keep names short (a few letters),
//   so std::string doesn't allocate for them and muddy C's numbers.
//
// PREDICT BEFORE RUNNING:
//   Q1. A: use_count() after each step, and on which line ~Tracer prints. Does anything get freed twice?
//   Q2. B: the three sizes in bytes. What could a shared_ptr hold besides the pointer?
//   Q3. C: how many heap allocations does each of the two lines make, and roughly how big is each (compare with
//       sizeof(Tracer))? What is the extra one for?
//   Q4. D: use_count() inside each function. Which call does more work, and what work?
//   Q5. E: the two use_count()s. What happens when they go out of scope, and what will ASan call it?
//       (Look back at [1]'s Q3 before you answer the second part.)
//
// PREDICTION:
//
//
// ACTUAL:
//
