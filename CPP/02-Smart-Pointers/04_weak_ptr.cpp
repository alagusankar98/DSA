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
//   C. [1]'s case c, rewritten (a new function; don't edit [1]'s file). In [1], the owner was a raw Config* and it freed
//      the Config with `delete cfg;`. Now the owner is a std::shared_ptr<Config> made with make_shared, and the way an
//      owner gives the object up is `owner.reset();` (it empties the shared_ptr; if it was the last owner, the Config
//      is destroyed right there). That reset is the new version of [1]'s delete.
//      The Watcher now holds a std::weak_ptr<Config> instead of a Config*; its report() prints the port if the Config
//      is still alive, or "gone" if not.
//        1. Same order as [1]'s case c: w.report(); then owner.reset(); then w.report() again.
//        2. A fresh owner and Watcher. Give report() the owner by reference as a parameter, and inside report(),
//           after it has got access to the Config but before it prints, call owner.reset(). Then print the port.
//           (Simulates the owner letting go while the watcher is in the middle of using it.)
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
//  Q1. make_cycle() leaks both obj1 and obj2. Counts for both would be 2 before function exit and after destructor, 1.
//  Leak Sanitizer will report for both member pointer plus control block for each as not cleared (2 times 48 bytes?)
//  No, scratch that. Even the string member does not get destroyed, so leak will be more.
//  Q2. make_weak_pair() counts both as 1, since shared_ptr control block does not increment on a weak ptr.
// obj1Partner gets destroyed first, which referenced obj2
// obj2 count decrements by 1
// obj2 destructor called. Count reaches 0, so obj2 destroyed.
// obj1 destructor called, count reaches 0 and destroyed
// Q3.  C1: report() will print port before reset and report() will print out of scope after reset
// C3: shared_ptr has a guarantee that it's the owner and it gets destroyed once reference count reaches 0
// But weak_ptr does not have that guarantee and has to first upgrade to shared_ptr to see if the memory is still
// alive using lock(), which will fail if it is not?
// C2: I think reset just lowers the count to 0, but the object itself is still alive?
// Q5: No idea
// ACTUAL (Dec 8; 0 warnings, clean under ASan/UBSan apart from task A's leak, which is the point):
//   Q1. "Make Shared Pair : 2  2"; no "Destroyed" line for either. LeakSanitizer at exit: 168 bytes in 4 allocations,
//       all "Indirect leak": 2 x 64 (each make_shared block: 16 control block + 48 Node) and 2 x 20 (each name's
//       heap buffer: 19 chars is too long for the string's inline 15).
//   Q2. "Make Weak Pair : 1  1"; after obj1->partner.lock(): "1  2". At the end: Destroyed (obj2: its string
//       ...0d0 is freed), Destroyed (obj1), then obj2's block ...140 is freed only now, then obj1's string and block.
//   Q3. C1 (done with a scope end instead of owner.reset(); same effect): "watcher sees port 6379", then "Watched
//       memory went out of scope". C3 and C2 aren't in this file; checked by the assistant in scratch:
//       C3: "error: base operand of '->' has non-pointer type 'std::weak_ptr<Config>'".
//   Q4. C2 (assistant's scratch run): holding `auto p = watched.lock()`, owner.reset() takes the count 2 -> 1, the
//       Config lives, the port prints 6379, ~Config runs at the end of the if. Checking only expired() and then
//       resetting: ~Config runs at the reset, and a lock() after it returns nullptr.
//   Q5. Big has no printing destructor here, so only the frees show.
//       make_shared: alloc 1016; "reset"; "end of scope"; free 1016 (after the weak_ptr dies, not at the reset).
//       new:         alloc 1000 + 24; "reset"; free 1000 (at the reset); "end of scope"; free 24.

#include <iostream>
#include <string>
#include <memory>
#include <cstdio>
#include <cstdlib>
#include <new>

void* operator new(std::size_t n) {
      void* p = std::malloc(n);
      if (!p) throw std::bad_alloc();
      std::printf("  [alloc %zu bytes at %p]\n", n, p);
      return p;
  }
  void operator delete(void* p) noexcept { std::printf("  [free %p]\n", p); std::free(p); }
  void operator delete(void* p, std::size_t) noexcept { std::printf("  [free %p]\n", p); std::free(p); }
struct Node {
    std::string name;
    std::shared_ptr<Node> partner;

    Node(std::string_view s) : name(s) {
        std::cout << "Created " << name << std::endl;
    }

    ~Node() {
        std::cout << "Destroyed " << name << std::endl;
    }
};

void make_cycle() {
    std::shared_ptr<Node> obj1 = std::make_shared<Node>("First Shared Object");
    std::shared_ptr<Node> obj2 = std::make_shared<Node>("First Shared Object");

    obj1->partner = obj2;
    obj2->partner = obj1;

    std::cout << "Make Shared Pair : " << obj1.use_count() << "  " << obj2.use_count() << std::endl;
}

struct WNode {
    std::string name;
    std::weak_ptr<WNode> partner;

    WNode(std::string_view s) : name(s) {
        std::cout << "Created " << name << std::endl;
    }

    ~WNode() {
        std::cout << "Destroyed " << name << std::endl;
    }
};

void make_weak_pair() {
    std::shared_ptr<WNode> obj1 = std::make_shared<WNode>("First Shared Object");
    std::shared_ptr<WNode> obj2 = std::make_shared<WNode>("First Shared Object");

    obj1->partner = obj2;
    obj2->partner = obj1;

    std::cout << "Make Weak Pair : " << obj1.use_count() << "  " << obj2.use_count() << std::endl;

    std::shared_ptr<WNode> obj1Partner = obj1->partner.lock();
    std::cout << "Object 1 Partner Name: " << obj1Partner->name;
    std::cout << "Make Weak Pair after shared conversion : " << obj1.use_count() << "  " << obj2.use_count() << std::endl;
}
struct Config {
    std::string host;
    int port;
};

struct Watcher {
    std::weak_ptr<Config> watched;                     // just looks at the config, never frees it
    void report() const {
        if(!watched.expired()){
            std::printf("Case c: watcher sees port %d\n", watched.lock()->port);
        } else {
            std::cout << "Watched memory went out of scope" << std::endl;
        }
    }
};

void case_c() {
    Watcher w;
    {
        std::shared_ptr<Config> cfg = std::make_shared<Config>("cache", 6379);
        w.watched = cfg;
        w.report();
        std::printf("Case c: owner deletes the config\n");
    }
    w.report();                          // nothing told the watcher
}
struct Big { char buf[1000]; };

int main() {
    make_cycle();
    make_weak_pair();
    case_c();

    {
        auto s = std::make_shared<Big>();
        std::weak_ptr<Big> w = s;
        std::cout << "reset" << std::endl;
        s.reset();
        std::cout << "end of scope" << std::endl;
    }

    {
        std::shared_ptr<Big> s(new Big);
        std::weak_ptr<Big> w = s;
        std::cout << "reset" << std::endl;
        s.reset();
        std::cout << "end of scope" << std::endl;
    }
}