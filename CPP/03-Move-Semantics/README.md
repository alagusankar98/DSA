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

*(One `### [N] Name` block per `.cpp` file or drill: what I tested, my prediction, what actually happened, why, and the lesson.)*

### [1] Anchor: copies nobody needed, and an owner that can't be handed over (`01_anchor_demo.cpp`, the assistant's demo)

**What it tests.** The topic's running problem: a log collector that keeps chunks in a `std::vector`. Act 1 pushes
eight 1 MiB `Buffer`s (my Rule-of-3 class from RAII `[7]`: deep copy, no moves) into a vector with no `reserve`, and
counts deep copies. Act 2 adds `LogFile`, whose copy is deleted (two owners would close one file twice), then returns
one from a factory by name and pushes one into a vector.

| Q | My prediction | Actual | Verdict |
| - | ------------- | ------ | ------- |
| 1. deep copies for 8 pushes | 8: `push_back` takes a reference, then copies the temporary into the vector | **15** copies, 15 MiB copied to store 8 MiB | **half**: those 8 are right, the 7 from growth were missed |
| 2. what happens to the source, and what instead? | it's a temporary, discarded right after; move it with `std::move`. But `Buffer` has no move constructor: would that even work? | the source is always destroyed right after. `push_back(std::move(Buffer(…)))` compiles and **still copies: 15** | **right** on the waste; the doubt was the right one |
| 3. why does Act 2 need a copy? | it doesn't, a move would do; but the copies are deleted, so it doesn't compile. Does the compiler generate a move? | no move is generated; both lines fail with `use of deleted function LogFile(const LogFile&)` | **right**; the open question is answered below |

**Why:**
* **Q1, the 7 missing copies.** A vector's elements sit in one block. When it's full, it allocates a bigger one,
  copies every old element across, then destroys the old ones. Capacity went 1 → 2 → 4 → 8, so growth copied
  1 + 2 + 4 = 7. I knew it doubles; I had assumed the old elements get *moved* across. A vector can do that (on one
  condition, for the next experiment), but `Buffer` has only a copy. With `reserve(8)` the count is exactly my 8 (measured). `reserve` removes only the growth copies; the
  copy of each temporary stays.
* **Q2, `std::move` on a class with no move.** `std::move` moves nothing. It only marks the object as "may be moved
  from"; a constructor has to do the work. `Buffer` has none that takes `Buffer&&`, but its copy constructor takes
  `const Buffer&`, which also accepts a temporary. So the call falls back to the copy, with no error and no warning.
  (Writing `std::move` there was redundant anyway: `Buffer(…)` is already a temporary.)
* **Q3, does the compiler generate a move?** Not here, for either class. Declaring a copy constructor, a copy
  assignment (even as `= delete`) or a destructor turns the automatic moves off. The fallback is then the copy:
  `Buffer` has one, so it copies silently; `LogFile`'s is deleted, so it's a compile error.
* **Q3, `return log;`.** With a move constructor present, `return log;` made **0** moves and `return std::move(log);`
  made **1** (measured on a small move-only class). NRVO (named return value optimization) builds the local directly in
  the caller's variable, so nothing is handed over; `std::move` there turns it off. NRVO is optional, though, so a
  usable move or copy constructor must exist even when it's never called. That's why `return log;` fails today.

**The lesson.** In every one of the 15 copies the source died a moment later. A `Buffer` is a pointer and a size, so
the new object could take the pointer and leave the old one empty: 16 bytes instead of 1 MiB. `LogFile` needs the same
handover for correctness, not speed. And `std::move` alone buys neither: the class has to say *how* to hand over.

### [2] Moving the chunks, and why the vector still copied (`02_buffer_moves.cpp`)

**The pain.** `[1]`'s 15 deep copies, each from a chunk that died right after. I gave `Buffer` a move constructor and a
move assignment operator: take the pointer and the size, then reset the source to `nullptr` and 0.

| Q | My prediction | Actual | Verdict |
| - | ------------- | ------ | ------- |
| 1. copies with my first version | 0: there's a move constructor now, so growth moves | **7** (growth: 1 + 2 + 4); the 8 fresh chunks were moved in | **wrong** |
| 2. what happens to the old array in `c = std::move(b)` | `delete[]` it before taking the new one; check for self-assignment first, or the array I'm about to take is gone | 0 copies, no leak | **right** |

**Why the vector copied (worked out with three hints).** `push_back` promises that if growth fails, the vector is left
exactly as it was. Say it's growing from 4 to 8, A and B are done, and constructing C throws:

| | Old block at the throw | Can it keep the promise? |
| - | ---------------------- | ------------------------ |
| growth by copy | A B C D, all intact | yes: throw away the new block |
| growth by move | A and B already emptied | no: some chunks are in the old block, some in the new |

Moving them back is no way out, since that move could throw too. So the vector moves only if the move constructor
promises never to throw: `noexcept`. With it, the copies went from 7 to **0**. The check happens at compile time, on the
**declaration**: the vector can't see that the body only assigns two members.

**Details (measured):**
* The *constructor's* `noexcept` is what growth looks at. On the assignment alone, still 7 copies. Mark both anyway.
* A move-only type has no copy to fall back to, so the vector moves it even without `noexcept`, and gives up the promise.
* `noexcept` is a promise, not a guard: a move that throws anyway ends the program (`std::terminate`).

**Three corrections from before I wrote it:**
* `other` has a name, so inside the function it's an lvalue: `a = other.a` **copies** an RAII member. Use
  `a(std::move(other.a))` in the initializer list. RAII members reset their own source; I reset only the raw ones.
* Leaving `size_` at its old value isn't harmless: the size says 3 and the pointer is null, so `print()` crashed
  (measured). Members of a moved-from object must still agree with each other.
* Forgetting the `nullptr` gives two owners: a use-after-free, which may look fine without ASan, then a double free.

**The lesson.** A move constructor without `noexcept` compiles, runs, and quietly loses its main benefit: the vector goes
back to copying, with no warning. Only counting the copies showed it.

---

## 4. Capstone

*(Added at the end of the topic, designed from this topic, not copied from earlier capstones' shape. The problem
statement goes here, then the review outcome.)*
