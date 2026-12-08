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
* **`std::unique_ptr<T[]>`** as `Buffer`'s array member (RAII `[9]` Q2): not tried yet. (The custom-deleter half of
  this item, `DIR*` with `closedir`, is done in `[2]`; an fd gets a class, not a `unique_ptr`.) *(from 01-RAII)*
* **`std::enable_shared_from_this`:** an object that needs a `shared_ptr` to *itself* (to register itself, or hand
  itself to a callback). `std::shared_ptr<T>(this)` is `[3]`'s two-control-blocks bug in disguise; the fix inherits
  from `std::enable_shared_from_this<T>` and calls `shared_from_this()`. Needs inheritance, not covered yet. → Object model.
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
* **Free with the partner of whatever allocated:** `new` → `delete`, `new[]` → `delete[]`, `malloc`/`calloc`/`realloc`/
  `strdup` → `free`, a C API's create → the release its man page names (`opendir` → `closedir`, `fopen` → `fclose`,
  `getaddrinfo` → `freeaddrinfo`). Mixing them is UB (ASan: `alloc-dealloc-mismatch`). The **default deleter is only
  for `new`** (i.e. `std::make_unique`) (`[2]`).
* `unique_ptr`'s destructor = "if not null, call the deleter". The destructor decides *when*, the deleter *how*. Exactly
  one deleter runs, and it must do the whole release (a custom deleter on a `new`-ed object must `delete` it itself) (`[2]`).
* A deleter is anything callable as `d(p)`: return value ignored, must not throw (it runs in a `noexcept` destructor).
  Empty struct with `operator() const` → `unique_ptr` stays 8 bytes; a function pointer → 16 (`[2]`).
