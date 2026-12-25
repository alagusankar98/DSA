# Smart pointers: `unique_ptr` / `shared_ptr` / `weak_ptr`

> **Topic 2 of the Modern C++ track** (`roadmap.md` §4). Notes grow as I learn. Experiments are the `.cpp`
> files in this folder, each with an entry in §3.
>
> **Build any experiment with:** `g++ -std=c++20 -Wall -Wextra -fsanitize=address,undefined file.cpp && ./a.out`

**Questions I should be able to answer cold, with the answers** *(filled in at the close, from what I built)*:
* **Who owns a raw `T*` a function hands back? What goes wrong when nobody frees it, and when two places both free it?**
  The type doesn't say, so every caller has to guess. Nobody frees it: a leak (LSan). Two places free it: a double
  free, often reported as heap-use-after-free because the second destructor reads first. Someone keeps it after the
  owner freed it: use-after-free, which usually prints stale data instead of crashing (`[1]`).
* **What does `std::unique_ptr` guarantee, why can't it be copied, and what does it cost compared with a raw pointer (its size, the code it generates)? What changes when it has a custom deleter?**
  Exactly one owner, and the object is freed on every path out of its scope. Copying would make two owners, so the
  copy is deleted and ownership is handed over instead (a move, topic 3). Cost: 8 bytes, the same as a raw pointer,
  and at `-O2` `get()` compiles to nothing; the only extra code is the cleanup path for exceptions (RAII `[10]`). A
  function-pointer deleter makes it 16 bytes; an empty struct deleter keeps it at 8 (`[2]`).
* **How do I wrap a C handle (`FILE*`, `DIR*`, an fd) in a `unique_ptr` so its cleanup function runs on every path?**
  `unique_ptr<DIR, DirCloser>`, where `DirCloser` is an empty struct whose `operator() const` calls `closedir`.
  Adopt the pointer the C function returned through the constructor (not `make_unique`, which `new`s a fresh
  object), and check it for null. Free with the release call the API names. An `int` handle (fd, socket) needs a
  small class instead, since `unique_ptr` holds pointers (`[2]`, `[7]`).
* **What is inside a `std::shared_ptr` (the control block, the strong and weak counts)? What does copying one cost, and why?**
  Two pointers: the object, and a heap control block with the strong count, the weak count and how to destroy the
  object. A copy is +1 on the strong count, a destruction −1 and "was that the last?". The update is atomic (`lock`
  instructions) once the program has threads, and a plain add before that (`[3]`). I built one myself: a heap count
  every copy shares (`[7]`).
* **Why `std::make_unique` / `std::make_shared` instead of `new`? What does `make_shared`'s single allocation buy, and when does it keep memory alive longer?**
  No raw pointer ever exists, so it can't leak between `new` and the owner, or be handed to a second `shared_ptr`.
  `make_shared` also makes one allocation instead of two (48 bytes vs 32 + 24, `[3]`). The catch: under
  `make_shared` the object's own bytes live in the block, so a surviving `weak_ptr` keeps them allocated after the
  object is destroyed. The destructor still runs at count 0; members free their own buffers (`[4]`, `[6]` Q4).
* **How do two `shared_ptr`s that point at each other leak, and how does `std::weak_ptr` break the cycle?**
  A cycle (A owns B, B owns A) never reaches count 0, so no destructor ever runs. Make the side that doesn't *own* a
  `weak_ptr`. In the capstone, the manager only notifies the checkers (the server owns them), so the manager's list
  is the weak side (`[4]`, §4 part 2 bug 6).
* **"Is the thing my handle points to still alive?" How does `weak_ptr::lock()` answer that, when a raw pointer can't?**
  A raw pointer can't tell: it's only an address. A `weak_ptr` asks the control block: `if (auto p = w.lock()) { … }
  else { gone }`. One step, and `p` keeps the object alive for the whole block. Never `expired()` and then
  `lock()->`, which is two steps (`[4]`, §4).
