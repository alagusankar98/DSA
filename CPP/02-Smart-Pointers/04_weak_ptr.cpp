// [4] Experiment (stage 2): std::weak_ptr: breaking a shared_ptr cycle, "is it still alive?", and what a weak_ptr
//     keeps alive. MY CODE goes below.
// Build: g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined 04_weak_ptr.cpp && ./a.out
//
// READ FIRST:
//   * learncpp 22.7  https://www.learncpp.com/cpp-tutorial/circular-dependency-issues-with-stdshared_ptr-and-stdweak_ptr/
//       All of it.
//   * cppreference https://en.cppreference.com/w/cpp/memory/weak_ptr : the description at the top, and the member
//       list (lock, expired, use_count, reset). Note which operators it has and which it doesn't.
//   * Look back at [3]'s Q2: what the control block holds. You'll need the second count now.
//
// TASKS
//   A. A cycle. struct Node { std::string name; std::shared_ptr<Node> partner; } with a printing constructor and
//      destructor. In a function make_cycle() (its own function, called from main, not written inside main), make
//      two Nodes with make_shared, point each one's partner at the other, and print both use_count()s.
//   B. The same in make_weak_pair(), but a struct WNode whose partner is a std::weak_ptr<WNode>. Print both
//      use_count()s, and print a's partner's name, reached through the weak_ptr.
//   C. [1]'s case c, fixed. Config { std::string host; int port; } made with make_shared. A Watcher holds a
//      std::weak_ptr<Config>; its report() prints the port if the Config is still alive, or "gone" if not.
//        1. report(), then reset the owner, then report() again.
//        2. Make a new Config and Watcher. Inside report(), after getting access to the Config and before printing,
//           reset the owner (pass the owner in by reference so report() can do it). Then print the port.
//        3. Write `w->port` once (w a weak_ptr<Config>), note the compiler error, comment it out.
//   D. Who frees the memory. Paste the measuring helper below. struct Big { char buf[1000]; } with a printing
//      destructor. Each in its own { } scope, with a printed line before each step:
//        1. auto s = std::make_shared<Big>();   std::weak_ptr<Big> w = s;   "reset"   s.reset();   "end of scope"
//        2. std::shared_ptr<Big> s(new Big);    std::weak_ptr<Big> w = s;   "reset"   s.reset();   "end of scope"
//
// MEASURING HELPER (the assistant's, not part of the exercise; needs <cstdio>, <cstdlib>, <new>). Prints every
// allocation and every free with its address, so you can match them up:
//   void* operator new(std::size_t n) {
//       void* p = std::malloc(n);
//       if (!p) throw std::bad_alloc();
//       std::printf("  [alloc %zu bytes at %p]\n", n, p);
//       return p;
//   }
//   void operator delete(void* p) noexcept { std::printf("  [free %p]\n", p); std::free(p); }
//   void operator delete(void* p, std::size_t) noexcept { std::printf("  [free %p]\n", p); std::free(p); }
//
// PREDICT BEFORE RUNNING:
//   Q1. A: the two use_count()s. When make_cycle() returns, do the destructors print? Does LeakSanitizer report
//       anything at the end, and if so, how many bytes in how many objects?
//   Q2. B: the two use_count()s. Which destructors print, and in what order?
//   Q3. C1: what report() prints before and after the reset. C3: why does weak_ptr refuse ->, when shared_ptr has it?
//   Q4. C2: the owner is reset while report() is using the Config. Does the Config die at the reset line? Is
//       printing the port afterwards safe?
//   Q5. D: in each of the two scopes, on which printed line does ~Big appear, and on which line are its 1000 bytes
//       freed? If the two scopes differ, why? (Use [3]'s Q3: where each one's control block lives.)
//
// PREDICTION:
//
//
// ACTUAL:
//