* In `decltype`, write `&f`: `decltype(f)` is a function type, which can't be a member. `decltype(&closedir)` also warns
  (`-Wignored-attributes`, glibc's `__nonnull`); a struct deleter avoids both (`[2]`).
* `unique_ptr` fits pointers. An fd or socket (`int`, where 0 is valid and "none" is -1) gets a small move-only class (`[2]`).
* A `shared_ptr` is **two pointers** (16 bytes): one to the object, one to the **control block** on the heap, which holds
  the counts (strong and weak) and how to destroy the object. Copies share the block; the last strong owner destroys
  the object (`[3]`).
* `make_shared`: **one** allocation (control block + object side by side, 48 bytes for a 32-byte `Tracer`).
  `shared_ptr<T>(new T)`: **two** (the object, then a 24-byte control block) (`[3]`).
* Each `shared_ptr` **built from a raw pointer** starts a new control block. Two from the same pointer = two counts of
  1, two deletes. Build the first one with `make_shared` and copy *that* (`[3]`).
* A by-value `shared_ptr` parameter: +1 on entry, −1 and a "was that the last?" check on exit. A `const&` parameter
  creates no `shared_ptr`, so no count change. Take `const&`, or better a plain `T&`, unless the function keeps a copy (`[3]`).
* ASan only checks code compiled with `-fsanitize`. A freed object read inside `libstdc++.so` (e.g. `std::cout << s`)
  shows up as a `SEGV on unknown address`, not as use-after-free (`[3]`).
* Two objects holding `shared_ptr`s to each other never reach count 0: no destructor, a leak. Make one direction (the
  back-pointer, the observer) a `weak_ptr` (`[4]`).
* A `weak_ptr` adds to the **weak** count only: it doesn't keep the object alive, only the control block. Use it with
  `if (auto p = w.lock()) { … }`: **one** step that checks and pins the object for the whole block. `expired()` then
  `lock()->` is two steps, and the object can die between them (`[4]`).
* Count 0 *is* destruction: `reset()` on the last owner runs the destructor on that line. A `lock()`ed copy is an owner,
  so it holds the object past the original owner's `reset()` (`[4]`).
* `make_shared` + a surviving `weak_ptr`: the object is destroyed at count 0, but its **memory** (same allocation as
  the control block) is freed only when the last `weak_ptr` goes. With `new`, the object's memory goes at count 0 and
  only the small block lingers. Big object + long-lived `weak_ptr` → prefer `new` (`[4]`).
* LeakSanitizer is conservative: a stale copy of a pointer left in a register or on `main`'s stack counts as "still
  reachable". Build the thing that should leak in its own function (`[4]`).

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


### [2] `unique_ptr` owning a C handle and a factory's object (`02_unique_ptr_owners.cpp`)

**What was tested.** (A) Act 1's `count_short_names()` with the `DIR*` held by a `unique_ptr` whose deleter calls
`closedir`, no manual `closedir` left; same 5 throws. (B) The deleter written two ways, a function pointer and an empty
struct with `operator()`, plus the default deleter, compared by `sizeof`. (C) `load_config()` returning
`std::unique_ptr<Config>` via `std::make_unique`, plus one `auto copy = cfg;`. (D) `opendir` on a directory that
doesn't exist, so the `unique_ptr` holds `nullptr`. Read first: learncpp 22.1 and 22.5, cppreference's `Deleter`.

| Q | My prediction | Actual | Verdict |
| - | ------------- | ------ | ------- |
| 1. A: fds and leaks | no leak report, `dir` is cleaned up on every path | fds 3 → 3, no LeakSanitizer report; the deleter ran 7 times (two counts + 5 throws) | **right** (fd numbers not predicted) |
| 2. B: three sizes | default: just the pointer; function: pointer + deleter address; struct: no idea | function pointer **16**, struct **8**; the default deleter **didn't compile** on `DIR` | function **right**; struct missed; default: see below |
| 3. C: `auto copy = cfg;` | two owners of one pointer would be wrong, so the copy operations are deleted | `error: use of deleted function 'std::unique_ptr<...>::unique_ptr(const std::unique_ptr<...>&)'` | **right** |
| 4. D: deleter on `nullptr`? | the destructor only calls the deleter when the pointer isn't null | the printing deleter stayed silent for `/no/such/dir` | **right** (given away in a chat answer before the run) |
| 5. warnings | none | 3: two `-Wignored-attributes` from `decltype(&::closedir)`, one unused variable | **wrong** |

**The default deleter on `DIR` (Q2).** `std::unique_ptr<DIR>` stopped with `invalid application of 'sizeof' to
incomplete type '__dirstream'`. The default deleter does `delete p`, and to compile a `delete` the compiler must know
the type's size and destructor. glibc only *declares* `DIR`, never shows its layout, so `default_delete` refuses. That
saved me by luck, not design: with a type it could see, it would have compiled and been wrong twice. `delete` frees
memory but never closes the fd, and `opendir`'s `DIR` came from `malloc`. Checked with `int`: a `unique_ptr<int>`
holding `malloc`'s pointer gives ASan's `alloc-dealloc-mismatch (malloc vs operator delete)`.

**My wrong assumption: `malloc` and `new` are one family.** They aren't. `new` gets memory **and runs a constructor**;
`delete` runs the destructor **and** frees; `malloc` gives raw bytes and `free` takes them back. Even if `new` calls
`malloc` inside, mixing the pairs is UB. So a pointer a C/POSIX function hands me always gets a custom deleter that calls
the release function **its man page names**, which isn't always the obvious opposite: `opendir`'s memory is `malloc`'d,
yet the release is `closedir` (it closes the fd too); `getaddrinfo`'s list needs `freeaddrinfo`.

**Destructor vs deleter (the confusion I named).** Two different things. `unique_ptr`'s destructor is fixed library
code: *if the pointer isn't null, call the deleter*. The deleter is an object stored inside the `unique_ptr`, anything
callable as `d(p)`. The default one, `std::default_delete<T>`, is **an empty struct with `operator()`**, not a function
pointer. And there's a *third* party: the pointed-to object's own destructor (`~Config()`), which `delete` runs.
`unique_ptr<DIR, …>` has no such destructor at all: `closedir` *is* the cleanup. Exactly one deleter runs, never the
default and mine together, so mine does the whole release: `closedir` and stop (a `free` after it is a double free), but
a custom deleter on a `new`-ed object must call `delete` itself.

**Why 16 vs 8 (Q2).** A function-pointer deleter is data: the `unique_ptr` must store *which* function (8 more bytes)
and call through it at runtime. An empty struct holds nothing, and its type already names the function at compile time,
so it's stored in zero bytes (the empty base optimization) and the call can be inlined. `default_delete` is the same
kind, so a plain `unique_ptr<Config>` is 8 bytes, the size of a raw pointer. (My file's struct line printed 16: it
prints `sizeof(dirVariantFunction)`. With that fixed, 8.)

**The warnings (Q5).** glibc declares `extern int closedir (DIR *__dirp) __nonnull ((1));`. A template argument can't
carry that attribute, so `decltype(&::closedir)` warns that it was dropped. Harmless, but the build stays at 0 warnings:
the fix was my own deleters, not a pragma. Related: `decltype(f)` without `&` is a *function type*,
`int (DIR*)`, which can't be a data member (`invalidly declared function type`); in the constructor argument `f` and
`&f` both work, since a function name used as a value becomes a pointer.

**Q4, and why the null check matters.** That same `__nonnull` says `closedir` must never get null; a direct
`closedir(nullptr)` warns (`-Wnonnull`) and this glibc returns -1. `delete nullptr` is guaranteed harmless; C cleanup
functions make no such promise. `unique_ptr`'s check means a failed `opendir` needs no special case on the way out.

**Smaller points from the review.**
* `operator() const` promises not to change the *deleter's own members* (`this` is a pointer to `const`). It says
  nothing about the argument: `DIR* dir` may still be closed; `const DIR*` would promise not to, and then `closedir`
  wouldn't accept it. `unique_ptr` doesn't need the `const`, but a callable without it can't be called through a
  `const` object (`no match for call to '(const D) (DIR*)'`), and an empty deleter has nothing to modify.
* The three `DIR` owners in `main` closed in reverse declaration order (RAII `[4]`).
* **Where `unique_ptr` stops:** it's built around a pointer with a null value. An fd or socket is an `int` where 0 is
  valid and "none" is -1, so it gets a small move-only class (my `TempFile` minus the path). Rule: one release call on
  one pointer → `unique_ptr` + a deleter, no class; an `int` handle, or a multi-step cleanup → a class.
* No constructor to write: acquiring is the C factory's job (`opendir`, `fopen`); `unique_ptr`'s two-argument
  constructor just takes ownership of what it returned. "Open or throw" in one place is a plain function returning the
  `unique_ptr`.

**The lesson.** One line of type replaces RAII's hand-written owner class: the destructor, deleted copies, the null
check, `get()` / `release()` / `reset()`. What I still choose is the deleter, and the rule for it is the allocator's
partner, taken from the man page, as an empty struct so it costs nothing.


### [3] `shared_ptr`: the count, the control block, and what a copy costs (`03_shared_ptr_counts.cpp`)

**What was tested.** A `Tracer` (prints on construction and destruction) made with `make_shared`, then shared with a
registry `vector` and a nested-scope copy, printing `use_count()` after each step: `[1]`'s case b (registry + caller)
redone with shared ownership. Then `sizeof` of a raw pointer, `unique_ptr` and `shared_ptr`; heap allocations of
`shared_ptr<Tracer>(new Tracer)` vs `make_shared<Tracer>` (counted by a replaced `operator new`, the assistant's
measuring helper); `use_count()` inside a by-value and a by-`const&` parameter; and two `shared_ptr`s each built from
the same raw pointer. Read first: learncpp 22.6, cppreference's implementation notes.

| Q | My prediction | Actual | Verdict |
| - | ------------- | ------ | ------- |
| 1. counts | 1 → 2 (registry) → 3 (copy) → 2 → 1 (clear); 2 / 1 around the second block; 1 after the calls | exactly that | **right** |
| 2. sizes | raw 8, `unique_ptr` the same (no custom deleter), `shared_ptr` "the pointer plus a control block" | 8, 8, **16** | **right** numbers; the reason needs a fix (below) |
| 3. allocations | `make_shared` fewer, the object and control block together; `new` + `shared_ptr` a separate one for the control block; unsure if the pointer is moved or copied | `new`: **32 + 24**; `make_shared`: **one 48** | **right**; the side question answered below |
| 4. by value vs `const&` | `const&` prints 1, but "since it can't modify, is it a `weak_ptr`?"; by value 2, back to 1 on exit | 1 and 2 | **right** counts; the `weak_ptr` guess **wrong** |
| 5. two from one raw pointer | both counts 1, each unaware of the other; ASan says heap-use-after-free, the second destructor touching the first's freed object | counts 1 and 1 (checked separately); `Deleted Raw Tracer` once, then ASan **`SEGV on unknown address`** inside `~Tracer` | **right** model and order; **wrong** name, for a reason worth knowing |

**Q2: the control block isn't *inside* the `shared_ptr`.** If it were, each copy would have its own count and nothing
would be shared. The 16 bytes are **two pointers**: one to the object (what `get()` returns) and one to the control
block, which lives on the heap where every copy can reach it. The control block holds the strong count (`use_count()`),
the weak count (for `weak_ptr`: next experiment) and how to destroy the object. `unique_ptr` needs none of that: one
owner, no count.

**Q3: what the 24 and the 48 are.** `sizeof(Tracer)` is 32 (just its `std::string`; short names fit inside it with no
heap buffer of their own).
* `shared_ptr<Tracer>(new Tracer("n"))`: `new` allocated the 32-byte `Tracer` first, *then* the `shared_ptr`
  constructor allocated a separate **24-byte control block**. In libstdc++ that's 8 bytes for a vtable pointer (how to
  destroy the object is chosen at runtime), two 4-byte counts, and an 8-byte pointer to the object.
