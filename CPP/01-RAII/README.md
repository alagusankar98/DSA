# RAII + Rule of 0 / 3 / 5

> **Topic 1 of the Modern C++ track** (`roadmap.md` §4). Notes grow as I learn. Experiments are the `.cpp`
> files in this folder, each with an entry in §3.
>
> **Build any experiment with:** `g++ -std=c++20 -Wall -Wextra -fsanitize=address,undefined file.cpp && ./a.out`

**Questions I should be able to answer cold, with the answers** *(filled in at the close; the same answers as §2,
where the notes say what I got wrong first)*:
* **What is RAII, and why does it make cleanup automatic even when an early `return` or an exception skips the rest of the function?**
  RAII (Resource Acquisition Is Initialization) means a resource is acquired in an object's constructor and released
  in its destructor, so the resource's lifetime is the object's lifetime. A fully constructed local object is
  destroyed whenever its scope ends, by a normal exit, an early `return`, or stack unwinding from an exception, so
  its destructor runs and frees the resource on every path.
* **What exactly happens, and in what order, when an object goes out of scope (members, base classes, arrays)?**
  Construction goes in three steps: base classes, then members **in declaration order** (the initialiser-list order
  is ignored, `-Wreorder` warns), then the constructor body. The object counts as built only when the body
  **finishes**. If anything throws on the way, everything that already finished is destroyed in reverse, and nothing
  that didn't finish gets a destructor: not the member that threw, not the object itself. Destruction of a finished
  object mirrors it: the destructor body first (every member still alive), then members bottom to top, then bases.
* **Which special member functions does the compiler generate on its own, and when does it stop generating them?**
  It can generate six: the default constructor, the destructor, the copy constructor and copy assignment, and the
  move constructor and move assignment, each only if I declared nothing that suppresses it. Declaring any
  constructor removes the default constructor; declaring a destructor or a copy operation removes both moves while
  the shallow copies are still generated (deprecated); declaring a move operation makes both copies deleted. So a
  class that only writes a destructor gets the worst mix for an owner: no moves, shallow copies.
* **Rule of 3 / 5 / 0: what each one says, and *why* owning a raw resource forces it.**
  Rule of 3: if a class needs to write any one of the destructor, copy constructor or copy assignment, it needs all
  three, because the need means it owns something and the generated copies would only copy the handle (two owners, a
  double free). Rule of 5: also write the two moves, because a user-declared destructor removes the implicit moves
  and every "move" silently becomes that deep copy (or fails if copies are deleted). Rule of 0: everywhere else,
  write none of the five: hold resources in RAII members (`std::vector`, `std::string`, `std::unique_ptr`) and the
  generated members do the right thing.
* **What goes wrong with a copied raw-pointer owner (shallow copy → double free), and how `= delete` or a smart-pointer member fixes it.**
  The generated copy copies the pointer, not what it points to, so two objects own one resource. When either one is
  destroyed it frees the resource, leaving the other dangling, and its destructor later frees it again: a double
  free. `= delete` on the copy constructor and copy assignment makes every copy a compile error. A `std::unique_ptr`
  member already has its copies deleted, so the enclosing class's generated copies are deleted too, while its moves
  still work, with no special members written at all. The third option is a real deep copy, written by hand (`07`).
* **What it costs: does RAII add any runtime overhead compared with a manual `free` / `delete`?**
  Nothing on the path that actually runs: at `-O2`, `lock_guard` compiles to the same `lock`/`unlock` calls as
  hand-written code, and `unique_ptr::get()` is free. The only extra machine code is a landing pad that frees the
  resource if an exception passes through, kept in a cold section; correct manual code would need the same cleanup
  as a hand-written `try`/`catch` in every function.
* **Can a destructor throw? What happens if it does, and how do you report a cleanup error instead?**
  A destructor is implicitly `noexcept`, so an exception that escapes it calls `std::terminate` on the spot: no
  `catch` anywhere can see it. So the destructor does its cleanup and swallows any error (`catch (...)` inside it).
  If the caller needs to react to that error, expose the same work as a public method (`flush()`, `close()`) that
  can throw normally, call it before the object dies, and leave the destructor as the silent fallback.
* **How do you write a copy assignment that leaves the object unchanged if it throws (the strong guarantee)?**
  Build the copy with the copy constructor into a local object first, instead of overwriting my own contents in
  place. If the copy constructor throws, `*this` was never touched; if it succeeds, I swap my members with the
  local's, and swapping pointers and sizes can't throw. My old contents now sit in the local, whose destructor frees
  them when it goes out of scope at the `return`, so nothing leaks either (and `a = a` is safe without a check).

**Already seen in DSA (fold these in first):**
* `NeetCode/09-Tries/README.md` `[1]` Implement Trie: the missing Rule of Three (a raw-pointer owner with a destructor but compiler-generated copies), fixed with `= delete`. Also why `delete &root_` on a by-value root is UB, and the iterative vs `unique_ptr` destructor trade-off.
* `NeetCode/09-Tries/README.md` `[3]` Word Search II: pruning a node by nulling the parent's pointer **leaks** it. Cutting the link isn't freeing the memory.
* `NeetCode/01-Linked-List/readme.md` `[8]` LRU Cache: deleting the copy and move operations on a class that owns nodes.
* `NeetCode/01-Linked-List/readme.md` `[5]` Remove Nth Node: a stack-allocated dummy node (automatic cleanup) vs a `delete` you have to write yourself.
* `NeetCode/08-Trees/README.md` Serialize/Deserialize: `new`-ed nodes the caller must free, and how `unique_ptr` children would make that automatic.

