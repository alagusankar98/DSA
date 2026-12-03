# RAII + Rule of 0 / 3 / 5

> **Topic 1 of the Modern C++ track** (`roadmap.md` §4). Notes grow as I learn. Experiments are the `.cpp`
> files in this folder, each with an entry in §3.
>
> **Build any experiment with:** `g++ -std=c++20 -Wall -Wextra -fsanitize=address,undefined file.cpp && ./a.out`

**Questions I should be able to answer cold by the end:**
* What is RAII, and why does it make cleanup automatic even when an early `return` or an exception skips the rest of the function?
* What exactly happens, and in what order, when an object goes out of scope (members, base classes, arrays)?
* Which special member functions does the compiler generate on its own, and when does it stop generating them?
* Rule of 3 / 5 / 0: what each one says, and *why* owning a raw resource forces it.
* What goes wrong with a copied raw-pointer owner (shallow copy → double free), and how `= delete` or a smart-pointer member fixes it.
* What it costs: does RAII add any runtime overhead compared with a manual `free` / `delete`?

**Already seen in DSA (fold these in first):**
* `NeetCode/09-Tries/README.md` `[1]` Implement Trie: the missing Rule of Three (a raw-pointer owner with a destructor but compiler-generated copies), fixed with `= delete`. Also why `delete &root_` on a by-value root is UB, and the iterative vs `unique_ptr` destructor trade-off.
* `NeetCode/09-Tries/README.md` `[3]` Word Search II: pruning a node by nulling the parent's pointer **leaks** it. Cutting the link isn't freeing the memory.
* `NeetCode/01-Linked-List/readme.md` `[8]` LRU Cache: deleting the copy and move operations on a class that owns nodes.
* `NeetCode/01-Linked-List/readme.md` `[5]` Remove Nth Node: a stack-allocated dummy node (automatic cleanup) vs a `delete` you have to write yourself.
* `NeetCode/08-Trees/README.md` Serialize/Deserialize: `new`-ed nodes the caller must free, and how `unique_ptr` children would make that automatic.