* `make_shared<Tracer>("m")`: **one** 48-byte allocation: 16 bytes of control block (the vtable pointer and the two
  counts; no separate object pointer, since the object sits right after it) and the 32-byte `Tracer` itself.
* The side question: the object is neither moved nor copied. A `shared_ptr` built from `new` just stores the 8-byte
  address it was given; the `Tracer` stays where `new` put it.
* Why it matters: one allocation instead of two, and the counts sit next to the object, so touching both is one cache
  neighbourhood instead of two. (The cost of `make_shared`'s single block comes with `weak_ptr`: next experiment.)

**Q4: `const std::shared_ptr<T>&` is not a `weak_ptr`.** A reference creates no new `shared_ptr` at all; the function
uses the caller's, so the count doesn't move. That's all. And the `const` applies to the *`shared_ptr`* (the function
can't `reset()` or reassign it), not to the `Tracer`: it could still change the `Tracer` through it. (`shared_ptr<const
Tracer>` is the type that protects the object.) `weak_ptr` is a separate type that doesn't keep the object alive at
all: experiment `04`.

**Q4: what the by-value call costs.** A copy on entry (+1 on the count) and a destruction on exit (−1, then "was that
the last one?"). Measured in the `-O2` machine code: libstdc++ first checks a glibc flag, `__libc_single_threaded`.
With only one thread it does a plain `addl $0x1`; once any thread exists it uses `lock addl` / `lock xadd`, **atomic**
instructions, because another thread could be copying the same `shared_ptr` at that moment. So: by value only when the
function keeps its own copy (stores it, hands it to a thread); otherwise `const&`, or better, a plain `Tracer&` /
`Tracer*` when the function only uses the object and has nothing to do with who owns it. (What "thread-safe" does and
doesn't mean for `shared_ptr`: → Concurrency.)

**Q5: the model was right, the name wasn't, and the reason is about ASan.** Each `shared_ptr` built from a raw
pointer starts its **own** control block, so the two counts are 1 and 1 and neither knows about the other. Right too:
the second-declared one is destroyed first, deletes the `Tracer` (`Deleted Raw Tracer` printed once), and the other
then runs `~Tracer` on freed memory. In `[1]` that read was reported as heap-use-after-free. Here it was a **SEGV on
an unknown address**, inside `fwrite`, because the freed string was read by `std::cout << name`, and that `operator<<`
lives in `libstdc++.so`, which wasn't compiled with ASan. ASan only checks code built with `-fsanitize`, so the read
went through unchecked, and the string's data pointer was by then garbage (`0x6300000a`), most likely overwritten by
the allocator's bookkeeping after the free. Checked in scratch: the same double owner with `printf("%s", name.c_str())`
(inline, instrumented code) is reported as heap-use-after-free; with `std::cout << name`, as SEGV. **Fix:** never build
two `shared_ptr`s from one raw pointer; create the first with `make_shared` (no raw pointer ever exists) and copy it.
* The `try`/`catch` around E caught nothing: a memory error isn't a C++ exception.

**Smaller points.** `"Deleted Tracer Object"` never printed: E's crash ended the program before `main`'s last owner
was destroyed. The `Tracer` constructor takes `std::string_view` without `#include <string_view>` (it compiles
because `<string>` happens to include it). `"Unique Tracer Object"` is 20 characters, too long for the string's inline
buffer (15 here), hence its extra 21-byte allocation.

