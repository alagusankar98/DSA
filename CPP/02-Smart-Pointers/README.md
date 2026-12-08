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

* A raw `T*` says nothing about ownership: `Config* load_config()` and `Config* watched` have the same type, one must be
  deleted exactly once, the other never (`[1]`).
* `delete p` is two steps: run the destructor (which reads and writes the object), then free the memory. A second
  `delete` fails in the **destructor first**, so ASan may call it *heap-use-after-free*, not *double-free* (`[1]`).
* A skipped `closedir` leaks two things: an fd **and** the `DIR`'s heap buffer (~32 KB each here, measured) (`[1]`).
* Freed memory goes back to `malloc` inside the process, not to the OS. Reading it usually doesn't crash and can still
  show the old value: the worst outcome, because nothing looks wrong (`[1]`).

### My answer in 2–3 sentences

*(Interview answers to the questions at the top. I attempt each one first; where the sessions already showed it, the
answer is written from there. Each note says what came from my attempt and what was corrected.)*

---

## 3. Experiments & Lessons

*(One `### [N] Name` block per `.cpp` file or drill: what I tested, my prediction, what actually happened, why, and the lesson.)*

### [1] Anchor: who frees a pointer a factory hands back? (`01_anchor_demo.cpp`, the assistant's demo)

**What it tests.** A *factory* is a function that creates something and hands back a pointer the caller must free
(`fopen`, `opendir`, `deserialize`). Act 1 takes my capstone's `opendir` / `closedir` pattern and adds a rule that
throws inside the loop, so `closedir` is skipped; it runs 5 times and counts open fds before and after. Act 2 is
`Config* load_config(host, port)`, which returns `new Config{…}`, misused three ways: (a) nobody deletes it; (b) a
registry and the caller both delete it; (c) a `Watcher` keeps a copy of the pointer and reads it after the delete.

| Q | My prediction | Actual | Verdict |
| - | ------------- | ------ | ------- |
| 1. fds after 5 throws | before + number of throws, one fd left open per skipped `closedir` | 3 → 8 | **right** |
| 2. case a | finishes normally; ASan reports the leak after the program ends | `main: returning normally`, then LeakSanitizer: 40 bytes in 1 object (the `Config`) **plus 164 080 bytes in 5 objects** | **right**; the second leak is Act 1's (below) |
| 3. case b | the second delete segfaults (an "unauthorized write"); ASan says *double free* | ASan: **heap-use-after-free**, a **READ** of 8 bytes inside `std::string`'s destructor | **wrong** name and wrong reason |
| 4. case c | maybe no crash, since it's only a read; old value or garbage depending on whether the OS gave the slot to someone else; UB either way | under ASan: abort, **heap-use-after-free**, READ of size 4 at `Watcher::report()`. Without ASan (`-O2`, measured): prints `port 6379` again and exits 0 | **half**: right without ASan, wrong under it; the "OS" part is wrong |
| 5. does `Config*` say "delete me once"? | no: a `Config*` can be a new owned object or just a pointer to someone else's, and the declaration can't tell | (a design question) | **right** |

**Why, for each miss:**
* **Q2, the extra 164 KB.** `opendir` doesn't only open an fd; it also `malloc`s a `DIR` with a read buffer (about
  32 KB each here, 5 × 32 816 bytes). `closedir` frees both. So Act 1's skipped `closedir` leaked **two** resources per
  call: an fd (Q1) and heap memory, which LeakSanitizer reported at exit next to case a's `Config`.
* **Q3, the name.** `delete cfg` is two steps: run `~Config()` (which runs `~string()` on `host`), *then* give the
  40 bytes back to `malloc`. At the registry's second `delete`, step 1 runs first, on a dead object: `~string()` reads
  its own data pointer to decide whether it has a heap buffer to free. That **read** is what ASan catches, so it's
  reported as use-after-free before the free is ever tried. With a `struct` of only `int`s (nothing for the destructor
  to read), the same double delete is reported as `attempting double-free` (checked in scratch).
* **Q3, the reason.** Not an "unauthorized" access: freed memory still belongs to my process, so the OS sees nothing
  wrong. The plain `-O2` build did segfault (exit 139), but most likely because `free` writes its own bookkeeping
  pointer into the first bytes of the freed block, exactly where `std::string` keeps its data pointer; the second
  `~string()` then tried to free that bookkeeping pointer.
* **Q4, under ASan.** ASan checks reads as well as writes, so "it's only a read" doesn't save it.
* **Q4, without ASan.** Right that it's UB and may print the old value, which it did. But `delete` returns memory to
  the allocator inside my process, not to the OS; the slot gets reused only when a later `new` of a similar size asks
  for it. Nothing did, and `port` sits at offset 32, past where `free`'s bookkeeping writes, so 6379 survived. A clean
  run with the old value is the worst outcome: the bug is there and nothing shows it.
* **Q5, the example.** The idea was right; the snippet had a slip: `int b = new int(0);` doesn't compile (`new`
  gives an `int*`). The intended picture: `int b = 0; int* c = &b;` (a non-owning pointer, never delete it) vs
  `int* d = new int(b);` (an owning one, delete it once). Same type, opposite duties.

**The lesson.** All four failures have one root: the type `Config*` (or `DIR*`) carries no ownership, so "free it once,
on every path, and not while someone still looks at it" lives only in the caller's memory. A smart pointer moves
that rule into the type: `std::unique_ptr<Config> load_config(…)` says "you own this, and it's freed exactly once,
automatically"; a `unique_ptr<DIR, …>` with `closedir` as its deleter can't skip it on a throw. That covers Q1, (a) and
(b). (c), "is the object I'm watching still alive?", needs `shared_ptr` + `weak_ptr`.

---

## 4. Capstone

*(Added at the end of the topic, designed from this topic, not copied from RAII's shape. The problem statement goes here, then the review outcome.)*
