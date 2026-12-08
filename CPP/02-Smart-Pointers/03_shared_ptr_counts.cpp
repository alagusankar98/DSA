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
// Q1. After tracerObj creation - 1, After Vector push - 2, After tracerObjCopy creation - 3, After tracerObjCopy destruction - 2
// After Vector clear - 1, Within control block after tracerObjCopy creation - 2, After tracerObjCopy destruction - 1
// After function calls - 1
// Q2 - Raw pointer holds just the address size, Unique pointer does the same in this case, since no custom deleter, Shared pointer holds pointer plus a control block
// Q3 - Using make_shared results in lesser allocation since both pointer and control block are done at the same time
// But passing an already created raw pointer to shared_ptr results in a separate allocation for control block, not sure whether the pointer itself is moved or copied & destroyed
// Q4 - Reference function prints 1 but since it cannot modify is this a weak_ptr?
// Value function prints 2 since function argument is essentially a copy now and value gets decremented to 1 on exit
// Q5 - Both use_count 1 since they essentially do not know about other.
// Asan calls heap after use, since destructor for rawTracerCopyObj2 runs first, deleting rawTracerObj. destructor for rawTracerCopyObj runs into heap after use before deletion call
//
// ACTUAL (Dec 8; 0 warnings; the run ends in task E's crash, as intended):
//   Q1. use_count 1 -> 2 (registry) -> 3 (nested copy) -> 2 (scope end) -> 1 (clear); 2 inside the sizes block, 1 after.
//       "Deleted Tracer Object" never printed: E crashed before main's end, where the last owner would have freed it.
//       Nothing freed twice in A. The registry's push_back allocated 16 bytes (room for one shared_ptr).
//   Q2. Raw 8, unique_ptr 8, shared_ptr 16.
//   Q3. sizeof(Tracer) = 32 (just the std::string; short names fit in it with no heap buffer).
//       shared_ptr(new Tracer("n")): 2 allocations, 32 (the Tracer) then 24 (the control block).
//       make_shared<Tracer>("m"):   1 allocation, 48 (control block + Tracer side by side).
//       ("Unique Tracer Object", 20 chars, is too long for the string's inline buffer: its extra 21-byte allocation.)
//   Q4. By const&: 1. By value: 2 inside, back to 1 after the call.
//   Q5. Not printed in this run (both are 1: checked by the assistant). "Deleted Raw Tracer" printed once, then:
//       "AddressSanitizer: SEGV on unknown address 0x00006300000a ... The signal is caused by a READ memory access",
//       in fwrite <- std::__ostream_insert (libstdc++.so) <- Tracer::~Tracer() <- _Sp_counted_ptr::_M_dispose().
//       Not "heap-use-after-free": the freed string was read inside libstdc++.so, which isn't compiled with ASan.
//       The try/catch around E caught nothing: a memory error isn't a C++ exception.

#include <iostream>
#include <string>
#include <memory>
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <new>

void* operator new(std::size_t n) {
    std::printf("  [heap alloc: %zu bytes]\n", n);
    if (void* p = std::malloc(n)) return p;
    throw std::bad_alloc();
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }
struct Tracer {
    public:
        std::string name;
        Tracer(std::string_view name_) : name(name_) {
            std::cout << "Created " << name << std::endl;
        }
        ~Tracer() {
            std::cout << "Deleted " << name << std::endl;
        }
};

void printRef(const std::shared_ptr<Tracer>& tracerObj) {
    std::cout << "Shared Pointer Reference use count" << tracerObj.use_count() << std::endl;
}

void printVal(std::shared_ptr<Tracer> tracerObj) {
    std::cout << "Shared Pointer Value use count" << tracerObj.use_count() << std::endl;
}

int main() {
    std::shared_ptr<Tracer> tracerObj = std::make_shared<Tracer>("Tracer Object");
    std::cout << "Shared Pointer use count" << tracerObj.use_count() << std::endl;
    std::vector<std::shared_ptr<Tracer>> registry;
    registry.push_back(tracerObj);
    std::cout << "Created vector copy" << std::endl;
    std::cout << "Shared Pointer use count" << tracerObj.use_count() << std::endl;
    {
        std::shared_ptr<Tracer> tracerObjCopy = tracerObj;
        std::cout << "Shared Pointer use count" << tracerObj.use_count() << std::endl;
    }
    std::cout << "Controlled Block exit after destroying tracerObjCopy" << std::endl;
    std::cout << "Shared Pointer use count" << tracerObj.use_count() << std::endl;

    registry.clear();
    std::cout << "Clearing vector copy" << std::endl;
    std::cout << "Shared Pointer use count" << tracerObj.use_count() << std::endl;

    {
        Tracer* rawTracerObj = new Tracer("Raw Tracer");
        std::unique_ptr<Tracer> uniqueTracerObj = std::make_unique<Tracer>("Unique Tracer Object");
        std::shared_ptr<Tracer> tracerObjCopy = tracerObj;
        std::cout << "Sizes - Raw Pointer : " << sizeof(rawTracerObj) << " Unique Pointer : " << sizeof(uniqueTracerObj) << " Shared Pointer : " << sizeof(tracerObjCopy) << std::endl;
        std::cout << "Shared Pointer use count" << tracerObj.use_count() << std::endl;
        delete rawTracerObj;
    }
    std::cout << "Controlled Block exit after destroying tracerObjCopy" << std::endl;
    std::cout << "Shared Pointer use count" << tracerObj.use_count() << std::endl;

    {
        printRef(tracerObj);
        printVal(tracerObj);
    }

    std::cout << "Controlled Block exit after function call" << std::endl;
    std::cout << "Shared Pointer use count" << tracerObj.use_count() << std::endl;

    {
        std::shared_ptr<Tracer> p(new Tracer("n"));
        std::cout << "Size - Raw Allocation to Shared : " << sizeof(p);
    }

    {
        auto p = std::make_shared<Tracer>("m");
        std::cout << "Size - make_shared allocation : " << sizeof(p);
    }

    try {
        Tracer* rawTracerObj = new Tracer("Raw Tracer");
        std::shared_ptr<Tracer> rawTracerCopyObj(rawTracerObj);
        std::shared_ptr<Tracer> rawTracerCopyObj2(rawTracerObj);
    } catch (const std::exception& ex) {
        std::cout << ex.what() << std::endl;
    }
}