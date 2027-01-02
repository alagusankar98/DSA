# Object model: vtables, virtual destructors, slicing, struct layout

> **Topic 4 of the Modern C++ track** (`roadmap.md` §4). Notes grow as I learn. Experiments are the `.cpp`
> files in this folder, each with an entry in §3.
>
> **Build any experiment with:** `g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined file.cpp && ./a.out`

**Questions I should be able to answer cold by the end:**
1. How did C do "call the right function for this kind of object" (a struct of function pointers), and what does
   `virtual` generate instead: where do the vtable and the vptr live, and what happens at a call?
2. What does a virtual call cost compared with a direct one (an extra load or two, an indirect branch, and no
   inlining), and when does the compiler remove it (`final`, a known type)?
3. Why must a base class that's deleted through a base pointer have a virtual destructor? What happens without one
   (`delete base_ptr;`, or a `unique_ptr<Base>` holding a `Derived`)?
4. What is object slicing, and where does it happen without any warning (a `Base` parameter by value, a
   `std::vector<Base>`, `Base b = derived;`)? How do I store different kinds of objects in one container instead?
5. What does `override` catch that plain `virtual` doesn't, and what does `final` allow?
6. Which version of a virtual function runs when it's called from a constructor or a destructor, and why?
7. How are a struct's members laid out in memory: what are alignment and padding, how does member order change
   `sizeof`, and how do I see it (`sizeof`, `alignof`, `offsetof`)?
8. What does making a class polymorphic cost in size (the vptr, plus the padding it causes), and when does that
   matter (millions of small objects, cache lines)?
9. An object that needs a `shared_ptr` to itself (to register itself, or hand itself to a callback): why is
   `std::shared_ptr<T>(this)` wrong, and how does `std::enable_shared_from_this` fix it?

**Prerequisites:** [`PREREQUISITES.md`](PREREQUISITES.md), inheritance (learncpp 24.1–24.5, 24.7, plus a drill),
before stage 1's demo. No earlier topic covered it. `virtual`, `override` and the vtable (learncpp chapter 25) *are* this
topic, so they're not prerequisites. Struct padding is [13.11](https://www.learncpp.com/cpp-tutorial/struct-miscellany/),
read with question 7. **Not in scope:** multiple and virtual inheritance (the diamond), RTTI beyond a mention; they go
to Carry-forward if they come up.

**Already seen in DSA (fold these in first):**
* `NeetCode/17-Intervals/README.md` `[6]` Minimum Interval to Include Each Query: `pair<int, size_t>` is 16 bytes,
  4 of them padding (measured); a `uint32_t` index would make it 8. That's question 7, met once already.

**Already seen in C++:**
* `CPP/02-Smart-Pointers/README.md` `[3]`: the `shared_ptr` control block holds **a vtable pointer** (8 of its 24
  bytes), because how to destroy the object is chosen at run time. The first vptr I measured.
* `CPP/02-Smart-Pointers/README.md` `[6]`: a manager notifying checkers of *different* types needed "a common base
  class (→ Object model)"; that's this topic's running problem (below).
* `CPP/02-Smart-Pointers/README.md` `[5]`, `[2]`: `sizeof` measurements (`Buffer` 16; a function-pointer deleter makes
  `unique_ptr` 16, an empty struct deleter keeps it 8). Layout reasoning already started there.
* `CPP/03-Move-Semantics/README.md` `[5]` 4 and §4: `sizeof(Packet)` 4128 vs 56, `sizeof(Record)` 296: an object's
  size is what every copy and move pays.
* `CPP/01-RAII/README.md` §1.6: the five special members; a destructor is one of them, and making it `virtual` changes
  what the compiler generates (ties to `CPP/03-Move-Semantics/README.md` §1.5: a declared destructor suppresses the moves).

**Anchor for stage 1:** 02's config manager, extended. A server reloads its config and must notify components of
**different kinds** (a health checker, a cache, a metrics exporter), each reacting in its own way and each owning its
own resources. First the C way, which I know: a struct with a table of function pointers, filled in by hand, one per
kind. Then the naive C++ port, where it visibly breaks: **(a)** the manager owns the components through
`unique_ptr<Component>`, and deleting a derived one through the base skips its destructor (LeakSanitizer reports what
it owned); **(b)** the components are kept in a `std::vector<Component>` by value, and every one reacts as the base
class does (slicing, no warning). Then the fix I choose, and what it costs: the vptr in every object (`sizeof`), and the
call going through a table. Struct layout (questions 7–8) enters when the component list grows large enough for
size to matter.

**Carry-forward:**
* **From 02:** `std::enable_shared_from_this` (question 9): `std::shared_ptr<T>(this)` is 02 `[3]`'s
  two-control-blocks bug in disguise; the fix inherits from `std::enable_shared_from_this<T>`. Needed inheritance,
  hence here.
* **From 02:** deleting through a base-class pointer (`unique_ptr<Base>` holding a `Derived`) needs a virtual
  destructor (question 3; the anchor's case a).
* **Elsewhere, not this topic:** the atomic reference count → Concurrency; forwarding references, `std::forward`,
  `emplace_back` → Templates (from 03).

**Sources:** learncpp.com (main text) · cppreference (exact rules) · CppCon "Back to Basics" talks (tired blocks) · an LLM as quizmaster, with every claim checked by an experiment.

---

## 1. Core Fundamentals

*(One story, written as the topic goes: the pain (the right behaviour per kind of object, without a hand-kept table;
objects deleted or copied as the wrong type) → the fix → how I used it → what it costs, each section pointing to the
file where I did it. At the close, the answers to the cold questions go under them at the top.)*

## 2. Quick Reference

*(Rules and a cheat sheet, filled in as I learn.)*

### My answer in 2–3 sentences

*(Interview answers to the questions at the top. I attempt each one first; each note says what came from my attempt and
what was corrected.)*

---

## 3. Experiments & Lessons

*(One `### [N] Name` block per `.cpp` file or drill: what I tested, my prediction, what actually happened, why, and the lesson.)*

---

## 4. Capstone

*(Added at the end of the topic, designed from this topic, not copied from earlier capstones' shape. The problem
statement goes here, then the review outcome.)*