**The lesson.** Shared ownership is a counter on the heap that every copy points to, and it costs: 16 bytes per
handle, a control-block allocation (one with `make_shared`, two without), and a count update on every copy and
destruction, atomic once threads exist. The count is only shared if it's *copied* from an existing `shared_ptr`; a
second one built from the raw pointer is just `[1]`'s double free in a new form.


### [4] `weak_ptr`: breaking a cycle, "is it still alive?", and what a weak reference keeps (`04_weak_ptr.cpp`)

**What was tested.** (A) Two `Node`s holding `shared_ptr`s to each other, built in their own function. (B) The same
pair with `weak_ptr` partners, plus one `lock()`. (C) `[1]`'s case c rewritten: the owner is a `shared_ptr<Config>`,
the `Watcher` holds a `weak_ptr<Config>`, and the owner lets go (here, by its scope ending; `owner.reset()` is the
same). (D) `make_shared` vs `new`, each with a `weak_ptr` still alive after `reset()`, with the assistant's helper
printing every allocation and free by address. Read first: learncpp 22.7, cppreference's `weak_ptr`.

| Q | My prediction | Actual | Verdict |
| - | ------------- | ------ | ------- |
| 1. cycle | counts 2 and 2; both leak; at first "2 × 48 bytes", then "more, the strings aren't destroyed either" | 2 and 2; no destructor; LeakSanitizer: **168 bytes in 4 allocations** (2 × 64 blocks, 2 × 20 string buffers), all *indirect* | **right**, including the strings |
| 2. weak pair | counts 1 and 1 (a `weak_ptr` doesn't touch the strong count); `obj1Partner` dies first, then obj2, then obj1 | 1 and 1; 1 and 2 after the `lock()`; that order, proven by the free addresses | **right** |
| 3. C1, C3 | the port, then "gone"; `weak_ptr` doesn't own, so it must be upgraded with `lock()`, which fails when it's dead | exactly that; C3 not run in my file (error checked in scratch) | **right**; the *why* of C3 goes one step further (below) |
| 4. C2 | "reset just lowers the count to 0, but the object is still alive?" | not in my file; scratch run: with a `lock()`ed copy the count goes 2 → 1 and the `Config` lives; without one it's destroyed at the reset | **wrong** |
| 5. who frees the memory | no idea | `make_shared`: the 1016 bytes are freed at "end of scope", not at "reset". `new`: the 1000 bytes at "reset", the 24-byte block at "end of scope" | — |

**Q1: why "indirect", and why its own function.** A *direct* leak is a block nothing points to. Here each block is
pointed to by the other (the cycle), so LeakSanitizer reports all four as *indirect*: lost, but referenced from
another lost block. Each `make_shared` block is 64 bytes: a 16-byte control block plus a 48-byte `Node` (a 32-byte
`std::string` and a 16-byte `shared_ptr`). Each name is 19 characters, over the string's inline 15, so each has its own
20-byte heap buffer that leaks with it. Why the cycle had to be built in its own function: written inside `main`, the
same cycle gave **no report at all** (checked in scratch). LeakSanitizer is *conservative*: it scans the stack and
registers for anything that looks like a pointer, and stale copies of `a` and `b` left in `main`'s frame still look
like live references at exit. In a separate function, that frame is gone and overwritten by the time it scans.

**Q2: the order, read from the addresses.** Both nodes had the same name, so the two `Destroyed` lines can't be
told apart; the frees can. Locals die in reverse: `obj1Partner` (a `lock()`ed copy of obj2) first, taking obj2's count
2 → 1; then `obj2`, count 0, `Destroyed`, its string freed; then `obj1`, `Destroyed`. And only *then* is obj2's
**block** freed, because obj1's `partner` was a `weak_ptr` to obj2 and kept obj2's control block (and with
`make_shared`, its memory) alive until obj1 died. Same effect as Q5, seen a step early.

**Q3: why `weak_ptr` has no `->` (C3: `base operand of '->' has non-pointer type 'std::weak_ptr<Config>'`).** Right:
it doesn't own, so the object may already be dead. The further step: even a check doesn't make `->` safe, because the
object could die **between** the check and the use. `lock()` solves both at once: it returns a `shared_ptr`, empty
if the object is dead, and if not, it is a new owner that **pins** the object alive for as long as it exists. So the
idiom is one step: `if (auto p = w.lock()) { use p }`. My `report()` does it in two: `if (!watched.expired())`, then
`watched.lock()->port`. With one thread that's fine; if the object dies between the two lines (another thread, or code
in between like C2), the second `lock()` returns an empty `shared_ptr` and `->` dereferences null.