**Already seen in C++:** none in this track yet. **But outside this repo** I already wrote RAII lock guards in a
C++ gRPC distributed-file-system project (guards that release a lock in the destructor, so a client dying
mid-transfer can't deadlock a file). Its file-lock guard was audited against the two traps below and a copy in
§3 `[2]` (using a re-created version, not the original code): it failed both the ownership test and the copy test.

**Anchor for stage 1:** my own cleanup problem from a C project. A mutex was
locked and a key added, then 10 failure paths each needed a different mix of cleanups, handled with a pile of
`goto` labels. Rewrite it with RAII, and run into the two traps that a "lock + add key in one constructor" design
hides: **(a)** if adding the key throws, the destructor never runs (the object never finished constructing), so
the mutex stays locked; **(b)** the key must be removed only on *failure*, so the guard needs a
commit/dismiss step (the same idea as `unique_ptr::release()`).

**Prerequisites:** [`PREREQUISITES.md`](PREREQUISITES.md): references, `const` member functions, `this`, the copy
constructor and operator overloading, which the Rule of 3 exercise (`07`) needs.

**Carry-forward:**
* **"Is the thing my handle points to still alive?"** A raw pointer, reference or iterator can't answer that (§1.4).
  `std::weak_ptr::lock()` can. → Smart pointers.
* **Waiting for a held key without deadlocking:** the waiter must give the mutex back while it sleeps
  (`std::condition_variable::wait`, with `wait_for` as a timeout so a crashed holder can't hang it). → Concurrency.
* **Re-entrant acquire:** if the same owner may acquire twice, release has to count (like `std::recursive_mutex`),
  or the second acquire should fail loudly. Seen in §3 `[2]`. The fixed design (a lock table plus a write guard,
  with a per-file writer count) is a concurrency problem, not an RAII one. → Concurrency.
* **Lease expiry:** a lock held across two requests leaks if the client dies in between. Fix: an expiring lease
  (renewed while working) or a per-session owner. → Concurrency.
* **Owners with custom cleanup:** `std::unique_ptr<T[]>` as the array member (the Q2 follow-up in `[9]`), and a custom
  deleter for C handles like `DIR*` (`closedir`) or an fd, so helpers like `open_fds` are RAII too. → Smart pointers.
* **Moves:** `Buffer`, `TempFile` and `Session` have no move operations, so they can't be returned from a factory or
  stored in a growing `vector` (snippet `[8]`-1's dead end). Write `Buffer`'s move constructor and move assignment, and
  see why `vector` only uses a move constructor marked `noexcept`. → Move semantics.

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

### 1.5 What RAII really means: no resource is ever without an owner

**My first take was destructor-only:** "RAII = put the cleanup in a destructor." It missed the other half. A
destructor runs only for a finished object (§1.2, `03`), so if a constructor acquires raw resources and then fails
partway, those resources belong to an object that never existed, and **they leak**. The name says it: Resource
Acquisition **Is** Initialization. Acquiring a resource and creating the object that owns it are the same event.

**The exact rule:** *every resource gets an owner (an object whose destructor releases it) the moment it is
acquired.* My next guess, "acquire in a member's constructor, never in the body", is the usual way to get there,
but it isn't the rule itself. Three cases:

| Code | Safe? | Why |
| --- | --- | --- |
| `lock_guard(mutex& m) : m_(m) { m.lock(); }` | yes | acquiring in the body is fine when it is the **only** thing the class does: if `lock()` throws, nothing was acquired; if it succeeds, the constructor finishes and the destructor is guaranteed |
| `Log(path) { f_.reset(fopen(path, "w")); work(); }`, where `f_` is a `unique_ptr<FILE, …>` member | yes | `f_` is a finished member (empty) before the body runs; once `reset` hands it the `FILE*`, a throw from `work()` still destroys `f_`, which closes the file |
| `Session() { m.lock(); f = fopen(...); connect(); }` | **no** | if `connect()` throws, the locked mutex and the open file are owned by `Session`, which never finished, so nobody releases them (trap (a)) |

**The design that follows:**
1. **A class that manages a raw resource manages exactly one.** It acquires in its constructor and releases in its
   destructor (`lock_guard`, `unique_ptr`, a file wrapper, my key guard).
2. **Every other class is built from those as members**, in the right declaration order, and declares **no
   destructor, copy or move** of its own: the **Rule of Zero**. The generated ones are correct by construction:
   * destruction runs in reverse declaration order on every path, including a half-built object;
   * copy/move follow the members: one non-copyable member (`lock_guard`, `unique_ptr`) makes the outer class
     non-copyable, and the compiler enforces it. My old file-lock guard needed me to remember that, and I didn't (`02`).
   The outer class isn't really "a bigger RAII object" with cleanup code of its own. It's an ordinary class
   whose cleanup is entirely its members'.
3. **Write your own single-resource owner only when the standard has none.** Usually it does:

| Resource | Owner |
| --- | --- |
| heap memory | `std::unique_ptr`, `std::vector`, `std::string` |
| a mutex | `std::lock_guard`, `std::unique_lock`, `std::scoped_lock` |
| a file | `std::fstream`, or `std::unique_ptr<FILE, …>` with `fclose` as the deleter |
| a C handle (socket fd, OS handle) | `std::unique_ptr` with a custom deleter, or a small wrapper class |
| a registry key that must roll back unless committed | none: my own guard, because it needs `commit()` |

**Declaration order = dependency order: the compiler writes the C `goto` ladder for me.** In C the cleanup
labels go in **reverse** order of acquisition, for two reasons: each failure path undoes only what was actually
acquired, and something acquired later may depend on something acquired earlier. With members declared
`lock_` → `file_` → `sock_`, C++ generates exactly that ladder:

| Situation | What runs | C equivalent |
| --- | --- | --- |
| `sock_`'s constructor throws | `~file_`, then `~lock_` (`sock_` never existed) | `goto close_file;` |
| `file_`'s constructor throws | `~lock_` only | `goto unlock;` |
| normal end of life | `~Session` body (all members alive), then `sock_`, `file_`, `lock_` | falling through every label |

Note these are the **members' own destructors**, called directly; `~Session()` never runs when its constructor
failed. Why reverse is the *correct* order:
* **The lock protects the others.** If the mutex guards a shared file, `file_`'s destructor flushes (a write)
  and must run while the lock is still held. Declare `lock_` last instead and it is destroyed first: the
  mutex unlocks, *then* the file flushes. An unprotected write, a data race, and no warning.
* **Later members can refer to earlier ones.** A `BufferedWriter writer_{sock_};` that flushes in its
  destructor must be declared **after** `sock_`. Declared before, it binds to a socket that isn't built yet
  (UB), and at the end flushes into one that's already destroyed (a dangling reference).

**Rule:** if B uses A, or A protects B, declare A before B. The order is chosen once, in the declarations,
and the compiler applies it on every path: success, early return, or a throw halfway through a constructor.

### 1.6 Copying an owner: the five special members and the Rule of 3 / 5 / 0

**The five special members** (a normal constructor is *not* one of them):

| # | Member | Signature | Runs when |
| --- | --- | --- | --- |
| 1 | destructor | `~T()` | the object dies |
| 2 | copy constructor | `T(const T&)` | `T b = a;` (a **new** object made from an existing one) |
| 3 | copy assignment | `T& operator=(const T&)` | `b = a;` (an **existing** object overwritten) |
| 4 | move constructor | `T(T&&)` | `T b = std::move(a);` |
| 5 | move assignment | `T& operator=(T&&)` | `b = std::move(a);` |

* **Rule of 3** (C++98): if you write #1, you almost certainly need to decide #2 and #3.
* **Rule of 5** (C++11): the same, with the two moves added.
* **Rule of 0:** declare **none** of the five. Ordinary constructors, with initialiser lists and bodies, are
  fine: `LockAndKey` in `05` has a constructor and none of the five. It works because every member already
  manages its own resource (§1.5).

**Why a generated copy breaks an owner.** The compiler generates the copy operations unasked whenever you don't
declare them, and they copy **member by member**. For an owner that duplicates the **handle** (a pointer, a key
string, a file descriptor), not the **resource**. Result: two objects that each believe they own one resource,
and both release it. A destructor is the clue that a class owns something, which is exactly why the Rule of 3
ties #1 to #2 and #3.

| Resource | What the second release does |
| --- | --- |
| heap memory | a **double free** (the Trie, `NeetCode/09-Tries/README.md` `[1]`, and the LRU Cache re-solve) |
| a registry key | erases a key that someone committed or now holds (`02`, and the trace in §3 `[5]`) |
| a file descriptor | closes an fd number that another `open` may already have reused |

**Three things a copy can mean; pick one on purpose:**
1. **Meaningless → `= delete`** the copy constructor and copy assignment. Right for guards (`lock_guard`,
   `unique_ptr`): a guard's whole job is "I am *the* one responsible."
2. **Duplicate the resource → a deep copy.** `std::string` and `std::vector` allocate a second buffer, so each
   copy owns its own.
3. **Hand ownership over → a move.** The source gives its resource up and is left owning nothing (Smart
   pointers / Move semantics, next topics).

A class whose members are all non-copyable (`lock_guard`) is non-copyable automatically, with no code: the
Rule of Zero passing the decision upwards.

## 2. Quick Reference

*(Rules and a cheat sheet, filled in as I learn.)*

* Destructor runs ⇔ the constructor finished. Already-built members are destroyed even when the constructor throws.
* Members: constructed in **declaration** order, destroyed in reverse. Declare the resource acquired first, first.
* A `noexcept` function that throws → `std::terminate`. It is a promise, not a guard.
* One resource per RAII member; don't call `lock()` raw in a constructor that can still throw. Use `std::lock_guard`.
* **Every resource has an owner the moment it's acquired.** A class managing a raw resource manages exactly one;
  every other class composes those as members and writes no destructor / copy / move (Rule of Zero).
* Declare members in dependency order: if B uses A (or A protects B), A comes first, so B is destroyed first.
* The five: destructor, copy ctor, copy `=`, move ctor, move `=`. Rule of 3/5: write #1 → decide the rest. Rule of 0:
  declare none (constructors are fine). An owner's copy: `= delete`, a deep copy, or a move — never the default.
* A guard undoes only what **it** did: keep `insert(k).second`, roll back only if inserted and not committed.
* Never wait while holding the mutex the holder needs to release.
* **A user-declared destructor** still leaves an implicit **copy constructor** (deprecated, but generated) and
  suppresses the implicit **move** constructor, so `std::move(guard)` silently **copies**. `-Wall -Wextra` print
  nothing; only `-Wdeprecated-copy-dtor` warns.
* A **reference member** implicitly deletes copy *assignment*, not copy *construction*.
* On a `std::shared_mutex`: readers take `std::shared_lock`. `std::unique_lock` is exclusive, so readers block readers.
* Destructors are implicitly `noexcept`: never let an exception out. Swallow inside (`catch (...)`), free memory outside
  the `try`, and offer `close()` / `flush()` for callers who need the error.
* An RAII guard needs a **name**: `std::lock_guard<std::mutex>{m};` is a temporary that unlocks at the `;`.
* **Exception-safety guarantees:** *no-throw* (never throws: swaps of built-ins, destructors), *strong* (on a throw the
  object is unchanged: copy-and-swap), *basic* (no leak, object valid, contents unspecified: `std::vector`'s copy `=`).
  Before reasoning about "it fails halfway", check that anything on that path can throw at all.
* Copy-and-swap: copy into a local (may throw, touches nothing), `swap` members (no-throw), the local's destructor
  frees the old state. A clean ASan run doesn't prove there's no leak (`[8]`-2).

### My answer in 2–3 sentences

*(Interview answers to the questions at the top. I attempt each one first; where the sessions already showed it, the
answer is written from there. Each note says what came from my attempt and what was corrected.)*

**Q: What happens, and in what order, when an object is constructed and destroyed? What if a constructor throws?**
*(Said nearly cold on Dec 4, after `03`; one correction folded in: see the note below.)*

> Construction goes in three steps: base classes, then members **in declaration order** (the initialiser-list
> order is ignored, `-Wreorder` warns), then the constructor body. The object counts as built only when the
> body **finishes**. If anything throws on the way, everything that already finished is destroyed in reverse,
> and nothing that didn't finish gets a destructor: not the member that threw, not the object itself.
> Destruction of a finished object mirrors it: the destructor body first (every member still alive), then
> members bottom to top, then bases.

The whole rule in one picture (verified; `ctor`/`dtor` print the member's name, `c` can be told to throw):

```cpp
struct S {
    M a, b, c;                                   // this line sets the order: a, b, c
    S(bool cThrows) : c("c", cThrows), b("b"), a("a") { puts("S body"); }   // list order is ignored
    ~S() { puts("~S body"); }
};
```

| `S s(false);` then it goes out of scope | `S s(true);` (`c`'s constructor throws) |
| --- | --- |
| `ctor a` → `ctor b` → `ctor c` | `ctor a` → `ctor b` → `ctor c` (throws inside) |
| `S body` (members are all built by now) | *(body never runs)* |
| `~S body` (members still alive here) | *(no `~S`: `S` never finished)* |
| `dtor c` → `dtor b` → `dtor a` | *(no `dtor c`: `c` never finished)* `dtor b` → `dtor a` |

**The correction:** I first said "construction is over before the constructor body executes." That's true of
the **members** only. The **object** is built only once the body completes: in `03` Part 2 the body threw
after all three members were built, and `~Session2` still never ran.

**Two consequences worth saying in an interview:**
* A member left out of the initialiser list is still constructed in its declaration slot, by its default
  constructor. The list picks *which constructor* a member gets, never *when* it runs.
* Cleanup that must survive a failed constructor belongs in a **member's** destructor (a `lock_guard`, a
  `unique_ptr`), never in the enclosing class's destructor, which won't run (§1.2).

**Q: Can a destructor throw? What happens if it does, and how do you report a cleanup error instead?**
*(Said cold on Dec 5, in stage 4, after snippet `[8]`-3 and a follow-up; two fixes folded in: see below.)*

> A destructor is implicitly `noexcept`, so an exception that escapes it calls `std::terminate` on the spot: no
> `catch` anywhere can see it. So the destructor does its cleanup and swallows any error (`catch (...)` inside it). If
> the caller needs to react to that error, expose the same work as a public method (`flush()`, `close()`) that can
> throw normally, call it before the object dies, and leave the destructor as the silent fallback.

**The fixes to what I first said:**
* "A destructor *cannot* throw" isn't quite it: you can mark one `noexcept(false)`, and then a throw is catchable.
  Don't: a destructor that throws **while the stack is already unwinding from another exception** is an unconditional
  `terminate`.
* I left out the fallback. The public method doesn't replace the destructor's cleanup: if nobody called `close()`,
  the destructor still frees and closes, best-effort. `std::fstream` works this way. Freeing memory goes outside the
  `try`, so it happens even when the logging fails.

**Q: How do you write a copy assignment that leaves the object unchanged if it throws (the strong guarantee)?**
*(Said cold on Dec 5, after `07` and the follow-ups in `[9]`; two small fixes folded in: see below.)*

> Build the copy with the copy constructor into a local object first, instead of overwriting my own contents in
> place. If the copy constructor throws, `*this` was never touched; if it succeeds, I swap my members with the local's,
> and swapping pointers and sizes can't throw. My old contents now sit in the local, whose destructor frees them when
> it goes out of scope at the `return`, so nothing leaks either (and `a = a` is safe without a check).

**The fixes to what I first said:**
* I said "if the class has a good **constructor**": the old contents are freed by the local's **destructor**. A class whose
  members are all RAII owners gets a correct one for free.
* Name the guarantee in the first sentence: *strong* means the operation either fully succeeds or leaves the object
  exactly as it was. The recipe is "do everything that can fail first, commit with operations that can't".

**Q: What is RAII, and why does cleanup still happen on an early `return` or an exception?**
*(Said cold on Dec 5; one fix folded in: see below.)*

> RAII (Resource Acquisition Is Initialization) means a resource is acquired in an object's constructor and released
> in its destructor, so the resource's lifetime is the object's lifetime. A fully constructed local object is
> destroyed whenever its scope ends, by a normal exit, an early `return`, or stack unwinding from an exception, so its
> destructor runs and frees the resource on every path.

**The fix to what I first said:** "its scope is tied to where it lives" had it backwards: the object's **lifetime** is
tied to its scope (for a local) or to its owner (for a member, which dies with the enclosing object). It's the
compiler's guaranteed destructor call at scope exit, including during unwinding, that does the work.

**Q: Which special members does the compiler generate on its own, and when does it stop?**
*(Dec 5: my attempt named only three of the six, and only `= delete` as the way to stop one; then I was out of ideas,
so this was taught and written for me.)*

> It can generate six: the default constructor, the destructor, the copy constructor and copy assignment, and the
> move constructor and move assignment, each only if I declared nothing that suppresses it. Declaring any constructor
> removes the default constructor; declaring a destructor or a copy operation removes both moves while the shallow
> copies are still generated (deprecated); declaring a move operation makes both copies deleted. So a class that
> only writes a destructor gets the worst mix for an owner: no moves, shallow copies.

Measured (Dec 5): `A(int)` only → `A a;` fails (*no matching function for call to 'A::A()'*); a user destructor →
`B b2 = std::move(b1);` printed `B: copy ctor` (only `-Wdeprecated-copy-dtor` warns); a user move constructor →
`C c2 = c1;` fails (*use of deleted function 'C::C(const C&)'*). Snippet `[8]`-1 is the middle row in the wild.

**Q: Rule of 3 / 5 / 0: what does each say, and why does owning a raw resource force it?**
*(Dec 5: my attempt had the Rule of 0 right, the Rule of 3 triggered only by the destructor, and the Rule of 5 without
its reason; completed for me.)*

> Rule of 3: if a class needs to write any one of the destructor, copy constructor or copy assignment, it needs all
> three, because the need means it owns something and the generated copies would only copy the handle (two owners,
> a double free). Rule of 5: also write the two moves, because a user-declared destructor removes the implicit moves
> and every "move" silently becomes that deep copy (or fails if copies are deleted). Rule of 0: everywhere else,
> write none of the five: hold resources in RAII members (`std::vector`, `std::string`, `std::unique_ptr`) and the
> generated members do the right thing.

**Q: What goes wrong when a raw-pointer owner is copied, and how does `= delete` or a smart-pointer member fix it?**
*(Said cold on Dec 5; three fixes folded in: see below.)*

> The generated copy copies the pointer, not what it points to, so two objects own one resource. When either one is
> destroyed it frees the resource, leaving the other dangling, and its destructor later frees it again: a double free.
> `= delete` on the copy constructor and copy assignment makes every copy a compile error. A `std::unique_ptr` member
> already has its copies deleted, so the enclosing class's generated copies are deleted too, while its moves still
> work, with no special members written at all. The third option is a real deep copy, written by hand (`07`).

**The fixes to what I first said:**
* "Another object has a copy of the same **resources**": it has a copy of the same **pointer**. That's the whole bug:
  the resource isn't copied, the handle is.
* "The default **constructors** of the new class respect the same": it's the enclosing class's generated **copy**
  operations that become deleted, because a member can't be copied. Its generated **moves** still work, since
  `unique_ptr` can move. (A `std::shared_ptr` member is different: copies are allowed and *share* the resource, with
  a reference count deciding who frees it: → Smart pointers.)
* I gave two fixes; there are three, and I've used each: `= delete` (`05`), a deep copy (`07`), an owning member with
  the Rule of 0 (snippet `[8]`-1's fix).

**Q: What does RAII cost compared with a manual `free` / `delete`?**
*(Dec 5, from `[10]`: I predicted "some overhead, but worth it", fewer instructions for `lock_guard` and an extra `get()`;
the leak-on-throw part was right, the rest was measured.)*

> Nothing on the path that actually runs: at `-O2`, `lock_guard` compiles to the same `lock`/`unlock` calls as
> hand-written code, and `unique_ptr::get()` is free. The only extra machine code is a landing pad that frees the
> resource if an exception passes through, kept in a cold section; correct manual code would need the same cleanup
> as a hand-written `try`/`catch` in every function.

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

### [2] Audit: my old file-lock guard from a gRPC file service (`02_scoped_file_lock_audit.cpp`)

**The code** (the file is a fresh re-creation of the design and its bugs, not the original project code; names
below are the re-creation's): the guard `ReleaseOnExit` stores a `HolderTable&` and the resource name; it
acquires **nothing**, and its destructor calls `table.drop(res)`. Acquiring is a separate `claim(res, client)`
made earlier. `claim` returns `true` if the resource is free, **or if the same client already holds it**;
`holder`, `claim` and `drop` each lock a `std::shared_mutex` for one table operation.

**My prediction:** it "gets deadlocked waiting for a lock to be released."

**What actually happened** (first on the original classes, then confirmed on the re-creation; ASan/UBSan, two scenarios):
* **Nothing in these classes can deadlock.** Each method takes and drops the mutex inside one call; nothing holds
  it while waiting. Any waiting lives in the caller's loop, which is where a hang would have to come from.
* **Bug 1: re-entrant acquire, unconditional release → two writers.** Client A acquires `f.txt` twice (both
  `claim`s return `true`, since the holder matches) and holds two guards. The inner guard dies and removes the
  entry while the outer one is still alive. Then client B's `claim` returns `1` and the holder becomes `'B'`
  while A is still writing. The "same value → true" rule was probably meant to make retried requests idempotent,
  which is a good idea, but the release has to match it: a per-holder count, or a three-way acquire result
  (*new* / *already mine* / *someone else's*) where only the *new* guard ever removes.
* **Bug 2: `std::move(guard)` silently copies.** The user-declared destructor suppresses the implicit move
  constructor, but the implicit copy constructor is still generated. `ReleaseOnExit b = std::move(a);` compiled,
  made a copy, and **both** guards called `drop`. Harmless in the test (the second `drop` hit an empty
  slot), but if another client acquired the key between the two destructors, the second `drop` would delete
  *their* lock. `-Wall -Wextra`: **0 warnings**; only `-Wdeprecated-copy-dtor` reports it. Copy *assignment* was
  already deleted, but only because of the reference member. This is the Rule of 3/5, and the same bug as the
  Trie (`NeetCode/09-Tries/README.md` `[1]`) and the LRU Cache re-solve.
* **Bug 3 (performance): the read path takes an exclusive lock.** A `std::unique_lock` / `lock_guard` on
  a `shared_mutex` is exclusive, so every reader blocks every other reader and the `shared_mutex` costs more than
  a plain mutex for no gain. Readers take `std::shared_lock`.
* **Lifetime:** `table` is a reference, so the guard must not outlive the table (§1.4). Fine if the map belongs to a
  server object that outlives every request handler.
* **What it got right:** with nothing acquired in the constructor, trap (a) can't happen, and the destructor does run
  on every exit, including exceptions. That's the original goal: a request that fails halfway can't leave a file
  locked, **as long as the handler actually unwinds**. A crashed or killed process runs no destructors, so a
  lock held for it needs a timeout or a lease expiry.

**Correction (Dec 4, after re-reading my design notes):** acquiring outside the constructor was **forced by the
protocol**, not an oversight. A client calls a lock RPC first, then a separate write RPC; the guard lives in the
write handler and releases on every exit. No C++ object is alive between the two RPCs, so the table entry is
the lock's only owner in between, and the write handler's guard **adopts** it (the `std::adopt_lock` idea:
"already held; I take over releasing it"). That's a valid pattern, and the write handler did check the holder
first. The bugs above still stand: adopting needs (1) the holder check and the registration done in one
critical section, and (2) the release to wait for the **last** in-flight write of that file, because one
client can have two writes going at once. And a client that crashes between the two RPCs leaks the lock
forever, since nothing ties the entry's lifetime to anything that ends (a lease with an expiry, or a
per-connection session object that releases its locks in its destructor, would).

**Lesson:** the guard was **half of RAII**. With acquisition outside the constructor, it can't know whether it owns
the key, so it releases unconditionally. **Acquire in the constructor, or the guard can't know what it owns. And
copying an owner is a bug until you decide what a copy means.**

### [3] What gets cleaned up when a constructor throws (`03_ctor_throws.cpp`)

**What was tested:** a `Sample` type that prints in its constructor and destructor, and a `SampleThrow` type
whose constructor prints, then throws. `Session` holds `Sample lock; Sample file; SampleThrow socket;` and has a
printing destructor. `Session2` holds three plain `Sample`s and throws from its own constructor **body**. Both
constructors' initialiser lists were written deliberately out of order (`file, socket, lock`).

**My prediction:** all 18 lines right, including both orders and the lines that *don't* appear.

| Case | Output | Why |
| --- | --- | --- |
| member `socket` throws | `ctor lock`, `ctor file`, `ctor socket`, then `dtor file`, `dtor lock`, then the `catch` | the two finished members unwind in reverse; `Session`'s body never runs |
| | **no** `~Session` | `Session` never finished constructing |
| | **no** `Destroyed SampleThrow` | `socket`'s own constructor didn't finish either: the same rule, one level down |
| constructor body throws | all three `ctor`s, the body's print, then `dtor socket`, `dtor file`, `dtor lock`, then the `catch` | every member was finished before the body ran, so all three unwind |
| | **no** `~Session2` | the body is part of the constructor, so `Session2` still never finished |

**Initialiser-list order:** writing the list as `file, socket, lock` changed nothing; construction followed the
declaration order `lock, file, socket`. GCC said so: `-Wall` (via `-Wreorder`) printed `'Session::socket' will
be initialized after 'Sample Session::file'` for every out-of-order list, 18 warning lines in all. That warning
exists because the list *looks* like it controls the order and doesn't. (A real bug shape: a member initialised
from another member that is declared later reads it before it is built.)

**Small notes from the run:**
* `std::runtime_error` is declared in `<stdexcept>`. It compiled here only because `<iostream>` pulled it in
  through libstdc++'s own includes; include what you use.
* The `catch` prints to `std::cerr` and everything else to `std::cout`, and the order held because `std::endl`
  flushes `cout` each line. Redirect `cout` to a file with `'\n'` instead and the two streams can come out
  interleaved differently.

**Lesson:** **a destructor runs for exactly the objects whose constructor finished, at every level.** Finished
members of an unfinished object are destroyed in reverse declaration order; the unfinished object (and the
member that threw) get nothing. So cleanup is only safe in a *member's* destructor, never in the destructor of
the class whose constructor can fail.

### [4] Construction and destruction order: locals, a nested scope, members, an array (`04_destruction_order.cpp`)

**What was tested:** in `main`, a local `a`; a nested `{ }` block holding `b`; a `Session2` whose three members
are initialised in a scrambled list; then `Sample c[3] = {{"localC1"}, {"localC2"}, {"localC3"}};`.

**My prediction vs the output:** all right except the array's three destructor lines, which came out reversed.

| | Predicted | Actual |
| --- | --- | --- |
| nested block | `b` built and destroyed before "Main after localB" | ✔ (a local dies at the `}` of its own block, not at the end of the function) |
| `Session2` | members in declaration order; on exit its body first, then `socket`, `file`, `lock` | ✔ |
| the array at exit | `localC1`, `localC2`, `localC3` | **`localC3`, `localC2`, `localC1`** |
| everything else at exit | `Session2`, then `a` last | ✔ |
| `-Wall` | warns about the initialiser-list order | ✔ (`-Wreorder`, 3 warnings) |

**Why I got the array wrong:** I wrote "objects are destroyed in LIFO order" as my assumption, then didn't apply it
to the array. I pictured it like freeing a linked list: start at node 0, walk to the tail. But that order is
**forced by the pointers**: in a singly linked list you can only reach node 1 through node 0, so you save `next`,
free the current node and move on. It's a constraint of the data structure, not a rule of the language.

An array has no such constraint, and the language applies the same rule as everywhere else: **elements are
constructed in index order (0, 1, 2) and destroyed in reverse (2, 1, 0)**. Each element is just another object
built after the one before it. It's the same reason as for members: a later element may refer to an earlier
one, and if element 2's constructor throws, elements 1 and 0 are unwound in reverse, exactly like a half-built
class.

**Containers are different (measured):** `std::vector`'s destruction order is **not specified** by the standard.
libstdc++ (GCC) destroys its elements **front to back**: a `vector` of 3 printed `dtor 0`, `dtor 1`, `dtor 2`.
So never write code whose correctness depends on the order a container destroys its elements in; if order
matters, clear it yourself (e.g. `pop_back` in a loop).

**Lesson:** **one rule covers locals, members, base classes and built-in arrays: destroyed in the reverse order
they finished construction.** Locals die at the end of their own block. A linked list's head-first teardown is a
consequence of its pointers, and a container's order is whatever the library chose.

### [5] Fixing both anchor traps: a lock member + a key guard with `commit()` (`05_lock_and_key_fixed.cpp`)

**What was built:** the anchor demo with `LockAndKey` rebuilt from two members: a `std::lock_guard<std::mutex>`
declared **first**, then my own `KeyGuard` (inserts the key in its constructor; a `commitFlag`; `commit()`;
the destructor erases unless committed). `LockAndKey` itself has **no destructor**, and `register_raii` calls
`commit()` as its last line before `return 0`. An extra case: insert `"e"` by hand, then `register_raii("e", 3)`
(fails at step 3).

**First run, my predictions vs the output:** all right except the last line, and that line was the bug.

| Case | Output | Verdict |
| --- | --- | --- |
| fail at step 2 | free, keys=0 | ✔ rolled back |
| success | free, **keys=1** | ✔ trap (b) fixed: the commit kept it |
| `add_key("")` throws | **free**, keys=1 | ✔ trap (a) fixed: `KeyGuard` never finished (no erase), the finished `lock_guard` unlocked |
| `"e"` pre-inserted, then a failed register | predicted keys=2, **got keys=1** | ✘ the guard erased a key it never added |

**Bug 1: a failure removed a key the call didn't add.** My model was "failures always remove the key". The full
rule is **"a failure removes the key only if *this call* added it."** `"e"` was already in the set, so this
call's `insert` added nothing, but the guard rolled back anyway. In the gRPC version, that's one client's failed
request deleting another client's lock. Fix: `add_key` returns `insert(k).second` (`true` only if the key was
really added), `KeyGuard` stores it, and the destructor erases only if `isInserted && !commitFlag`. After the
fix: keys=2, every other line unchanged, ASan/UBSan clean.

**How the destructor tells success from failure (my question):** it doesn't need to know *which* `return` ran.
`commit()` sits only on the success exit; every `return -1/-2/-3` and every exception skips it. So all failures
look the same to the destructor, by design. A new `if (!step(4)) return -4;` added later is covered with no
extra code. That's the `goto` ladder gone.

**Bug 2: `KeyGuard` was copyable.** `KeyGuard b = a;` compiled. Inside `LockAndKey` I was protected by accident
(a `lock_guard` member makes the class non-copyable), but on its own the guard silently breaks. Measured on the
pre-fix guard:

| Step | `a` | `b` | `"x"` in the set |
| --- | --- | --- | --- |
| `KeyGuard a("x")` | inserted, not committed | | yes |
| `KeyGuard b = a` | inserted, not committed | **inserted, not committed** (member-by-member copy) | yes, still one |
| `a.commit()` | committed | not committed | yes |
| `b` dies | committed | rolls back → `erase("x")` | **no: keys=0** |

The success path committed and the key was erased anyway, with no crash and nothing from ASan. Fix:
`= delete` on the copy constructor and the copy assignment (§1.6).

**Lesson:** a guard must **own exactly what it acquired** (check `insert`'s `bool`), **keep it only until
commit**, and **never be duplicated**. Three bugs, one idea: ownership is a fact the code has to track, not
an assumption.

*(Process note: the first run's `ACTUAL:` block was overwritten by the fixed run. From now on keep both,
e.g. `ACTUAL after fix:` below the first.)*

### [6] Can I tell that an iterator dangles? (`06_stale_iterator.cpp`)

**What was tested:** a `std::set<int>` of 1..6. Save `find(3)`, insert two more keys, `assert` the saved iterator
still reads `3`, then `erase(3)` by value ("someone else" erases it) and `erase(savedIterator)`. Built three
ways.

**Extra I added:** the `assert` after two inserts passed, which confirms §1.4: a set's nodes don't move when other
keys are inserted, so the saved iterator stays valid until *its own* node is erased.

**My predictions vs the output:**

| Build | My prediction | Actual |
| --- | --- | --- |
| no flags | "nothing: I'm erasing something already given up" | **segfault**, exit 139 |
| `-fsanitize=address` | a double free | **`SEGV on unknown address 0x000000000000`** (a null read), in `std::_Rb_tree_rebalance_for_erase` inside `libstdc++.so.6` |
| `-D_GLIBCXX_DEBUG` | no idea | `Error: attempt to copy-construct an iterator from a singular iterator`, abort (exit 134) |

**Why "nothing" was wrong:** `erase(it)` doesn't check anything. It trusts the iterator, goes to the node it
points at, and rewires the tree's parent/child pointers around it to rebalance. That node has already been
freed, so the rebalance reads freed memory. That's undefined behaviour: here it segfaulted, but it could just as
well have "worked" and silently corrupted the tree.

**Why ASan didn't say `heap-use-after-free`:** this one surprised me, and it's the main lesson. ASan only checks
memory accesses in code **compiled with `-fsanitize=address`**. The crashing read is in
`_Rb_tree_rebalance_for_erase`, which lives in the precompiled `libstdc++.so`, not in my file or the headers, so
it isn't instrumented: ASan couldn't see the use-after-free, only the crash that followed when a pointer read
out of the freed node came back as 0. (With `std::set<std::string>` in §1.4, destroying the string touched the
node from inlined header code, which *is* instrumented, so ASan named the bug `heap-use-after-free`.) Same bug,
two different reports, depending on which code touches the freed memory.

**Why debug mode caught it:** `-D_GLIBCXX_DEBUG` swaps in containers whose iterators register with their
container. Erasing the key by value marks every iterator to that node as **singular** (invalid), and the next
use of one aborts with a message naming the bug exactly. It costs speed and changes the containers' layout, so
it's a testing build only.

**Lesson:** a dangling iterator **can't be detected in a normal build**. Without flags you get a crash or
silence; ASan helps only when instrumented code makes the bad access; `-D_GLIBCXX_DEBUG` is the tool that
actually names iterator invalidation. So the fix is design, not detection: decide who owns the key and
make sure the iterator can't outlive it (§1.4).

### [7] Stage 3: a Rule-of-3 `Buffer` with a real deep copy (`07_buffer_rule_of_3.cpp`)

**The task:** a class that owns a heap `char` array, with a deep-copy constructor and a copy assignment that handles
any sizes, survives `a = a`, and leaves its target **unchanged** if the allocation throws (the strong guarantee). A
`fail_next_alloc` flag in my own `alloc()` helper forces that failure. Cases: (a) copy-construct, then change the
copy; (b) assign 5 ← 3; (c) `a = a`; (d) assign with a forced allocation failure.

**A detour first.** The exercise needed class mechanics I hadn't met yet (references, `const` member functions,
`this`, the copy constructor, operator overloading), so I read those learncpp lessons and drilled lvalues and
lifetimes. Notes and drill: `PREREQUISITES.md`. I didn't write the PREDICTION block before coding; the first
attempt's crashes played that role.

**First attempt, under ASan (my test harness was the assistant's):**

| Case | Result | Cause |
| --- | --- | --- |
| a | **SEGV** in the copy constructor | it never allocated: it wrote through an uninitialised `head_` |
| b | **heap-buffer-overflow** printing `c` | `operator=` replaced the array but not `size_` (still 5 for 3 bytes) |
| c | correct | an `if (this == &buf)` check |
| d | **heap-use-after-free** printing `d` | delete-first, then `alloc` threw: `head_` kept the freed address |

Also wrong: `alloc` called `new` and *then* checked the flag (16 bytes leaked per forced failure), tested `new`'s
result for `nullptr` (a plain `new` never returns null; it throws `std::bad_alloc` itself), and threw a
`runtime_error` a `catch (std::bad_alloc&)` wouldn't catch. And the `const operator[]` returned `char&`: legal,
because `const` is shallow (the pointer becomes `char* const`, the chars stay writable), but it lets callers write
into a const `Buffer`.

**Why delete-first can't work, traced (`d = a`, `d` = `"zzzz"`, allocation fails):** `delete[] head_` frees
`"zzzz"`; `alloc` throws, so `head_ = ...` never runs; `d` is left pointing at freed memory, neither its old self nor
a copy of `a`, and its destructor later frees the same address again. **The rule: do everything that can fail first,
and change the object only after all of it has succeeded.** In order: allocate into a *local*, copy into it, then
delete the old array and switch the pointer and size. A throw in the first two steps leaves `d` untouched, and
`a = a` copies from the old array while it's still alive, so the `this ==` check isn't needed.

**"But where is RAII in that?"** (my question). It isn't: the local `char*` between "allocate" and "switch" has no
owner, so anything throwing in between would leak it. It's safe for `char` only because copying a byte can't throw.
The RAII form lets a **local `Buffer`** own the new array from the moment it exists: **copy-and-swap.**

| Step | `this` | `bufCopy` (local) |
| --- | --- | --- |
| `Buffer bufCopy(buf);` | old array | its own new copy of `buf` |
| `std::swap` the `head_`s, then the `size_`s | the new copy | **the old array** |
| `return *this;` | done | its destructor frees the old array |

If the copy constructor throws, `bufCopy` never existed ([3]: no destructor), and `this` was never touched. Two
things I had to clear up: you swap the **members**, not the objects (`this` is an rvalue pointer and can't be
assigned; an object never changes its address), and `bufCopy.head_` is reachable because **`private` is per class,
not per object**: any `Buffer` member function can touch any `Buffer`'s privates.

**Second attempt:** three bugs. `std::bad_alloc("...")` doesn't compile (it has only a no-argument constructor). I
kept the old `delete[] this->head_` *and* added the swap, so `bufCopy` left holding the already-freed array and
its destructor freed it again: ASan *attempting double-free* in cases b and c. And no `return *this;`
(`-Wreturn-type`; falling off the end of a value-returning function is UB).

**Final version:** 0 warnings with `-Wall -Wextra`, clean under ASan/UBSan. Output: `aaa`/`baa`, `aaa`/`caa`,
`aaa`, then `std::bad_alloc` and `zzzz`: `d` unchanged. `operator=` contains no `delete[]` at all; cleanup is the
local's destructor. Leftovers: `<new>` and `<utility>` are still included only transitively through `<iostream>`.

**Lessons:**
* **The copy constructor starts from raw memory; copy assignment starts from a live object.** Only assignment has an
  old array to deal with, and that's where self-assignment and the failure case come from.
* **The strong guarantee is about order:** acquire and copy first, destroy the old state last.
* **Copy-and-swap is that order made RAII:** the copy constructor does the acquiring, a no-throw swap does the commit,
  and the destructor does the cleanup on every path. It reuses the copy constructor instead of repeating its loop.
* **This much ceremony belongs only in a class that owns one raw resource** (§1.5). Classes built from such owners
  write none of it (Rule of Zero), and in practice `std::vector<char>` already is this `Buffer`.

### [8] Stage 4: spot the bug, four planted snippets

Four short programs, each with one bug typical of the topic, answered cold: name the bug, say what happens at runtime,
give the fix. Each was built with `-Wall -Wextra` and ASan/UBSan and run. **Score: 1 right, 1 right bug for the wrong
reason, 2 missed** (snippet 1 left blank, then reasoned out with a hint).

**Snippet 1: a pointer owner in a `vector`.** `Handle` holds `int* data_`, `new`s it in the constructor and `delete`s it
in the destructor, nothing else. `main` does `v.push_back(Handle(1)); v.push_back(Handle(2));` and prints both.
* **My answer:** blank. With a hint I got the mechanism: `push_back` builds its own element from the temporary (and
  `emplace_back` builds it in place).
* **Actual:** ASan *attempting double-free*. **The bug is the class, not `push_back`: it breaks the Rule of 3.** The
  user-declared destructor suppresses the implicit move (§1.6), so the vector copies the temporary with the generated
  **shallow** copy constructor; both point at one `int`; the temporary's destructor frees it at the `;`. The second
  `push_back` grows the vector and shallow-copies `v[0]` again.
* **Measured:** `emplace_back` alone still crashes (*heap-use-after-free* in `get()`: the growth copies). With
  `reserve(2)` first it prints `1 2` cleanly. **Not fixed, hidden**: the next copy of a `Handle` brings it back.
* **Fix:** Rule of Zero (hold an `int`, or a `std::unique_ptr<int>`, which the vector can move), or a deep copy as in
  `07`. `= delete` turns it into a compile error, but with no move constructor the vector can't grow at all (→ Move
  semantics).
* **Interview answer:** "It breaks the Rule of 3: the destructor suppresses the implicit move, so `push_back` uses the
  shallow copy constructor, and the temporary's destructor frees what the element points to: a double free."

**Snippet 2: two raw members, the second one throws.** `Session() : log_(new int[64]), sock_(openSocket()) {}`, where
`openSocket()` throws; the destructor frees both.
* **My answer (right):** `log_` leaks, because `Session` never finished, so `~Session` never runs ([3], §1.2). Moving the
  allocation after the throwing call isn't a real fix: once `sock_` also owns something, no order is safe. **One RAII
  owner per resource** (`std::vector<int>` for the log, a socket class), and `Session` becomes Rule of Zero.
* **Measured surprise:** ASan reported **nothing** on one run. LeakSanitizer counts memory as leaked only if no pointer
  to it survives anywhere, and `log_`'s value was still sitting in `s`'s dead stack bytes. In a loop of 3 it reported
  *512 bytes leaked in 2 allocations* (all but the last). **A clean ASan run doesn't prove there's no leak.**

**Snippet 3: a throwing destructor.** `~Logger() { flush(); }`, where `flush()` throws; `main` wraps `Logger log;` in
`try`/`catch` and prints `after` at the end.
* **My answer:** the throw escapes because by the time the destructor runs, the try block is over, so its `catch` can't
  see it; maybe an outer `try` would help.
* **Actual:** `terminate called after throwing an instance of 'std::runtime_error'`, exit 134; `caught` and `after`
  never print. **Destructors are implicitly `noexcept`** (C++11), and a throw leaving a `noexcept` function calls
  `std::terminate` on the spot: there's nothing to catch, so an outer `try` doesn't help either.
* **Why my scope reasoning was wrong:** `log` is destroyed *as control leaves* the try block, still inside it. With
  `~Logger() noexcept(false)` the same program prints `working`, `caught: disk full`, `after` (measured). Even then
  it's a bug: a destructor that throws **during unwinding from another exception** is an unconditional `terminate`.
* **Fix:** a destructor never lets an exception out. Catch inside it and log or drop the error; give callers an
  explicit `flush()` / `close()` to call first when they care, where throwing is safe (`std::fstream` works this way).

**Snippet 4: a guard with no name.** `std::lock_guard<std::mutex>{m};  // hold the lock for the rest of main`, then a
second thread `try_lock`s `m`.
* **My answer:** the guard holds `m` until `main` ends, so the other thread can't get it (and a thread that didn't lock a
  mutex mustn't unlock it).
* **Actual:** `other thread got the lock: 1`, 0 warnings. **No name means a temporary**: it locks and is destroyed at the
  `;`, so nothing after that line is protected. The comment claims the opposite, which is why this survives review.
* **Fix:** name it: `std::lock_guard<std::mutex> lk{m};` or `std::lock_guard lk(m);`. The parenthesised nameless form
  `std::lock_guard<std::mutex>(m);` at least fails to compile: it declares a new variable named `m`, and `lock_guard` has
  no default constructor.
* (The other thread unlocks only after its own `try_lock` succeeded, so it owns the lock then: that part was fine.)

**Lessons:**
* A raw-pointer owner that writes only a destructor is a double free waiting for its first copy, and containers copy
  (or move) behind your back.
* Sanitizers miss things: an uninstrumented library (`[6]`), a leaked pointer still visible in dead stack memory (here).
* Destructors are `noexcept`: cleanup errors are swallowed or reported by an explicit call, never thrown.
* An RAII guard works only if it has a name; a nameless one releases at the `;`.

### [9] Stage 4: interviewer follow-ups on my `Buffer`

One question at a time on `07`'s final `Buffer`, each building on the last answer, until a gap appeared.

**Q1. "Convince me your copy-and-swap `operator=` is exception-safe: which lines can throw, and what state is `*this`
in?"** Right: the swaps can't throw; if `Buffer bufCopy(buf)` throws at `alloc`, it unwinds and neither `a` nor `b` has
changed. Said "the swaps can't throw" without the reason: they swap a pointer and a `size_t`, which is copying bits.
**Wrong word:** I said that if the copy constructor's body threw after `alloc` succeeded, there'd be a *dangling*
pointer. It's a **leak**: `bufCopy` never finished, so `~Buffer` never runs and nobody points at the array any more.
Dangling = a pointer to freed memory still in use; leaked = memory never freed and unreachable. (For `char` it can't
happen: copying a byte can't throw.)

**Q2. "Now the elements are `std::string`s, and copying element 3 throws. What leaks, and fix it without
`try`/`catch`."** Skipped *what leaks*: the whole array **and** every string already assigned (each owns its own heap
buffer), because `delete[]` never runs. **Fix right:** move the array into its own RAII member with a destructor and
deleted copies. It's a finished member when the constructor body runs, so it's destroyed when the body throws ([3]).
Also right: `Buffer` then writes no destructor. The detail: it still writes copy construction and copy assignment,
since a non-copyable member makes the generated ones deleted ("Rule of 3 minus the destructor"). The ready-made
member is `std::unique_ptr<std::string[]>` (→ Smart pointers); swapping two of them can't throw, so copy-and-swap still
works.

**Q3. "Ops wants `~Buffer` to log `freed N bytes`, and the log write throws on a full disk."** (1) Right: straight to
`terminate`, via the implicit `noexcept`. (2) Right: `try`/`catch` inside the destructor, error swallowed or printed to
`std::cerr`. Refinements: `catch (...)`, so nothing escapes; `delete[]` outside the `try`, since freeing is the real job
and the log is best-effort. (`std::cerr` won't throw: iostreams set a failure flag by default.) **(3) The gap:** asked how
a *caller* could find out about the error, I answered with which stream to print to. A stream informs a human, not the
code. The answer is an explicit `close()` / `flush()` the caller can call first, where the error reaches it normally,
with the destructor as the silent fallback (`std::fstream`'s design, and the fix from `[8]`-3 that hadn't stuck). Then
said the cold answer, now in §2.

**Q4. "Your teammate says: when sizes match, copy into the existing array instead of allocating."**
* *Faster?* Right, but not because "the OS hands out a heap segment": `new` usually serves from the allocator's own free
  lists. The saving is an allocate plus a free per assignment, and reusing a cache-hot array instead of a cold one.
* *Strong guarantee for `char`?* I described a half-copied mix if it "fails midway". **Nothing in that loop can throw**
  (byte copies, no allocation), so the shortcut keeps the strong guarantee and is simply better for `char`. Check
  whether anything can throw before reasoning about a failure halfway.
* *For `std::string`?* Right that it can end up mixed (a string assignment may allocate and throw partway). But that's
  not "corruption": every string is still valid, nothing leaks, the destructor works. That level is the **basic
  guarantee**. And "even faster for strings" was muddled: the shortcut saves only the one array allocation; each string
  assignment may still allocate.

**The three guarantees** (new vocabulary):

| Guarantee | If an exception is thrown… | Seen here |
| --- | --- | --- |
| **No-throw** | it never throws | swapping pointers, destructors |
| **Strong** | the object is unchanged, as if the call never happened | copy-and-swap; the shortcut for `char` |
| **Basic** | no leak, object still valid, contents unspecified | the shortcut for `std::string` |

`std::vector`'s copy assignment reuses existing storage like the teammate's shortcut and promises only the **basic**
guarantee: the standard chose speed. Need strong? Copy into a local and `swap` it in yourself.

**Gaps found:** leaked vs dangling (the word); the caller-facing error path for cleanup (now a §2 answer); the names of
the guarantees; checking whether anything can throw before reasoning about a mid-way failure.

### [10] What does RAII cost? Manual vs RAII, in machine code (`10_raii_cost.cpp`)

**What was tested:** two pairs of functions, compiled at `-O2` and disassembled (`objdump -dr`): `lock()`/`unlock()` vs a
`std::lock_guard`, and `new`/`delete` vs `std::make_unique`, each around a call to `use(int*)`. `use` is declared but
not defined, so the compiler must assume it can throw and can't optimise the allocation away. (First build failed: the
RAII lock function was also named `manual_lock`, a redefinition.)

**My predictions vs the output:**

| | My prediction | Actual |
| --- | --- | --- |
| overall | "additional overhead compared to a normal free, but worth it" | **none on the normal path**, except one saved register in the heap case |
| `raii_lock` | fewer instructions than `manual_lock` ("removal of free/delete") | **identical**, instruction for instruction: `pthread_mutex_lock`, error check, `++x`, `pthread_mutex_unlock` |
| `raii_heap` | an extra `get()` whenever the pointer is used | `get()` costs **nothing** (the pointer is already in a register). Same calls in the same order as manual; plus `push`/`pop %r12` |
| `use()` throws | manual leaks; `unique_ptr`'s destructor frees it | **right**, and that's where the only extra code is |

**Why the lock versions are identical:** `lock_guard`'s constructor and destructor are tiny `inline` functions that
call `m.lock()` and `m.unlock()`. At `-O2` they're inlined into exactly the two calls I wrote by hand. RAII doesn't
remove the unlock, it writes it for me. (Both versions also contain a branch to throw `std::system_error` if
`pthread_mutex_lock` fails: that's `std::mutex::lock()`, not RAII.)

**What the extra heap code is:** a **landing pad**, 3 instructions at the end of `raii_heap` plus 5 in a separate
`raii_heap(int) [clone .cold]` function placed in `.text.unlikely`. It runs only when `use()` throws: it calls
`operator delete(p, 4)` and then `_Unwind_Resume` (keep unwinding to the caller). The `push`/`pop %r12` on the normal
path just keeps a register free for it. `manual_heap` has no landing pad at all, which is exactly its bug: if `use()`
throws, the `int` leaks.

**Lesson:** RAII costs **nothing on the path that runs**. The only extra machine code is the cleanup for the exception
path, which the manual version needed too and didn't have; it's kept out of the hot code (`.cold`), so it doesn't
even take up instruction cache until an exception happens. So "overhead, but worth it" is the wrong trade-off: the
honest comparison is RAII vs *correct* manual code, and correct manual code would need the same cleanup (a
`try`/`catch` that deletes and rethrows), written by hand, in every function.

---

## 4. Capstone

**Chosen (Dec 5): build from scratch.** Full statement, test cases and predict questions: `11_capstone_tempfile_session.cpp`.

* **`TempFile`** owns a temporary file (an fd from `mkstemp` **and** the file on disk): created in the constructor,
  closed and unlinked in the destructor, which never throws; an explicit `close()` that throws is how a caller learns
  of cleanup errors; safe to call twice; not copyable.
* **`Session`** holds a `lock_guard`, a `TempFile` and the `Buffer` from `07`, in that order, and declares **none** of
  the five special members (Rule of Zero).
* **Checked by:** the open-fd count from `/proc/self/fd`, whether the file still exists, and whether another thread can
  take the lock, after a normal run, a failing `Buffer`, a failing `TempFile`, and an explicit `close()`. Plus: a copy
  of `Session` must not compile, with no `= delete` written anywhere. Clean under ASan/UBSan, 0 warnings.

**Review outcome (Dec 6): passed.** Done unassisted except for API questions (`std::string::data()` is writable
since C++17, so the path member owns `mkstemp`'s buffer with no raw `new`; `std::string_view(ptr, len)` borrows
`Buffer`'s bytes with no copy; the `<dirent.h>` calls). Clean under ASan/UBSan, 0 warnings. All cases measured: open fds
4 → 4 after every case, no `raii_*` file left in `/tmp`, the lock free after every scope and every failure, the file gone
after the first of three `close()` calls. `Session copy = s;` fails with *"Session::Session(const Session&) is
implicitly deleted"*, pointing at `lock_guard`'s deleted copy: one non-copyable member is enough, no `= delete` written.

* **Bugs on the way:** `open_fds` hung: a `continue` jumped past the `readdir` at the bottom of a `while` (so it never
  advanced) and the `strcmp` test was inverted (`strcmp` returns 0 on a match), so every entry took the `continue`.
  Fixed by advancing in a `for` header, where `continue` can't skip it. Case c aborted: the test counted entries
  *inside* the nonexistent directory, outside the `try`, so the helper's own exception was uncaught → `terminate`.
  Both errors said only *No such file or directory*; a path in the message would have shown which one threw.
* **First review, two real items (fixed):** (1) the members were declared lock, `Buffer`, `TempFile`, so in case b
  `Buffer` threw before any `TempFile` existed and the case tested nothing about cleanup after a partial failure;
  reordered to lock, `TempFile`, `Buffer`, and case b now builds the file, fails, and still leaves nothing behind.
  (2) `close()` threw before setting the fd to `-1`, so the destructor would `close` the same number again; on Linux
  the fd is released even when `close` fails, so a retry can close another thread's newly opened file. Now the member
  is cleared first, then the result checked.
* **Left as polish:** `std::string_view::data()` passed to C APIs (`access`, `opendir`) isn't guaranteed to end in
  `'\0'` (take `const std::string&`); `Buffer::data() const` returns a writable `char*` (shallow const again); a
  `try`/`catch` in `~TempFile` around C calls that can't throw; `errno` read after `closedir`; a few includes only
  pulled in transitively. `write()` correctly loops on partial writes.
* **What it shows:** one owner per resource (the path string, the fd, the array, the lock), a Rule-of-Zero class built
  from them that is non-copyable without saying so, cleanup proven by counting rather than by trusting prints, and a
  silent destructor with a `close()` that reports errors.