**Already seen in C++:** none in this track yet. **But outside this repo** I already wrote RAII lock guards in a
C++ gRPC distributed-file-system project (`ScopedFileLock`, `ScopedAsyncLock`: release a lock in the destructor
so a client dying mid-transfer can't deadlock a file). `ScopedFileLock` was audited against the two traps below and a
copy in §3 `[2]`: it failed both the ownership test and the copy test.

**Anchor for stage 1:** my own cleanup problem from a C project. A mutex was
locked and a key added, then 10 failure paths each needed a different mix of cleanups, handled with a pile of
`goto` labels. Rewrite it with RAII, and run into the two traps that a "lock + add key in one constructor" design
hides: **(a)** if adding the key throws, the destructor never runs (the object never finished constructing), so
the mutex stays locked; **(b)** the key must be removed only on *failure*, so the guard needs a
commit/dismiss step (the same idea as `unique_ptr::release()`).

**Carry-forward:**
* **"Is the thing my handle points to still alive?"** A raw pointer, reference or iterator can't answer that (§1.4).
  `std::weak_ptr::lock()` can. → Smart pointers.
* **Waiting for a held key without deadlocking:** the waiter must give the mutex back while it sleeps
  (`std::condition_variable::wait`, with `wait_for` as a timeout so a crashed holder can't hang it). → Concurrency.
* **Re-entrant acquire:** if the same owner may acquire twice, release has to count (like `std::recursive_mutex`),
  or the second acquire should fail loudly. Seen in §3 `[2]`; the fix is in the `ScopedFileLock` rewrite.

**Sources:** learncpp.com (main text) · cppreference (exact rules) · CppCon "Back to Basics" talks (tired blocks) · an LLM as quizmaster, with every claim checked by an experiment.

---

## 1. Core Fundamentals

*(Filled in as I learn: concepts first, then what the compiler generates, then what it costs in hardware.)*

### 1.1 The destructor is the cleanup hook, so the object must carry its own undo information

RAII ties a resource to an object's lifetime: the constructor acquires it, the destructor releases it, and the
compiler calls the destructor on **every** way out of the scope (normal end, early `return`, exception). That
replaces the C pattern of one `goto` label per failure path, where each path has to remember its own mix of
cleanups (the anchor demo, `01_anchor_demo.cpp`, forgets one on purpose, and the mutex stays locked).

**A destructor takes no arguments.** So everything it needs to undo the work has to be stored in the object when
the work is done. Every RAII type holds a *handle* to what it acquired: `std::lock_guard` keeps a reference to the
mutex, `unique_ptr` keeps the pointer (and the deleter), a `FILE*` wrapper keeps the `FILE*`, a key guard keeps the
key (or an iterator to it).

### 1.2 Only a finished object gets a destructor

**A destructor runs only if the constructor finished.** If the constructor throws, the object never existed, so
its destructor never runs. But the **members that were already constructed are destroyed** on the way out, in
reverse order. This is trap (a): `lock()` called in the constructor body, then `add_key()` throws. The mutex
isn't a member, so nothing unlocks it.

**The fix is structural:** make each resource its own RAII member (`std::lock_guard` for the mutex, a key guard for
the key) and declare them in the order they're acquired. Members are constructed in **declaration order** (not
initialiser-list order) and destroyed in **reverse**. So if the key member throws, the lock member is already
built and unlocks. On a normal exit the key is rolled back first, while the lock is still held, then the lock
goes. The outer class may then need no destructor of its own (Rule of Zero).

`noexcept` on the constructor does **not** help. It doesn't stop a throw; it turns any escaping exception into
`std::terminate`. Measured: a `noexcept` constructor that throws aborts the program (exit 134), the `catch` never
runs, and GCC even warns `'throw' will always call 'terminate'`.

**Stack unwinding:** when an exception leaves a scope, the destructors of every fully constructed local run on
the way out. A `goto` cleanup label never runs when an exception jumps past it; a destructor does. That is the
real reason RAII beats `goto` in C++.

### 1.3 Different resources, different lifetimes: commit / dismiss

A guard's destructor runs on success **and** failure, and it can't tell which. Some cleanup is "always"
(unlock), some is "only on failure" (remove the key I just registered). The second kind isn't owned by the guard
for good: it's owned **until the work succeeds**, then handed off (to the registry). `unique_ptr::release()` is the
same idea: "stop owning this; don't free it when you die."

The mechanism is a flag: a `committed_` member, set by a `commit()` call written as the **last line of the success
path**. Every early `return` and every exception exits before reaching it, so they all roll back without listing
them. (`std::uncaught_exceptions()` can tell a destructor that an exception is in flight, but it misses plain
`return -1` failures, so it doesn't fit an error-code function.)

**Undo only what you did.** If the key was already there before the guard ran (`insert` returned `false`), the
guard didn't create it and must never erase it. What to do instead is a *policy* question:

| What the key means | On "already present" |
| --- | --- |
| an identity (register a unique ID) | fail loudly before taking ownership: throw (the lock member unwinds) or return an error from a factory |
| a lease ("this file is in use") | wait, but never while holding the map's mutex (the holder needs it to release) |
| a lease I already hold (same thread or client) | waiting means waiting for myself. Fail loudly (store the owner id), or count re-acquires like `std::recursive_mutex` |

### 1.4 The handle: a safe copy or a cheap pointer

`std::set` (a red-black tree) stores every key in its own heap node, and **a node never moves** until it's erased.
`insert` returns `{iterator, bool}`; for a set, the iterator is effectively a pointer to that node.

| Handle the guard stores | Cost | Failure mode |
| --- | --- | --- |
| a copy of the key string | a `malloc` per guard once the key is past 15 chars (libstdc++'s in-object buffer), plus an O(log n) search again in `erase(key)` | none: `erase` of a missing key does nothing |
| the iterator from `insert` | no copy, `erase(it)` unlinks the node directly | dangles if that node is erased by someone else, or the set dies first |

(In a `vector`, an insert can reallocate and move every element, so saved pointers dangle. A set's nodes don't
move, which is why its iterators survive other inserts and erases.)

**A dangling handle can't be detected at runtime.** The freed node's address looks the same as before. It isn't
`nullptr`, and there's no `end()` to compare with in the destructor. Measured, an `erase(it)` after the node was
already erased:

| Build | Result |
| --- | --- |
| no flags | segfault (exit 139), by luck; it could as easily corrupt the tree silently |
| `-fsanitize=address` | `heap-use-after-free`, pointing at the line |
| `-D_GLIBCXX_DEBUG` | `attempt to copy-construct an iterator from a singular iterator`, abort |

So validity is **designed, not checked**: the guard holds the mutex for its whole life (no other thread can touch
the set), only the guard erases a key it owns, and the guard is a local whose lifetime nests inside the set's. If
that nesting can't be guaranteed, store the copy.

## 2. Quick Reference

*(Rules and a cheat sheet, filled in as I learn.)*

* Destructor runs ⇔ the constructor finished. Already-built members are destroyed even when the constructor throws.
* Members: constructed in **declaration** order, destroyed in reverse. Declare the resource acquired first, first.
* A `noexcept` function that throws → `std::terminate`. It is a promise, not a guard.
* One resource per RAII member; don't call `lock()` raw in a constructor that can still throw. Use `std::lock_guard`.
* A guard undoes **only what it did**: check `insert`'s `bool`; roll back on failure with a `commit()` flag.
* Never wait while holding the mutex the holder needs to release.
* **A user-declared destructor** still leaves an implicit **copy constructor** (deprecated, but generated) and
  suppresses the implicit **move** constructor, so `std::move(guard)` silently **copies**. `-Wall -Wextra` print
  nothing; only `-Wdeprecated-copy-dtor` warns.
* A **reference member** implicitly deletes copy *assignment*, not copy *construction*.
* On a `std::shared_mutex`: readers take `std::shared_lock`. `std::unique_lock` is exclusive, so readers block readers.

### My answer in 2–3 sentences

*(Cold interview answers to the questions at the top, written only once I can say them without notes.)*

---

## 3. Experiments & Lessons

*(One `### [N] Name` block per `.cpp` file or quiz: what I tested, my prediction, what actually happened, why, and the lesson.)*

### [1] Anchor: `goto` cleanup vs a naive "lock + add key" guard (`01_anchor_demo.cpp`, the assistant's demo)

**What was tested:** a short program built from my old C problem (lock a mutex, add a key, several steps that can
fail). Act 1 is the C way: every failure path unlocks and erases by hand, and one path forgets the unlock. Act 2
is a naive RAII guard that calls `lock()` and `add_key()` in its constructor, and `erase()` + `unlock()` in its
destructor. A `report()` checks the mutex **from a second thread** (`try_lock()` on a mutex the calling thread
already owns is UB, so the check can't run on the owner).

**My predictions vs the output:** all 6 lines right.

| Case | Output | Why |
| --- | --- | --- |
| C-style, fail at step 1 | free, keys=0 | that path cleans up both |
| C-style, fail at step 3 | **LOCKED**, keys=0 | that path forgot `unlock()`; other threads now block forever |
| RAII, fail at step 2 | free, keys=0 | the destructor runs on the early `return` |
| RAII, **success** | free, **keys=0** | trap (b): the destructor rolled back a *successful* registration |
| RAII, `add_key("")` throws | **LOCKED**, keys=0 | trap (a): the constructor never finished, so no destructor |

**Where I went wrong:** I predicted line 4 correctly but read it as normal behaviour ("the destructor gets called
anyway"). It's a bug: the call succeeded, so the key should still be there. **Read every output against what
the function is *for*, not only against what the code does.**

**Follow-up questions I asked, answered:**
* *Why copy `k` into a member instead of using it directly?* The destructor takes no arguments, so the object must
  carry what it needs to undo the work (§1.1).
* *Who unlocks after Act 1's bug?* `main` can, only because the main thread is the owner. A non-owner `unlock()` is
  UB, and a second `lock()` by the owner is UB too (on glibc it usually hangs), not a guaranteed deadlock.
* *Fix for trap (a)?* I suggested two: a `noexcept` constructor (wrong, it terminates; §1.2) and one RAII member
  per resource (right, with the declaration-order rule; §1.2).
* *How does the destructor know it's on a success path?* It doesn't; a `commit()` flag tells it (§1.3).
* *How do I know my stored iterator dangles? And what if the key is already present?* You can't check; you design
  it out (§1.4). "Already present" is a policy choice, and waiting while holding the mutex deadlocks (§1.3).

**Lesson:** the two traps are one idea seen twice. **A guard must own exactly what it acquired, for exactly as
long as it should**: not longer (the rolled-back success), not shorter (the half-built object that unlocks nothing).

### [2] Audit: my old `ScopedFileLock` from the gRPC file service (`02_scoped_file_lock_audit.cpp`)

**The code:** `ScopedFileLock` stores a `ThreadSafeMap&` and a copy of the key; its constructor acquires
**nothing**, and its destructor calls `map_.remove(key_)`. Acquiring is a separate `insert(key, clientId)` made
by the caller. `insert` returns `true` if the key is new, **or if it's already held with the same value**;
`get`, `insert` and `remove` each lock a `std::shared_mutex` for one map operation.

**My prediction:** it "gets deadlocked waiting for a lock to be released."

**What actually happened** (both classes compiled unchanged, ASan/UBSan, two scenarios):
* **Nothing in these classes can deadlock.** Each method takes and drops the mutex inside one call; nothing holds
  it while waiting. Any waiting lives in the caller's loop, which is where a hang would have to come from.
* **Bug 1: re-entrant acquire, unconditional release → two writers.** Client A acquires `f.txt` twice (both
  `insert`s return `true`, since the value matches) and holds two guards. The inner guard dies and removes the
  key while the outer one is still alive. Then client B's `insert` returns `1` and the holder becomes `'B'`
  while A is still writing. The "same value → true" rule was probably meant to make retried requests idempotent,
  which is a good idea, but the release has to match it: a per-holder count, or a three-way acquire result
  (*new* / *already mine* / *someone else's*) where only the *new* guard ever removes.
* **Bug 2: `std::move(guard)` silently copies.** The user-declared destructor suppresses the implicit move
  constructor, but the implicit copy constructor is still generated. `ScopedFileLock b = std::move(a);` compiled,
  made a copy, and **both** guards called `remove`. Harmless in the test (the second `remove` hit an empty
  slot), but if another client acquired the key between the two destructors, the second `remove` would delete
  *their* lock. `-Wall -Wextra`: **0 warnings**; only `-Wdeprecated-copy-dtor` reports it. Copy *assignment* was
  already deleted, but only because of the reference member. This is the Rule of 3/5, and the same bug as the
  Trie (`NeetCode/09-Tries/README.md` `[1]`) and the LRU Cache re-solve.
* **Bug 3 (performance): `get()` takes an exclusive lock.** Its comment says "read lock", but `std::unique_lock` on
  a `shared_mutex` is exclusive, so every reader blocks every other reader and the `shared_mutex` costs more than
  a plain mutex for no gain. Readers take `std::shared_lock`.
* **Lifetime:** `map_` is a reference, so the guard must not outlive the map (§1.4). Fine if the map belongs to a
  server object that outlives every request handler.
* **What it got right:** with nothing acquired in the constructor, trap (a) can't happen, and the destructor does run
  on every exit, including exceptions. That's the original goal: a request that fails halfway can't leave a file
  locked, **as long as the handler actually unwinds**. A crashed or killed process runs no destructors, so a
  lock held for it needs a timeout or a lease expiry.

**Lesson:** the guard was **half of RAII**. With acquisition outside the constructor, it can't know whether it owns
the key, so it releases unconditionally. **Acquire in the constructor, or the guard can't know what it owns. And
copying an owner is a bug until you decide what a copy means.**

---

## 4. Capstone

*(Added at the end of the topic: build from scratch, debug, and/or a "why it's necessary" scenario. The problem statement goes here, then the review outcome.)*
