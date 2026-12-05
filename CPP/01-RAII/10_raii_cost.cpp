// [10] What does RAII cost? Compare the machine code of a manual version and an RAII version.
//
// TASK
//   Write four functions in this file (no main needed; compile with -c):
//     manual_lock(std::mutex& m, int& x)  : m.lock(); ++x; m.unlock();
//     raii_lock(std::mutex& m, int& x)    : the same with a std::lock_guard
//     manual_heap(int v)                  : new an int holding v, pass the pointer to use(), delete it
//     raii_heap(int v)                    : the same with std::make_unique<int>(v); pass p.get() to use()
//   Declare use() but DON'T define it:  void use(int*);
//   That stops the compiler from seeing inside it, so it has to assume use() might throw (like a real function in
//   another file), and the optimiser can't delete the allocation.
//
// MEASURE (at -O2, the build that matters for cost)
//   g++ -std=c++20 -O2 -c 10_raii_cost.cpp -o /tmp/cost.o
//   objdump -d -C --no-show-raw-insn /tmp/cost.o | less        (search with /raii_heap)
//   For each pair: count the instructions, then compare them line by line. Where do they differ, and what do the
//   extra instructions do? Look for a function called "[clone .cold]" too.
//   (Or paste the file into godbolt.org, x86-64 gcc, flags -std=c++20 -O2.)
//
// PREDICT (before compiling)
//   * Does raii_lock have more instructions than manual_lock? How many?
//   * Does raii_heap? If it does, what would the extra instructions be for?
//   * If use() throws, what happens to the int in manual_heap? In raii_heap?
//
// PREDICTION: (said before writing it, Dec 5) "It will just be additional overhead compared to a normal free, but
//   it's worth it."
//   RAII locks have lesser instructions than manual lock. Mainly the removal of free/delete
//   raii_heap has an extra get whenever ptr needs to be used.
//   If use throws, ptr leaks in manual. ptr gets cleaned up in unique ptr's destructor in case of use() throw in raii_heap
// ACTUAL: (measured by the assistant, Dec 5: GCC 11, -O2, objdump -dr)
//   * As written it doesn't compile: the second function is also named manual_lock ("redefinition of 'void
//     manual_lock(std::mutex&, int&)'"). Measured with that one renamed to raii_lock.
//   * Locks: manual_lock and raii_lock are IDENTICAL, instruction for instruction: call pthread_mutex_lock, test
//     the result (throw std::system_error if it failed), addl $1 to x, then jump to pthread_mutex_unlock. The
//     lock_guard's constructor and destructor are inlined into exactly the two calls written by hand.
//   * Heap, normal path: the same calls in the same order: operator new(4), store v, call use, jump to operator
//     delete(p, 4). p.get() costs nothing (p is already in a register). The one difference: raii_heap saves and
//     restores one more register (push/pop %r12): 2 instructions.
//   * The extra code is a LANDING PAD: 3 instructions at the end of raii_heap plus 5 in "raii_heap(int) [clone
//     .cold]", placed in .text.unlikely. It runs only if use() throws: operator delete(p, 4), then _Unwind_Resume
//     (carry on unwinding). manual_heap has no landing pad at all: if use() throws, its int leaks.
#include <mutex>
#include <memory>

void use(int*);

void manual_lock(std::mutex& m, int& x) {
    m.lock(); ++x; m.unlock();
}

void manual_raii(std::mutex& m, int& x) {
    std::lock_guard<std::mutex> lockMutex(m);
    ++x; 
}

void manual_heap(int v) {
    int* ptr = new int(v);
    use(ptr);
    delete ptr;
}

void raii_heap(int v) {
    auto ptr = std::make_unique<int>(v);
    use(ptr.get());
}