* **Which one, when: `unique_ptr`, `shared_ptr`, `weak_ptr`, or a plain `T*` / `T&` that doesn't own anything? And how should a function take each one as a parameter?**
  §1.5's table. Parameters: a function that only uses the object takes `T&` / `const T&`. A smart pointer goes in
  only when the function does something with ownership: `shared_ptr` by value (or `const&` and copy) when it keeps a
  share. A factory returns `unique_ptr`; a caller that needs to share promotes it (`[6]`, §2's answer).
* **What goes wrong when two `shared_ptr`s are each built from the same raw pointer?**
  Two control blocks, two counts of 1: the first to reach 0 frees the object while the other still uses it (`[3]` E,
  §4 part 2 bug 3). Build the first one from `make_shared` (or a factory's `unique_ptr`) and copy *that*.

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
* **`std::enable_shared_from_this`:** an object that needs a `shared_ptr` to *itself* (to register itself, or hand
  itself to a callback). `std::shared_ptr<T>(this)` is `[3]`'s two-control-blocks bug in disguise; the fix inherits
  from `std::enable_shared_from_this<T>` and calls `shared_from_this()`. Needs inheritance, not covered yet. → Object model.
* **Deleting through a base-class pointer** (`unique_ptr<Base>` holding a `Derived`) needs a virtual destructor.
  → Object model.
* **The atomic reference count:** what "thread-safe" does and doesn't mean for `shared_ptr`. → Concurrency.
* **Open gap (missed three times: `[4]`, `[6]` Q4, §4 Q2):** what a surviving `weak_ptr` keeps after count 0. The
  destructor always runs and the control block always stays; only the object's *own bytes* depend on `make_shared`
  (kept with the block) vs a separate allocation (freed). Ask it cold in the next topic's first drill.
* **Moving a counted handle:** `[7]`'s `ConfigPtr` has only copies, so `registry.push_back(p)` does +1 then −1 for
  nothing; a move constructor would hand the two pointers over with no count change. → Move semantics.

**Sources:** learncpp.com (main text) · cppreference (exact rules) · CppCon "Back to Basics" talks (tired blocks) · an LLM as quizmaster, with every claim checked by an experiment.

---

## 1. Core Fundamentals

One story: a raw pointer can't say who frees it, and each smart pointer fixes one way that goes wrong. Each section
is the pain, the fix, how to use it, and what it costs, with the file where I did it.

### 1.1 The pain: a raw pointer carries no ownership

A function that creates something and hands back a pointer (a *factory*: `fopen`, `opendir`, my `load_config`) leaves
the caller three jobs: free it, free it exactly once, and never touch it after it's freed. `Config*` says none of that;
the same type is used for "you must delete this" and "never delete this". In `[1]` each job failed once:

| What went wrong | Case in `[1]` | The fix |
| --------------- | ------------- | ------- |
| nobody freed it; a throw skipped `closedir` | (a), Act 1 | one owner that frees automatically: `unique_ptr` (1.2) |
| two places freed it | (b) registry + caller | if both really need it: shared ownership, `shared_ptr` (1.3) |
| a looker used it after it was freed | (c) the watcher | a looker that can ask "still alive?": `weak_ptr` (1.4) |

### 1.2 `unique_ptr`: exactly one owner, written in the type

**Fixes** (a) and Act 1. `std::unique_ptr<Config> load_config()` says "you own this, and it's freed exactly once,
automatically". The `unique_ptr`'s destructor frees it on every path: return, throw, scope end. It can't be copied (a
second owner is a compile error), which is how it rules out (b).

**How I used it:**
* Objects from `new`: create with `std::make_unique<T>(…)`, so no raw pointer ever exists (`[2]` C).
* C handles: a custom **deleter** that calls the release function the man page names (`closedir`, `fclose`), as an
  empty struct with `operator()`. It fixed Act 1: fds 3 → 3 through five throws, no `closedir` written (`[2]` A).
  The destructor decides *when*; the deleter decides *how*.
* Arrays: `unique_ptr<T[]>`, so it calls `delete[]`. As a class member it replaces the destructor (RAII's `Buffer`,
  `[5]`); copying the class is still my decision (deep copy), since the member can't be copied.
* Code that only *uses* the object takes a plain `T&` or `T*`: by convention, "I don't own this".

**What it costs:** nothing. 8 bytes, like a raw pointer, and the same machine code (RAII `[10]`). With a
function-pointer deleter it grows to 16; an empty-struct deleter keeps it at 8 (`[2]`).

**Where it stops:** it's built for pointers. An fd or socket (`int`) gets a small class of its own (`[2]`). And
whatever it holds must have come from what its deleter undoes: the default deleter is `delete`, so only for `new`.

### 1.3 `shared_ptr`: when no single owner can say "I'm the last"

**Fixes** (b) when both sides genuinely need the object alive: the registry and the caller each keep using the config,
and neither knows who finishes last. `shared_ptr` counts the owners and the **last one** frees it. In `[3]` A that's
case (b) redone: count 1 → 2 (registry) → 3 → 2 → 1, one destruction, no double free.

**How it works:** the count can't live inside each `shared_ptr` (every copy would have its own), so it lives in a
**control block** on the heap, and every copy points to it. A `shared_ptr` is two pointers: the object and the block.

**How I used it:**
* Create with `std::make_shared<T>(…)` and **copy that**. Every `shared_ptr` built from a raw pointer starts its own
  count, so two built from one pointer are (b) again (`[3]` E).
* A function that only uses the object takes `T&` (or `const shared_ptr&`); by value only if it keeps a copy (`[3]` D).

**What it costs:** 16 bytes per handle; a control-block allocation (one combined allocation with `make_shared`, two with
`new`); a count update on every copy and destruction, atomic once threads exist (`[3]`). So it isn't the default; it's for
lifetimes that really are shared.

**Built it myself (`[7]`):** `ConfigPtr` = a `Config*` plus a `long*` count on the heap. Copy +1, release −1 and delete
at 0, empty = no count, assignment by copy-and-swap, an `explicit` constructor that frees the pointer it was handed if
the count can't be allocated. The design came quickly; getting every count change exactly right took most of a day.

### 1.4 `weak_ptr`: a looker that can ask "are you still alive?"

**Fixes** (c). The watcher must not keep the config alive (it isn't an owner) but must not read it after it's gone. A
raw pointer can't tell; a `shared_ptr` would keep it alive forever. A `weak_ptr` points at the control block, which
records whether the object still exists.

**How I used it:** `if (auto p = w.lock()) { use p }`. `lock()` returns a `shared_ptr`: empty if the object is gone,
otherwise a temporary **owner** that keeps it alive until `p` goes. One step, so the object can't die between the check
and the use (`[4]` C). The count reaching 0 *is* the destruction, so only an owner can hold it past the owner's `reset()`.

**It also breaks cycles:** two objects holding `shared_ptr`s to each other never reach 0 and leak; making the
back-pointer a `weak_ptr` fixes it (`[4]` A, B).

**What it costs:** it keeps the control block alive, and with `make_shared` (object and block in one allocation) the
object's memory too, until the last `weak_ptr` goes (`[4]` D).

### 1.5 Which one, when

| The situation | Use |
| ------------- | --- |
| one place owns it (the default) | `unique_ptr`, from `make_unique` |
| a C handle with one release call | `unique_ptr` + a deleter |
| several places own it, none knows who's last | `shared_ptr`, from `make_shared` |
| it must not keep the object alive, but must know if it's gone (observer, cache, back-pointer) | `weak_ptr` |
| it only uses the object during a call | `T&` / `T*`, no ownership |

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
* Arrays: `std::unique_ptr<T[]>` (the `[]` picks `delete[]`, and gives `operator[]` instead of `->`). `unique_ptr<T>`
  holding `new T[n]` compiles silently and is UB (`alloc-dealloc-mismatch`) (`[5]`).
* A `unique_ptr` member: no destructor to write; the implicit copies are deleted, so a copyable class writes the copy
  constructor and copy assignment itself ("Rule of 3 minus the destructor"). Swapping two `unique_ptr`s can't throw (`[5]`).
* `make_unique<T[]>(n)` **zero-fills** (one extra pass over memory); `make_unique_for_overwrite<T[]>(n)` (C++20)
  doesn't. Use the second only when every element is written before it's read (`[5]`).
* `const` on an object protects its **members**, not what a pointer member points to: through a `const&` you can't
  reseat `h.p`, but you can change `*h.p`. That's why every `shared_ptr` copy can update one shared count (`[7]`).
* `*p++` is `*(p++)`: it moves the pointer. Write `++*p` / `--*p`, which also evaluate to the **new** value; postfix
  `(*p)--` evaluates to the old one. `-Wunused-value` / `-Wsequence-point` flag both mistakes; build with `-Werror` (`[7]`).
* A one-argument constructor is an **implicit conversion** unless marked `explicit`. For an owning type, mark it: otherwise
  `f(raw)` / `p = raw` silently build a temporary owner that frees the object at the end of the expression (`[7]`).
* A constructor that **takes ownership** of a pointer must free it if the constructor then throws: its destructor won't
  run, and the caller never stored the pointer. `try` in the body + `catch (...) { delete p; throw; }`, or a local
  `unique_ptr` guard + `release()`. `std::shared_ptr` does the first (`[7]`).
* Copy assignment by **copy-and-swap**: copy the argument into a local, swap members with it, let the local's destructor
  release the old state. Correct for `a = a` and for two owners of one object with no special case (`[7]`).
* `delete this` frees the object's own memory too; it is not "run my destructor's logic" (`[7]`).
* **C functions don't throw:** they return `-1` / `NULL` and set `errno`. Check the return and throw yourself; a
  `try` around `::open` catches nothing (`[7]`).
* `make_unique<T>` means `new T`, with the default deleter. To own what a C API created, pass its pointer to the
  `unique_ptr` constructor: `std::unique_ptr<DIR, DirCloser> d(::opendir(path));` (`[7]`).
* `readdir` returns `NULL` for both "end" and "error": set `errno = 0` before each call and check it after (`[7]`).
* `std::shared_ptr<T>((T*)nullptr)` has `use_count` 1: it owns a control block for a null pointer (`[7]`).
* Shared and never modified → `std::shared_ptr<const T>`. `unique_ptr<T>` from a factory converts to it directly (§4).
* `erase` invalidates the iterator it was given and every one after it. Continue with what it returns
  (`it = v.erase(it)`), or use `std::erase_if(v, pred)` (C++20); never erase from a list of saved positions (§4).
* `-D_GLIBCXX_DEBUG` (libstdc++ debug mode) checks iterator use at run time: it caught a dropped `erase` return value
  that ASan couldn't see and that printed the right output (§4).
* **A `unique_ptr` is used like a raw pointer:** `up->member` (`operator->`), `*up` (`operator*`), and `if (up)` /
  `!up` / `up && x` (`explicit operator bool`, true when it owns something). `up.get()->next` is just `up->next`, and
  `if (up.get() != nullptr)` is just `if (up)`. Call `.get()` only when you need an actual raw, non-owning pointer (a
  cursor walking the structure). `shared_ptr` has the same three. Learned late, in the Trie re-solve (DSA
  `NeetCode/09-Tries/README.md` `[1]`).
  * **The value itself is `*up`, never `*up.get()`.** `*up` gives a `T&` to the owned object (read it, write it, or
    pass it on): with `std::unique_ptr<int> a = std::make_unique<int>(5);`, `*a = 7;` and `int x = *a;` work directly.
    For a member, `a->field`. Same rule as a raw pointer: `*up` on an empty `unique_ptr` is undefined behaviour, so
    check `if (up)` first when it can be empty. This is also how an owner reaches a function that takes `T&`:
    `helper(*node->next[c])`, no `.get()` anywhere (Word Search II re-solve, DSA `NeetCode/09-Tries/README.md` `[3]`).
* `explicit` means it converts to `bool` only where a condition is expected: `bool ok = up;` is a compile error
  (*cannot convert ‘std::unique_ptr<int>’ to ‘bool’*); `bool ok{up};` and `static_cast<bool>(up)` compile. The point:
  an owner can't silently turn into a `bool` or an `int` argument.
* **A `unique_ptr` tree is destroyed recursively** (each node's destructor destroys its children first), so depth =
  recursion depth. Measured on a trie holding one word: 300,000 letters fine, **1,000,000 letters: segfault** in the
  destructor. Fix: an explicit-stack destructor that **moves** each child into the stack before its parent dies
  (`stack.push_back(std::move(node->next[i]))`), so every node is freed already detached, one level deep. The cost of
  safety: the `unique_ptr` trie ran ~1.45× slower than raw `new` (154 vs 106 ms, 300k words).
* Writing that destructor has two traps. **Declaring any destructor stops the compiler generating moves**, so the
  class silently becomes non-movable (`is_move_constructible_v` false): add `Trie(Trie&&) = default;` and the move
  assignment. A move takes `T&&`, **not `const T&&`** (moving empties the source; GCC: *expected signature
  ‘Trie::Trie(Trie&&)’*). And a **moved-from** object's root is null, so the destructor must check it before walking
  (UBSan: *member access within null pointer*).
* **Owns vs looks decides every pointer's type.** `unique_ptr` wherever something is **owned, created or freed** (a
  parent's child slot, the root member, `make_unique`, a destructor's worklist that takes ownership to free). A raw
  pointer wherever code **only looks** (a cursor walking the structure, a "find" that returns a node or `nullptr`).
  `.get()` is the step from one to the other. Switching between them in one class isn't a smell; it's each line saying
  which role it plays (Trie re-solve, DSA `NeetCode/09-Tries/README.md` `[1]`).
* **Don't return an owner from a lookup.** Returning `unique_ptr` by value *moves the object out* of the structure.
  Returning `const std::unique_ptr<T>&` compiles but (1) a walking cursor can't be a reference (a reference can't be
  re-pointed), so you end up with a pointer to a smart pointer; (2) it leaks *how* objects are owned into the
  interface; (3) "not found" has no clean value. Return `const T*` (may be null) or `const T&` (never null).
* **Parameters follow the same rule: pointer when "nothing" is a valid input, reference when it isn't.** A helper
  that must be given a real node takes `T&` (or `const T&` if it only reads), not `T*` plus `if (!node) return false;`.
  The guard looks safe but is worse: it gives null an *answer* ("no children", "not found"), so a future caller who
  passes null by mistake gets a plausible result instead of an error, and in a prune check "no children" reads as "safe
  to delete". With a reference, "never null" is part of the signature and the compiler enforces it: a caller holding a
  pointer or a `unique_ptr` has to write `*p` itself, so the null check visibly belongs at the call site, next to the
  dereference (`if (next[c]) helper(*next[c]);`). Rule: **a function either defines what null means, or makes null
  impossible; it never silently guesses.** If a pointer parameter must stay (C APIs, optional by design), `assert(p)`
  at least fails loudly in a debug build. A reference can't be the *walking* cursor (it can't be re-pointed), so a loop
  that steps down a structure (`current = current->next[c].get()`) keeps a raw pointer; references are for "here is
  the one node to work on" (Word Search II re-solve, DSA `NeetCode/09-Tries/README.md` `[3]`).
