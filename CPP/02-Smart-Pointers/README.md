# Smart pointers: `unique_ptr` / `shared_ptr` / `weak_ptr`

> **Topic 2 of the Modern C++ track** (`roadmap.md` §4). Notes grow as I learn. Experiments are the `.cpp`
> files in this folder, each with an entry in §3.
>
> **Build any experiment with:** `g++ -std=c++20 -Wall -Wextra -fsanitize=address,undefined file.cpp && ./a.out`

**Questions I should be able to answer cold by the end:**
* Who owns a raw `T*` a function hands back? What goes wrong when nobody frees it, and when two places both free it?
* What does `std::unique_ptr` guarantee, why can't it be copied, and what does it cost compared with a raw pointer
  (its size, the code it generates)? What changes when it has a custom deleter?
* How do I wrap a C handle (`FILE*`, `DIR*`, an fd) in a `unique_ptr` so its cleanup function runs on every path?
* What is inside a `std::shared_ptr` (the control block, the strong and weak counts)? What does copying one cost, and why?
* Why `std::make_unique` / `std::make_shared` instead of `new`? What does `make_shared`'s single allocation buy, and
  when does it keep memory alive longer?
* How do two `shared_ptr`s that point at each other leak, and how does `std::weak_ptr` break the cycle?
* "Is the thing my handle points to still alive?" How does `weak_ptr::lock()` answer that, when a raw pointer can't?
* Which one, when: `unique_ptr`, `shared_ptr`, `weak_ptr`, or a plain `T*` / `T&` that doesn't own anything? And
  how should a function take each one as a parameter?
* What goes wrong when two `shared_ptr`s are each built from the same raw pointer?

**Prerequisites check (before stage 3):** `unique_ptr` can't be copied, so handing it over needs `std::move`, which is
topic 3 (Move semantics). Here it is used only as "hand ownership over"; *how* a move works waits for that topic.
Custom deleters need a function-pointer type (`decltype(&fclose)`, familiar from C) or a small struct with
`operator()`. RAII's `PREREQUISITES.md` covered operator overloading but not `operator()`, and lambdas are topic 8. Check the exercise list against this before setting one, and add a
`PREREQUISITES.md` only if something is missing.

**Already seen in DSA (fold these in first):**
* `NeetCode/09-Tries/README.md` `[1]` Implement Trie: the parked `unique_ptr` version (children as
  `std::array<std::unique_ptr<TrieNode>, 26>`, a raw non-owning cursor via `.get()`, the class becomes move-only on its
  own), and why the generated recursive cleanup can overflow the stack on a deep trie.
* `NeetCode/08-Trees/README.md` `[15]` Serialize and Deserialize Binary Tree: `new`-ed nodes the caller must free;
  `unique_ptr` children would make that automatic.
* `NeetCode/03-Arrays-Hashing/readme.md` §1 *C++ Quirks*: `std::move` only when handing a named owning object
  (`unique_ptr` among them) to a sink.

**Already seen in C++:**
* `CPP/01-RAII/README.md` §1.5: the "resource → its owner" table (`unique_ptr` for heap memory, `unique_ptr<FILE, …>`
  for a file, a custom deleter for a C handle), and why a `unique_ptr` member makes the enclosing class move-only.
* `CPP/01-RAII/README.md` §1.4: a raw pointer, reference or iterator can't tell whether its target is still alive.
* `CPP/01-RAII/README.md` §2, the answer on copying a raw-pointer owner: a `shared_ptr` member allows copies that
  *share* the resource, with a reference count deciding who frees it.
* `CPP/01-RAII/README.md` `[9]` Q2: `std::unique_ptr<std::string[]>` as `Buffer`'s array member.
* `CPP/01-RAII/README.md` `[10]`: at `-O2`, `unique_ptr::get()` is free; the only extra code is the landing pad that
  frees on a throw.

**Anchor for stage 1:** a *factory* is just a function that creates something and hands back a pointer to it,
leaving the caller to free it: `opendir` (free with `closedir`), `fopen` (`fclose`), `deserialize` (`delete` every
node). Start from my own capstone's `open_fds()` (`CPP/01-RAII/11_capstone_tempfile_session.cpp`), which calls
`opendir` and has to remember `closedir` by hand: wrap the `DIR*` in a `std::unique_ptr` with `closedir` as its
deleter, so no `return` path can skip it. Then a factory returning a raw `new`-ed pointer, and the three things that go
wrong with it: **(a)** the caller forgets to free it (a LeakSanitizer report); **(b)** two places both think they own
it (a double free); **(c)** an observer keeps the pointer after the owner freed it (a use-after-free). `unique_ptr`
fixes (a) and (b); (c) needs `shared_ptr` + `weak_ptr`.

**Carry-forward:**
* **"Is the thing my handle points to still alive?"** A raw pointer, reference or iterator can't answer that
  (`CPP/01-RAII/README.md` §1.4). `std::weak_ptr::lock()` can. *(from 01-RAII)*
* **Owners with custom cleanup:** `std::unique_ptr<T[]>` as the array member (RAII `[9]` Q2), and a custom deleter for
  C handles like `DIR*` (`closedir`) or an fd, so helpers like the capstone's `open_fds` are RAII too. *(from 01-RAII)*
* **Deleting through a base-class pointer** (`unique_ptr<Base>` holding a `Derived`) needs a virtual destructor.
  → Object model.
* **The atomic reference count:** what "thread-safe" does and doesn't mean for `shared_ptr`. → Concurrency.

**Sources:** learncpp.com (main text) · cppreference (exact rules) · CppCon "Back to Basics" talks (tired blocks) · an LLM as quizmaster, with every claim checked by an experiment.

---

## 1. Core Fundamentals

*(Filled in as I learn: concepts first, then what the compiler generates, then what it costs in hardware.)*

## 2. Quick Reference

*(Rules and a cheat sheet, filled in as I learn.)*

### My answer in 2–3 sentences

*(Interview answers to the questions at the top. I attempt each one first; where the sessions already showed it, the
answer is written from there. Each note says what came from my attempt and what was corrected.)*

---

## 3. Experiments & Lessons

*(One `### [N] Name` block per `.cpp` file or drill: what I tested, my prediction, what actually happened, why, and the lesson.)*

---

## 4. Capstone

*(Added at the end of the topic, designed from this topic, not copied from RAII's shape. The problem statement goes here, then the review outcome.)*
