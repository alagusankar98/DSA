# Move semantics: rvalue references, `std::move`, copy vs move

> **Topic 3 of the Modern C++ track** (`roadmap.md` §4). Notes grow as I learn. Experiments are the `.cpp`
> files in this folder, each with an entry in §3.
>
> **Build any experiment with:** `g++ -std=c++20 -Wall -Wextra -Werror -g -fsanitize=address,undefined file.cpp && ./a.out`

**Questions I should be able to answer cold by the end:**
* What does copying an owner cost (a deep copy, a count update), and when is that cost pure waste? What problem does
  moving solve that copying can't?
* What is an rvalue, and what does `T&&` bind to? Why is a named `T&&` parameter itself an lvalue?
* What does `std::move` actually do? (It moves nothing.) Why does `std::move` on a `const` object silently copy?
* What does a move constructor do, and what state must the moved-from object be left in? What can I still do with it?
* Why does `std::vector` only use a move constructor marked `noexcept` when it grows, and what happens without it?
* Rule of 5 / Rule of 0 again: when does the compiler generate the moves for me, and what quietly stops it
  (a user-declared destructor or copy)? How do I tell that a "move" was really a copy?
* What does returning a local by value cost (RVO / NRVO, guaranteed elision in C++17), and why does
  `return std::move(local);` make it worse?
* Move-only types (`unique_ptr`, a file owner): how do I hand one over, return one from a factory, and store them in a
  `vector`? How should a function that *keeps* its argument take it (a sink parameter)?
* Is a move always cheap? (A `std::array` member, a short string that fits in the object itself.)

**Prerequisites check (before stage 3):** value categories (lvalue / rvalue, what binds to `T&` and `const T&`) were
drilled in `CPP/01-RAII/PREREQUISITES.md`; `noexcept` was met in RAII §1.2 (as "a promise, not a guard"); the five
special members in RAII §1.6. New here: `T&&` and `std::move` themselves (that's the topic). **Not in scope:**
forwarding references (`template<class T> f(T&&)`) and `std::forward` need templates (topic 9), so they go to
Carry-forward when they come up. Check each exercise against this list before setting it.

**Already seen in DSA (fold these in first):**
* `NeetCode/03-Arrays-Hashing/readme.md` §1 *C++ Quirks*: NRVO (don't `return std::move(result)`), the decision rule
  for when to write `std::move` (only for a named owning object handed to a sink), and `std::move` on `const` copying.
* `NeetCode/03-Arrays-Hashing/readme.md` `[4]` Group Anagrams: `for (const auto& [_, v] : map)` then `std::move(v)`
  silently copied (the re-solve measured moving the groups out properly).
* `NeetCode/10-Heap-Priority-Queue/README.md` §1 *`std::priority_queue` in C++*: pre-size a `vector` yourself and move it into a `priority_queue`.
* `NeetCode/09-Tries/README.md` `[1]`: a `unique_ptr` member makes the class move-only automatically.

**Already seen in C++:**
* `CPP/01-RAII/README.md` §1.6: the five special members and the Rule of 3 / 5 / 0; a user-declared destructor
  suppresses the implicit moves, so `std::move(x)` silently **copies** (`[8]` bug 2, measured).
* `CPP/01-RAII/README.md` `[7]`: my Rule-of-3 `Buffer` with a deep copy, and no moves.
* `CPP/02-Smart-Pointers/README.md` `[7]`: my `ConfigPtr` with copy-and-swap; `registry.push_back(p)` does +1 then −1
  on the count for nothing.
* `CPP/02-Smart-Pointers/README.md` §1.2 and `[6]` Q2: a factory returns `unique_ptr`, and a caller promotes it to
  `shared_ptr` with no `std::move` because the factory's result is a temporary; a named `unique_ptr` needs one.

**Anchor for stage 1:** start from my own RAII `Buffer` (Rule of 3: a deep copy, no moves). Put it in a
`std::vector` that grows, and count the deep copies: every growth step copies every element already there, although
the old elements are destroyed a moment later. That copy is pure waste, and it's the pain this topic fixes. Then the
two dead ends from earlier topics: RAII's `TempFile` (not copyable, no moves) can't be returned from a factory or
stored in a growing `vector`; `ConfigPtr` pays +1/−1 on every `push_back`. The first fix to try, a move constructor,
then shows the trap: `vector` still copies unless the move is `noexcept`.

**Carry-forward:**
* **From 02, open gap (missed three times: `CPP/02-Smart-Pointers/README.md` `[4]`, `[6]` Q4, §4 Q2):** what a
  surviving `weak_ptr` keeps after count 0. The destructor always runs and the control block always stays; only the
  object's own bytes depend on `make_shared` (kept with the block) vs a separate allocation (freed). **Ask it cold in
  this topic's first drill.**
* **From 01:** write `Buffer`'s move constructor and move assignment, and see why `vector` only uses a move
  constructor marked `noexcept` (RAII `[8]`-1's dead end: `TempFile` / `Session` can't be returned or stored).
* **From 02:** moving a counted handle: `ConfigPtr` has only copies, so `push_back` does +1 then −1 for nothing; a move
  constructor hands the two pointers over with no count change.
* `std::enable_shared_from_this` and deleting through a base pointer → Object model; the atomic reference count →
  Concurrency (from 02, not this topic).

**Sources:** learncpp.com (main text) · cppreference (exact rules) · CppCon "Back to Basics" talks (tired blocks) · an LLM as quizmaster, with every claim checked by an experiment.

---

## 1. Core Fundamentals

*(One story, written as the topic goes: the pain (copies nobody needed, owners that can't be handed over) → the fix →
how I used it → what it costs, each section pointing to the file where I did it. At the close, the answers to the cold
questions go under them at the top.)*

## 2. Quick Reference

*(Rules and a cheat sheet, filled in as I learn.)*

### My answer in 2–3 sentences

*(Interview answers to the questions at the top. I attempt each one first; each note says what came from my attempt and
what was corrected.)*

---

## 3. Experiments & Lessons

---

## 4. Capstone

*(Added at the end of the topic, designed from this topic, not copied from earlier capstones' shape. The problem
statement goes here, then the review outcome.)*