**Q4: count 0 *is* destruction.** There's no state where the count is 0 and the object is alive: the moment the last
owner lets go, the destructor runs, on that line. What decides C2 is whether the watcher is itself an owner at that
moment (scratch run):
* Holding `auto p = watched.lock()`: the count is **2** (owner + `p`). `owner.reset()` takes it to 1; the `Config`
  lives, the port prints 6379, and `~Config` runs at the end of the `if`, when `p` dies.
* Only having checked `expired()`: the count is **1**. `owner.reset()` destroys the `Config` right there, and a later
  `lock()` returns `nullptr`.
That's the whole reason `lock()` hands back an owner rather than a raw pointer.

**Q5: what a `weak_ptr` keeps alive.** A `weak_ptr` adds to the control block's **weak** count (the second count from
`[3]`'s Q2), never the strong one. At strong count 0 the object is destroyed; the control block stays until the weak
count is 0 too, because every `weak_ptr` must still be able to read "the count is 0" from it.
* `new` + `shared_ptr`: two allocations. At "reset" the object's 1000 bytes are freed; only the 24-byte block waits
  for the `weak_ptr` ("end of scope").
* `make_shared`: one 1016-byte allocation holds both. At "reset" the object is destroyed (its destructor runs), but one
  allocation can't be half-freed, so all 1016 bytes stay until the `weak_ptr` dies.
* The trade-off: `make_shared` saves an allocation, but a long-lived `weak_ptr` to a big object holds its whole
  memory. (`Big` had no printing destructor in my file, so only the frees show; the destructor runs at "reset" in both.)

**Smaller points.** Task C was done with a scope end rather than `owner.reset()`: same effect, the last owner went.
C2 and C3 aren't in my file; their results above are from the assistant's scratch run of the same logic.
`make_shared<Config>("cache", 6379)` works on an aggregate because C++20 allows `( )` initialisation of aggregates.

**The lesson.** `weak_ptr` is the answer to `[1]`'s case c and RAII's "is my handle still alive?": it can't keep the
object alive and can't be dereferenced, only asked, through `lock()`, for a temporary owner. Use it for the direction
that shouldn't own (a back-pointer, an observer, a cache entry), which also breaks cycles. And it isn't free: it keeps
the control block, and with `make_shared`, the object's memory.

---

## 4. Capstone

*(Added at the end of the topic, designed from this topic, not copied from RAII's shape. The problem statement goes here, then the review outcome.)*