* **Read `const` right to left.** `const T* p`: pointer to a `const T`, so `p->x = 1` fails (*assignment of member … in
  read-only object*) but `p = &other` compiles. `T* const q`: a `const` pointer to `T`, so `q->x = 1` compiles but
  `q = &other` fails (*assignment of read-only variable ‘q’*). Inside a `const` member function, `m_root.get()` still
  gives a plain `T*`: `const` on the class stops at the `unique_ptr`, so write `const T*` cursors yourself.
* **`const` doesn't stop `delete`.** `const T* d = …; delete d;` compiles: a `const` object must still be destroyable,
  and ending a life isn't "modifying". Not freeing what you don't own is a convention, enforced by (1) **encapsulation**
  (never hand node pointers out of the class: the Trie's `findNode` is private, its public methods return `bool`),
  (2) the rule "raw pointers never own", so any `delete` on one stands out in review, (3) tools: a looker deleting
  what a `unique_ptr` still owns → ASan *attempting double-free* when the owner frees it; clang-tidy's
  `cppcoreguidelines-owning-memory` flags it statically. (Rust makes this a compile error; C++ leaves it to discipline
  and tooling.)
* **A doubly linked list: only one direction owns.** A node can't be owned by both neighbours (`unique_ptr` allows one
  owner). So `std::unique_ptr<Node> next` (each node owns the one after it; the list's `head` owns the first) and a
  raw `Node* prev` that only looks back; the list's `tail` is a raw looker too. Every node then has exactly one owner.
  Rejected: `unique_ptr` both ways (impossible: two owners); `shared_ptr` both ways (each pair keeps the other alive, a
  cycle that never frees, `[4]`); `shared_ptr` + `weak_ptr` `prev` works but pays reference counting on every link for
  no gain, since a list has a clear owner chain. **An LRU cache (list + hash map) has a better owner: the map.**
  `std::unordered_map<int, std::unique_ptr<Node>>` owns every node, all list links (`prev`, `next`) are raw, and the
  two sentinels are plain members (`Node head_, tail_;`, no allocation). Eviction = unlink, then `map_.erase(key)`,
  which frees the node; no destructor to write and no recursive teardown, because no node owns another (verified:
  800k random ops vs a reference, clean under ASan). Pick the owner that already decides each object's lifetime.
* **The owning chain recurses on destruction, same as the trie.** Measured, 10⁶-node list: the default destructor
  (freeing `next` frees its `next`, …) **segfaults**; `~List() { while (head) head = std::move(head->next); }` frees it
  one node at a time (clean under ASan). `std::move(head->next)` detaches the second node, and assigning it to `head`
  frees the old first node, which no longer owns anything, so nothing recurses.

### My answer in 2–3 sentences

*(Interview answers to the questions at the top. I attempt each one first; where the sessions already showed it, the
answer is written from there. Each note says what came from my attempt and what was corrected.)*

**Q: Which smart pointer, when? And how should a function take one?**
*(From the `[6]` drill: right on all five ownership choices; corrected on the parameter type and the factory's return.)*

> Ownership goes in the type. One owner is the default: `unique_ptr` from `make_unique`, which is also what a factory
> returns, because the caller can upgrade it to `shared_ptr` but not the other way. `shared_ptr` only when several parts
> must keep the object alive and none knows who finishes last; `weak_ptr` for a part that must never keep it alive but
> must know if it's gone (an observer, a cache, a back-pointer), read through `lock()`. A function that only uses the
> object takes `T&` / `const T&`; it takes a smart pointer only to do something with ownership, e.g. a `shared_ptr` by
> value when it keeps its own copy (a thread that outlives the call).

**Q: How would you implement `shared_ptr`?**
*(From `[7]`: the heap count and copy-and-swap were mine; freeing on constructor failure came from a hint; `explicit`
and the C-function error check came from the review.)*

> Two pointers: the object and a heap-allocated count that every copy shares (a member count would give each copy its
> own). Copy increments it; destruction, `reset()` and assignment release: decrement, and the owner that brings it to
> 0 deletes the object and the count. Empty means no count at all. Assignment is copy-and-swap, so `a = a` and owners
> that already share need no special case. The raw-pointer constructor is `explicit`, so a raw pointer never turns into
> an owner silently, and if allocating the count throws it deletes the pointer it was given and rethrows. The real one
> puts the count in a control block (strong and weak counts, the deleter), merges it with the object under
> `make_shared`, and updates it atomically.

**Q: Why `make_shared` instead of `new`, and when not?**
*(From `[3]`, `[4]` and the `[6]` drill's Q4, where I first said the members aren't destroyed while a `weak_ptr` lives:
corrected.)*

> `make_shared` puts the control block and the object in one allocation instead of two, and no raw pointer ever
> exists, so it can't be handed to a second `shared_ptr`. The catch is `weak_ptr`: at count 0 the object is destroyed
> as usual (its members free their own buffers), but the single allocation, including the object's own bytes, stays
> until the last `weak_ptr` goes. So for an object that's large *inline* (a big array member) with long-lived
> `weak_ptr`s, allocate it separately (`new`, or a `unique_ptr` upgraded to `shared_ptr`).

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


### [5] `unique_ptr<T[]>` as an owning member: RAII's `Buffer`, rebuilt (`05_unique_ptr_array_buffer.cpp`)

**What was tested.** RAII's `07` `Buffer` with `head_` changed from `char*` to `std::unique_ptr<char[]>` (via
`make_unique<char[]>` inside `alloc()`), the destructor deleted, the deep copy and copy-and-swap kept, and 07's cases
a–d rerun. Plus `sizeof(Buffer)`, the wrong form `unique_ptr<char>` holding `new char[16]`, and the cost of
`make_unique<char[]>` vs `make_unique_for_overwrite<char[]>`. Closes RAII's last Carry-forward item (`[9]` Q2).

| Q | My prediction | Actual | Verdict |
| - | ------------- | ------ | ------- |
| 1. no copy members, then which to write | "no destructor needed, `unique_ptr`'s default destructor frees each node" | `use of deleted function 'Buffer::Buffer(const Buffer&)'`, *implicitly deleted*; write the copy constructor and copy assignment, not the destructor | **half**: the destructor part right, the wording off; the error and the list not predicted |
| 2. cases a–d | exactly the same as 07 | `aaa`/`baa`, `aaa`/`caa`, `aaa`, then `std::bad_alloc` and `zzzz` | **right** |
| 3. `sizeof(Buffer)` | the same, "since the default destructor is used" | 16, the same as 07 | **right** number, wrong reason |
| 4. `unique_ptr<char>` + `new char[16]` | no idea | compiles, 0 warnings; at scope end `alloc-dealloc-mismatch (operator new [] vs operator delete)` | — |
| 5. `memset` calls | no idea | `make_unique<char[]>` + `memset`: **2**; `make_unique_for_overwrite`: **1** | — |

(A1, C and D aren't in my file; their results are the assistant's scratch runs of the same code.)

**Q1: what the compiler did, and the rule.** With a `unique_ptr<char[]>` member and no copy members declared, the
compiler still tries to generate `Buffer`'s copy constructor, finds the member can't be copied, and marks it
**implicitly deleted** ("the default definition would be ill-formed"). So the class becomes move-only by itself, the same
as a `lock_guard` member made RAII's `Session` uncopyable. To keep `Buffer` copyable I write the copy constructor
(deep copy) and copy assignment (copy-and-swap): RAII's "Rule of 3 minus the destructor". The destructor goes because
the member's own destructor now frees the array. Wording: it doesn't free "each node". `default_delete<char[]>` does
**one** `delete[]` on the whole array (for a class type, `delete[]` would run each element's destructor first; `char`
has none).

**Q2: why the strong guarantee survives.** Same structure as 07: copy into a local (may throw, touches nothing), swap
(can't throw), the local's destructor frees the old array. Swapping two `unique_ptr`s just exchanges two 8-byte
pointers, so it's `noexcept`. Case d printed `std::bad_alloc` then `zzzz`: `d` untouched.

**Q3: 16 bytes, but not because of the destructor.** A destructor is code, not data; it never changes `sizeof`.
It's 16 because `unique_ptr<char[]>` with the default deleter is 8 bytes, the same as a `char*`: `default_delete` is an
empty struct, stored in zero bytes (`[2]`'s Q2). So the safety is free in size, as `[10]` in RAII found it free in
machine code.

**Q4: why `[]` in the type matters.** `unique_ptr<char>` uses `default_delete<char>`, which calls `delete p`. Memory
from `new[]` must be freed with `delete[]`: they're different pairs, like `malloc`/`free` in `[2]` (for a type with a
destructor, `new[]` also stores the element count in front of the array, which only `delete[]` knows how to read). The
type is the only thing that tells `unique_ptr` it's holding an array, and nothing warns when it's wrong. `T[]` also
changes the interface: `operator[]`, and no `*` or `->`.

**Q5: the hidden zero-fill.** `make_unique<char[]>(n)` does `new char[n]()`: the `()` **value-initialises**, which
zeroes all `n` bytes, the first `memset`. My constructor then writes `fill` into every byte, the second pass.
`make_unique_for_overwrite<char[]>(n)` does `new char[n]`, no zeroing, so one pass. For `Buffer`, which always
overwrites every byte, that's a wasted pass over the whole buffer. It only matters for large or hot buffers, and
`for_overwrite` leaves garbage, so it's right only when every element is written before it's read.

**Smaller points.**
* `unique_ptr<char[]>` has `operator[]`, so `head_[i]` replaces both `head_.get()[i]` and `*(head_.get() + i)` (the file
  uses all three).
* `std::swap(bufCopy.head_, head_)` works (it moves internally); `head_.swap(bufCopy.head_)` says the same without
  touching moves.
* Declaring the copy constructor suppresses the implicit **move** operations, so this `Buffer` still copies when moved
  (RAII §2). That's the Move semantics Carry-forward item, unchanged.

**The lesson.** One member type replaced the destructor and turned a shallow-copy bug into a compile error; the copy
members stay because *copying* a buffer is a decision (deep copy) the library can't make for me. Two traps come with
it: the `[]` in the type is the only thing choosing `delete[]`, and `make_unique<T[]>` zero-fills.


### [6] Stage 4 drill: which pointer, and why (one running problem: a server's config)

Five situations from `[1]`'s config problem, one at a time, each building on the last answer. No code: choose the
pointer and say why, as in an interview. (Dec 8–9, after the process change in `cpp-notes.md`.)

| Q | The situation | My answer | Verdict |
| - | ------------- | --------- | ------- |
| 1 | `load_config()` builds a `Config`; `main` keeps it; `start_server()` reads it and returns | return `unique_ptr` (one owner, default deleter); pass `const unique_ptr<Config>&` | return **right**; parameter **not the best** |
| 2 | `start_server()` now starts a thread that keeps reading the config after returning; `main` may reload | `const Config&` dangles; make both `shared_ptr` | **right** idea; two refinements |
| 3 | an admin page shows the port, must never keep a replaced config alive, must not crash | factory still `unique_ptr`, stored as `shared_ptr`; a `weak_ptr` that `lock()`s when reading | **right** tool, but given to `start_server`; missed the empty case |
| 4 | "always use `make_shared`", given the admin page's `weak_ptr` | with a live `weak_ptr`, "the members aren't cleared at count 0" | **wrong**: same gap as `[4]` Q4 |
| 5 | hot reload: the config keeps a list of components to notify, each component points back to its config | one direction `weak_ptr` (both `shared_ptr` is a cycle); components need the config all the time, so they hold `shared_ptr`; the config's list is `weak_ptr` | **right**, both choices and the reasons |

**Q1: the parameter.** `start_server` only reads the config, so ownership is none of its business: take
`const Config&` and call it with `*cfg`. `const unique_ptr<Config>&` ties the function to one way of owning a
`Config` (it can't take a local or a `shared_ptr`'s object), can be null, and its `const` forbids `reset()` /
`release()`, the only ownership operations there are, so it claims a job it can't do.

**Q2: the refinements.** (1) The old config doesn't "go out of scope": `main` *reassigns* its pointer
(`cfg = load_config(path);`), which frees the old object on that line; the thread's `const Config&` is then a
dangling **reference**, `[1]`'s case c. (2) `load_config` can keep returning `unique_ptr`:
`std::shared_ptr<Config> cfg = load_config(path);` compiles (checked), so the factory doesn't force a control block on
callers that never share. (3) What makes it work is that `start_server` takes the `shared_ptr` **by value** and gives
that copy to the thread: a second owner. A `const shared_ptr&` kept by the thread would still refer to `main`'s pointer,
which the reload just reassigned.

**Q3: who holds what.** The `weak_ptr` belongs to the admin page only; the health thread must keep its config alive
(its own `shared_ptr` copy), so a `weak_ptr` there would stop its checks at the first reload. Each part gets the pointer
that matches its relationship: `main` owns (`shared_ptr`), the thread co-owns (`shared_ptr` copy), the page only asks
(`weak_ptr`). And the read must handle the empty result, which *is* the "config reloaded, refresh" requirement:
`if (auto cfg = page_cfg.lock()) show(cfg->port); else show("config reloaded, refresh");`. The locked copy keeps
the config alive only while the page renders.

**Q4: the repeated gap, measured.** At count 0 the destructor **always** runs, members included; a `weak_ptr` holds
back only the single `make_shared` allocation: the control block plus `sizeof(Config)`. So it depends on where the
bulk lives. Measured with a 1 MB certificate cache, a live `weak_ptr`, then `reset()`:

| `Config` keeps the certs in | At `reset()` | When the page lets go |
| --------------------------- | ------------ | --------------------- |
| `std::vector<char>` (own heap buffer) | destructor runs, **1 MB freed** | the 40-byte block freed |
| `std::array<char, 1000000>` (inline) | destructor runs, **nothing freed** | **1 MB** freed only now |

The upgraded `unique_ptr` (Q2's design) allocates the object on its own, so all of it goes at count 0 either way.

**Q5: why the config's list must be the weak side.** Right, and one more reason: the config doesn't *own* the
components (the server does). If its list held `shared_ptr`s, a component the server removed would be kept alive by the
config and still get notified. With `weak_ptr`s, notifying is: `lock()` each entry, call it if alive, drop the expired
ones. One requirement comes with it: a `weak_ptr` can only be made from a `shared_ptr`, so components must be owned by
`shared_ptr`; one owned by a `unique_ptr` can't go in the list. ("Notify" just means the config calls a method on each
component, e.g. `on_reload(new_config)`.)

**Q5, revisited the next day: what the list holds, and when push even applies.** I couldn't picture
`std::weak_ptr<what?>`, because in my design the components are **functions** holding a local `shared_ptr` copy, and
nothing can point at a function's local variable from outside (it lives on that function's stack and is gone when it
returns). A notify list needs components that are **objects** living on the heap, each with its config as a member and
an `on_reload()` method, e.g. a `HealthChecker` owned by a `shared_ptr`; the list is then
`std::vector<std::weak_ptr<HealthChecker>>`, and it lives in a manager, not in `Config` (the drill's wording). A list
of *different* component types needs a common base class (→ Object model) or `std::function` (→ Lambdas), neither
covered yet, so Q5 came too early. For functions that loop, the answer is **pull**, which needs none of that: config
objects are never edited, a reload makes a new one and replaces the manager's `shared_ptr<Config> current`, and each
loop copies `current` at the top of every iteration. In-flight iterations finish on the old config; at the last
copy's end its destructor closes the old fd. `shared_ptr` handles the *lifetime*; who sees the new config is a design
choice (pull or push).

**Gaps found.** The parameter rule (use `T&` unless the function does something with ownership); attaching the right
tool to the wrong part (Q3); and, a second time, what survives count 0 under a `weak_ptr` (Q4). Not a gap: choosing
`unique_ptr` / `shared_ptr` / `weak_ptr` for a requirement, all five times.

### [7] Stage 3: the counter that fixed case (b), built from scratch (`07_config_ptr.cpp`)

**The pain it goes back to:** `[1]` case b (a registry and a caller both freed one `Config`) and the drill's Q2 (a
reload replaced the config under a worker). `shared_ptr` fixed both by counting owners. Here I built that counter for
one type: `ConfigPtr` owns a `Config` (a host string + an fd from `::open`), with copy, copy assignment, destructor,
`get()`, `use_count()`, `reset()`, and a forced failure (a global flag makes the count's allocation throw
`bad_alloc`). "Done" was measured: the fd count from `/proc/self/fd` equal at start and end, ASan/UBSan clean, 0
warnings. It took most of a day, and nearly every round was a bug about **the count**, not about ownership. That
split is the lesson: I had the design right early; the arithmetic kept being wrong.

**The design I ended with (it's what `std::shared_ptr` does):**
* The count is a `long` on the heap, and every `ConfigPtr` sharing a `Config` holds a pointer to it, so the handle is
  two pointers (16 bytes, measured), like `shared_ptr`'s. An empty `ConfigPtr` has **no** count (`nullptr`), so
  "empty" and "last owner" can never be confused.
* Every operation, written as what it does to the count:

| Operation | Count |
| --------- | ----- |
| construct from `p` | a new count of 1 (on allocation failure: `delete p`, rethrow) |
| copy | +1, if there is a count |
| release (destructor, `reset()`, the local inside `=`) | −1, **stored**; if now 0, delete the `Config` and the count |
| copy assignment | none of its own: copy `obj` into a local (+1), swap pointers with it, the local's destructor releases my old share (−1) |

* `explicit` on the raw-pointer constructor, so only code that names `ConfigPtr` can create an owner.
* `ConfigPtr(nullptr)` reports `use_count` 1, a deliberate choice: `std::shared_ptr<Config>((Config*)nullptr)` also
  reports 1 (measured). The statement had asked for 0; either works if it's written down.

**My predictions:**
* **Q1 (where the count lives) — right, my own:** a separate block every copy points to; a member count would give
  each copy its own number, and when `c` copies `b` nothing can reach `a`'s.
* **Q2 (assignment order) — right in the end:** copy-and-swap, which I wrote on my own. But the explanation named
  the wrong object ("if I always released **other**"): it's releasing ***this* first** that breaks `a = a`.
* **Q3 (who frees `p` when the constructor throws) — half right, from a hint:** catch, delete, rethrow. The second
  option, "make the members `unique_ptr`", is wrong (below).

**Where I went wrong, in order** (each one measured; this is the part worth rereading):

1. **"The copy has to tell the original not to delete."** I pictured the count *inside* the first `ConfigPtr`, so a
   copy constructor taking `const ConfigPtr&` couldn't update it. Two fixes to that picture. There is no "original":
   in check a the first owner dies first and the registry's copy keeps the `Config`, so all owners must be equal. And
   `const` protects an object's **members**, not what a pointer member points to: through a `const Holder&`,
   `h.n += 1` fails (`assignment of member 'Holder::n' in read-only object`) but `*h.p += 1` compiles and changes the
   `int`. With the count behind a pointer, the copy constructor never touches `obj` itself, and the `const&` stops
   mattering. That was Q1.

2. **`*(this->m_countOwners)++` — three times.** Postfix `++` binds tighter than `*`, so this moves the *pointer* one
   `long` forward, reads the old value and throws it away. The count never changes; the copy now points 8 bytes past
   the allocation, and its destructor read there (ASan: `heap-buffer-overflow ... 0 bytes to the right of 8-byte
   region`). The compiler warned **every time** (`value computed is not used [-Wunused-value]`); I fixed it in the
   copy constructor and destructor and it came back in `operator=`. Fix: `++*p` / `--*p` (unary operators in front
   apply right to left, so it's `++(*p)`), drop `this->`, build with `-Werror`.

3. **A count of 0 for empty pointers.** The default constructor allocated a count of 0. Two empties copied from each
   other shared it: 0 → 1 → (the copy dies, `<= 1` so it frees the count) → the original dies and reads freed memory
   (use-after-free). `<= 1` treated "empty" and "last owner" as one case. Fix: empty means **no count at all**.

4. **`delete this` in copy assignment**, meant as "run my destructor's logic". It also frees the `ConfigPtr`'s *own*
   memory, which was never `new`-ed (it's on the stack or inside the vector). The release logic goes in a private
   helper that the destructor, `reset()` and assignment share.

5. **The constructor that throws.** I reasoned correctly that `~ConfigPtr` never runs and that no ordering of the
   init list helps (`p` existed before the constructor started), but stopped before the conclusion: in
   `ConfigPtr p(new Config(...))` the caller never stored the pointer, so nobody else *can* free it. Ownership passes
   at the call, so the constructor frees it on its own failure path. Two ways, both checked (`~Config` printed, then
   `caught`, no leak report): (a) allocate the count in the body inside `try`, and in `catch (...)` `delete p; throw;`
   (a `try` in the body can't see a throw from the init list); (b) my RAII rule one step earlier: give `p` to a
   **local** `unique_ptr` first, allocate, then `release()` it into the member. libstdc++'s `__shared_count` does (a)
   by hand (`shared_ptr_base.h`: `__try { _M_pi = new _Sp_counted_ptr(...); } __catch(...) { delete __p;
   __throw_exception_again; }`). A `unique_ptr` **member** (my Q3's second option) would protect the constructor but
   breaks everything after: it deletes when *each* `ConfigPtr` dies, not the last, and it can't be copied. And
   `ConfigPtr` must never be given a stack object: its last owner calls `delete` on a stack address (ASan:
   `attempting free on address which was not malloc()-ed`), and the stack object is destroyed a second time anyway.

6. **`cfg = new Config(...)` deleted the *new* config.** `operator=` takes `const ConfigPtr&`, so the compiler quietly
   built a **temporary** `ConfigPtr` from the raw pointer; combined with bug 2 in `operator=`, the temporary's count
   stayed 1 and it deleted `caseBFinalConfig` at the `;`, before "during case C" printed. The real fix (from the
   review) is `explicit`: a one-argument constructor is an implicit conversion unless marked `explicit`, and for an
   owning type that means a raw pointer turns into an owner without a word. The worst form, measured: a function
   taking `const ConfigPtr&` called with a raw pointer freed the caller's `Config` when it returned, and the caller's
   next read was a SEGV. With `explicit` (and with `std::shared_ptr`) that call doesn't compile: `invalid
   initialization of reference of type 'const ConfigPtr&' from expression of type 'Config*'`.

7. **Two off-by-ones that cancelled.** After fixing the precedence I used postfix forms, which return the **old**
   value. The copy constructor did `*c = (*c)++`: the right side bumps the count and returns the old value, which the
   assignment writes back, so a copy changed nothing (`-Wsequence-point` warned); and with no count, the `*c` on the
   left dereferenced null (SEGV copying an empty one). The release did `currentCount = (*c)--` and deleted at
   `<= 0`, one step late. With exactly two owners the two errors cancel, which is why my `main` (checks a and b only)
   looked right. One owner leaked (48 bytes, 2 allocations); three owners freed the `Config` early and hit
   use-after-free. **A test with two owners can't catch an off-by-one that two owners hide.**

8. **Patching the symptom instead of the model.** The next version replaced `(*c)--` with `(*c) - 1`, which computes
   a value and never stores it, so the count never went down (my own `main`: fds 4 → 5 → 6 → 7, 180 bytes leaked), and
   added an increment after copy-and-swap even though the copy had already counted (`b = a` gave 3, `a = a` gave 3).
   What fixed it for good was the table above: write what each operation does to the count, then check every line
   against it. After that one pass, all checks passed, and a fuzz test against `std::shared_ptr` (six of each, 2,000
   rounds × 60 random new / assign / reset / copy / forced-failure steps, comparing every `use_count` after every step)
   found nothing.

9. **From the review: `try`/`catch` around `::open`.** The `catch` never runs: **C functions don't throw**, they
   return an error value (`-1`, `NULL`) and set `errno`. At the C-to-C++ boundary you check the return value and
   throw yourself, exactly as `open_fds()` already did for `opendir`. Fixed: `Config("bad", "/no/such/file")` now
   throws `No such file or directory` and the fd count is unchanged.

10. **The `DIR` helper (`open_fds()`).** `std::make_unique<DIR>(::opendir(...), &::closedir)` doesn't compile:
    `make_unique` means "`new` a fresh `T`" with the default deleter (and `DIR` is an incomplete type, so it can't be
    `new`-ed). An object a C API created is adopted by passing the returned pointer to the `unique_ptr` constructor.
    Then `decltype(&::closedir)` brought back `[2]`'s `-Wignored-attributes` warning (and a 16-byte handle); a deleter
    struct with `operator() const` fixed both. Also kept from the first version: `errno = 0` before every `readdir`,
    because `NULL` means both "end" and "error", and only `errno` tells them apart (`man 3 readdir`).

**Smaller slips:** the case-d lines labelled "configObjB" printed `configObjA.use_count()`, and the last fd print
came while `cfg` was still alive, so start = end couldn't be checked until each case got its own scope.

**What it costs:** all O(1). Each owned `Config` is **two** heap allocations (the `Config`, then an 8-byte count) in
two places; `make_shared` puts them in one (`[3]`: 48 bytes vs 32 + 24). Every copy and release touches the count,
a plain `long`: two threads copying at once would race on it (→ Concurrency, already on Carry-forward). `push_back`
copies, so +1 then −1 when the local dies; moves remove that pair (→ Move semantics).

**Lesson.** The interview question "implement `shared_ptr`" is less about the design (a heap count every copy points
to, decremented by the last owner, an `explicit` constructor that frees on failure) than about getting every count
change exactly right, including the empty case and `a = a`. Write the per-operation table first; use `++*p` / `--*p`
(prefix returns the **new** value, which is what "is it zero now?" needs); treat every warning as an error; and test
one, two and three owners, not just the two the bug story needs.

---

## 4. Capstone

Two parts, both cold and unassisted, both on the topic's running problem (a server's config and its reload). The
full statements, checks and predict questions are in the files; the outcomes go here after the review.

**Part 1, build from scratch (`08_capstone_config_reload.cpp`): config hot-reload, finished.** A factory, a manager
that owns the current config and notifies registered health checkers on reload, a server that owns the checkers, an
admin page that only looks, and a check "in flight" simulated by holding a checker's config. Every pointer choice is
mine; the requirements only say what each part needs (keep alive, never keep alive, know when gone). Measured: the fd
count at each step (the old config's fd must close exactly when its last user lets go), live checkers and the
manager's list size after a removal, a failed reload that changes nothing, LSan clean, fds back to the start. Predict
questions aim at the two gaps from the drills: who keeps what alive (and why a look-only pointer can still *see* a
config someone else is holding), and what a weak reference keeps allocated after count 0.

**Part 2, debug (`09_capstone_debug_reload.cpp`, the assistant's program):** one reload run with six planted
ownership bugs, 0 warnings at compile time. I find each one (gdb first, then the sanitizer report), name the mistake,
and fix it with the right tool for that part. Done when it prints the intended lines, is sanitizer-clean and leak-free,
and the fd count ends where it started.

**Part 1 outcome (Dec 13): passed after two review rounds.** Final: `-Werror` clean, ASan / UBSan / LSan clean, also
clean under libstdc++'s debug mode (`-D_GLIBCXX_DEBUG`), checks a–f as specified, fds 4 → 4. Extra tests passed: four
checkers with two removed (c1+c3, c3+c4, c1+c2), notified correctly on two reloads in a row; `HealthChecker` not
copyable.

**The design, every pointer chosen by me and all of them right on the first try:** the factory returns
`unique_ptr<Config>`, promoted on arrival; the manager owns the current config (`shared_ptr<const Config>`); each
checker co-owns the config it's on; the manager's list is `std::vector<std::weak_ptr<HealthChecker>>` (it notifies,
the server owns); the server (`main`) owns the checkers as `shared_ptr`; the admin page is a `weak_ptr<const Config>`;
an in-flight check is a `shared_ptr` copy from `config()`. A failed reload changes nothing because `m_config` is only
assigned once `load_config` returns. This is the push design `[6]` Q5 couldn't picture, built.

**Predictions:**
* **Q1 (alpha's count during the pin) — right:** 3 at step a (manager, disk, net), 4 once `pinned` copies it, 1 after
  the reload. The admin page's `weak_ptr` adds nothing; it sees alpha exactly as long as someone *else* keeps it alive.
* **Q2 (what stays after count 0) — half right, third time this came up:** destroyed and fd closed at
  `pinned.reset()`, yes. But I guessed the control block goes too because the object came from `make_unique`. It
  stays in **both** cases, since the `weak_ptr` needs it to answer "expired?". What differs is the **object's own
  bytes**: a separate allocation (made by `make_unique`, then promoted) is freed at count 0; under `make_shared` they
  stay with the block until the last `weak_ptr` goes (`[6]` Q4's table).
* **Q3 (why the list is weak) — wrong:** I said an owning list would keep the *configs* alive; it holds *checkers*, so
  it would keep removed `net` alive (live 2, still notified, the list never shrinks). Checkers owning the manager as
  well would be a cycle: nothing destroyed, LSan, fds ending at S+1. Part 2's bug 6, fixed earlier the same day.

**What the review found:**
1. **Pruning with saved positions.** I collected iterators to the expired entries, then erased them one by one. Each
   `erase` shifts the tail left, so every saved position after the first points one slot off: with c1 and c2 removed it
   erased **live c3** and kept dead c2, and the count still read 2. Only the *next* reload showed it (`c4 now on c`,
   nothing for c3). My `main` removes one checker, so it couldn't see this. **Second round:** `m_members.erase(it);`
   with the return value dropped: correct output by luck (a `vector` iterator is a pointer that now aims at the
   element that slid in), invisible to ASan (no freed memory), caught at once by `-D_GLIBCXX_DEBUG`: `attempt to
   compare a singular iterator to a past-the-end iterator`. Fix: `it = m_members.erase(it);`, notify-or-prune in one
   pass.
2. **A copy broke the live count.** The destructor decremented `liveCount`; the generated copy constructor didn't
   increment it: one copy, both gone, `liveCount` = `18446744073709551615` (0 − 1 in a `size_t`). RAII's rule of three:
   a class whose destructor maintains something decides what a copy means; here, no copies.
3. **Unchecked `lock()->` on the admin page** in steps a and b (part 2's bug 5 again, same day): one helper that
   locks once into a local, so the copy dies when it returns.
4. **`shared_ptr<const Config>`** (configs are replaced, never edited, so the type says read-only), and `const` on
   `current()` / `config()` / `listener_count()`.

**Part 2 outcome (Dec 13): passed, all six found, two fixes needed a second round.** Final run: 0 warnings, ASan /
UBSan / LSan clean, the six lines in order, `fds at start 4, at end 4`.

| # | The planted bug | What the sanitizer showed | Fix |
| - | --------------- | ------------------------- | --- |
| 1 | `std::unique_ptr<FILE>` on `fopen`: the default deleter `delete`s what `malloc` made (and never `fclose`s) | `alloc-dealloc-mismatch (malloc vs operator delete)` | a deleter struct calling `fclose` |
| 2 | `std::unique_ptr<char>` holding `new char[128]` | `alloc-dealloc-mismatch (operator new [] vs operator delete)` | `unique_ptr<char[]>` |
| 3 | `worker_config(cfg.get())` built a `shared_ptr` from a raw pointer `cfg` already owned: two control blocks, so the reload freed alpha under the worker | `SEGV` reading `worker->host` (the freed string read inside libc) | the function takes `const shared_ptr<Config>&` and returns a share |
| 4 | the status line kept a raw `const Config*`: no way to ask "still alive?" | `SEGV` reading `status_view->host` after `worker.reset()` | `weak_ptr` + `lock()` |
| 5 | the admin page's `weak_ptr` was used as `lock()->host` with no check | `SEGV on unknown address 0x000000000008` (a null `shared_ptr`) | check the locked copy before use |
| 6 | `Manager` and `Checker` held `shared_ptr`s to each other | LeakSanitizer, and the fd count ended one high | `weak_ptr` (I made both directions weak) |

**Where I went wrong on the way:**
* **Bug 3, first round:** I fixed `main` (copied `cfg` directly) and left `worker_config(Config*)` unchanged, so the
  trap stayed in the code for the next caller. Fixing the *part* means changing its signature to take what the caller
  already owns.
* **Bug 5, first round:** `expired()` and then `lock()->`, two steps: exactly what `[4]` and §2 warn about (safe with one
  thread, a race once a reload runs on another). Second round: lock once into a local, then branch. Better still,
  `if (auto c = w.lock()) … else …`, so the locked copy dies at the brace instead of pinning the config to the end of
  `main`.
* **Bug 6, the reason:** I wrote that a cycle causes "a large recursive call in the destructor or resources not
  released". Only the second: in a cycle no count reaches 0, so **no destructor runs at all**. (The recursion is a
  different problem: destroying a long chain of `unique_ptr`s, `[4]` / Tries `[1]`.) And **one** weak direction is
  enough: with only `Checker → Manager` weak and the list left as `shared_ptr`, the run was still clean (measured).
  Which side is weak follows ownership: the server owns checkers, so the manager's list is the weak side (part 1's Q3).
* **The admin page and the status line are separate bugs:** one had the wrong type (raw), the other the right type used
  wrong (an unchecked `lock()`). At first I wrote them up as one.
* While hunting I first assumed the status line had to keep alpha alive to print anything; it's the other way round:
  alpha dying at `worker.reset()` is correct, and the status line's job is to *notice*. A raw pointer can't, which is
  what made it the bug.
