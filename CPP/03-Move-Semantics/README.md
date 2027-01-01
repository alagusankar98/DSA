# Move semantics: rvalue references, `std::move`, copy vs move

> **Topic 3 of the Modern C++ track** (`roadmap.md` §4). Notes grow as I learn. Experiments are the `.cpp`
> files in this folder, each with an entry in §3.
>
> **Build any experiment with:** `g++ -std=c++20 -Wall -Wextra -Werror -g -fsanitize=address,undefined file.cpp && ./a.out`

**Questions I should be able to answer cold, with the answers** *(filled in at the close, from what I built)*:
* What does copying an owner cost (a deep copy, a count update), and when is that cost pure waste? What problem does
  moving solve that copying can't?
  A deep copy allocates and copies every byte; a counted handle does a `++` now and a `--` later on a separate block
  (atomic for `std::shared_ptr` once there are threads). It's pure waste when the source dies right after: 8 pushes of
  1 MiB chunks made 15 deep copies, 15 MiB copied to store 8 (`[1]`), and 4 pushes of my `ConfigPtr` made 14 count
  updates that all cancelled out (`[5]` 5). Moving hands the resource over instead, and it's the only way to hand over
  something that must never be copied, like a file owner (`[1]` Act 2, `[3]`).
* What is an rvalue, and what does `T&&` bind to? Why is a named `T&&` parameter itself an lvalue?
  An rvalue is a value about to die with nobody able to name it again: a temporary (`Buffer(…)`, a function's
  returned value) or something marked with `std::move`. `T&&` binds only to those, so an overload taking `T&&` knows
  it may take the contents. But inside the function the parameter has a name and can be used on the next line, so it
  is an lvalue again: `records_.push_back(r)` with `Record&& r` **copied** (capstone bug 2, `[2]`'s corrections).
  Passing it on needs `std::move(r)`.
* What does `std::move` actually do? (It moves nothing.) Why does `std::move` on a `const` object silently copy?
  It's a cast: it marks an object as "you may take from this", and a constructor does the moving, if one exists. On a
  class with only a copy it copies (`[1]`: still 15 copies). On a `const` object it gives `const T&&`, which a move
  constructor can't take (moving changes the source), so `const T&` wins: 1 copy, 0 moves, no warning even with
  `-Wall -Wextra` (`[5]` 2). Never write `std::move` on something that can't be moved from: it only misleads.
* What does a move constructor do, and what state must the moved-from object be left in? What can I still do with it?
  It takes the source's resources (pointers, handles) and resets the source so its destructor frees nothing: null
  pointer, fd -1, **and** size 0, because the members must still agree with each other (a stale `size_` with a null
  pointer crashed `print()`, `[2]`). Left undone it's two owners: use-after-free, then a double free. A moved-from
  object is valid: it can be destroyed, assigned a new value and used again (`[2]` b, `[4]` d). For library types the
  promise is only "valid but unspecified".
* Why does `std::vector` only use a move constructor marked `noexcept` when it grows, and what happens without it?
  `push_back` promises that if growth fails, the vector is unchanged. Copying the old elements leaves them intact if
  one copy throws; moving empties them as it goes, and moving them back could throw too. So the vector moves only if
  the move constructor is declared `noexcept`; otherwise it quietly copies: 7 deep copies left after I added a move
  without it, 0 with it (`[2]`). It reads only the declaration. A move-only type is moved anyway, since there's no copy
  to fall back to. And `noexcept` must be true: on a `push_back` that allocates it turned `bad_alloc` into
  `std::terminate` (`[4]` review).
* Rule of 5 / Rule of 0 again: when does the compiler generate the moves for me, and what quietly stops it
  (a user-declared destructor or copy)? How do I tell that a "move" was really a copy?
  The compiler writes the moves only if I declare none of the destructor, the copy constructor, the copy assignment
  and the moves. Declaring a destructor, even `= default`, makes the moves **not declared**, so rvalues fall back to
  the copy silently (a debug `~Config()` added a second string allocation, `[5]` 1; capstone bug 1). Declaring a move
  deletes the copies, and the move assignment still has to be declared on its own (`[5]` 1b). Rule of 0: let members
  that own things (`unique_ptr`, `vector`, `string`) do it, but a generated move **copies** plain members, so a size
  next to a pointer goes stale (`[4]` Q3). I tell a "move" was a copy by counting: copy counters, allocation traces.
* What does returning a local by value cost (RVO / NRVO, guaranteed elision in C++17), and why does
  `return std::move(local);` make it worse?
  Nothing, usually: `return c;` measured 0 copies and 0 moves, because NRVO builds the local directly in the caller's
  variable (C++17 guarantees it for a returned temporary, and `T d = T();` builds `d` in place). `std::move(c)` isn't
  the *name* of a local, so NRVO can't apply: 1 move (`[5]` 3; capstone: 1 Batch move per call). Without NRVO, a
  returned local is moved automatically anyway, so `std::move` never helps there. GCC's `-Wall` says so:
  `-Wpessimizing-move`. A usable move or copy must still exist, which is why `return log;` failed for `LogFile` (`[1]`).
* Move-only types (`unique_ptr`, a file owner): how do I hand one over, return one from a factory, and store them in a
  `vector`? How should a function that *keeps* its argument take it (a sink parameter)?
  Hand one over with `std::move(x)` (a temporary needs nothing); return it by name from a factory; `push_back` it into
  a vector, which moves it. Copying must stay a compile error (`[3]`: 8 logs stored, 0 copies possible). A sink
  either takes `T&&` plus a `const T&` overload that copies (saves one move), or one by-value `T` that it moves from
  (one function; the copy happens before the body, so `push_back(list[0])` is safe automatically): `[4]`'s table. The
  caller who is done writes `std::move`; a caller who keeps the object gets a copy, as it should (`[5]` 2b).
* Is a move always cheap? (A `std::array` member, a short string that fits in the object itself.)
  No: a move copies `sizeof(T)` bytes and takes only what sits behind a pointer. A `Packet` with a 4 KiB `std::array`
  is 4128 bytes, and moving 20 000 took ~15 ms vs ~2 ms for 4 KiB strings; with a `vector` payload it's 56 bytes and
  ~2 ms (`[5]` 4). The array's chars stay in the source, because moving a `char` is copying it. A capstone `Record`
  is 296 bytes, of which its `Payload` is 32. Short strings kept inside the `std::string` copy the same way.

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
* `std::enable_shared_from_this` and deleting through a base pointer → Object model; the atomic reference count →
  Concurrency (from 02, not this topic).
* **Forwarding references and `std::forward`** (`template<class T> void f(T&& x)`, where `T&&` binds to lvalues too)
  → Templates. Not covered here: no templates yet.
* **`emplace_back`** (build the element in place from constructor arguments) → Templates, since it forwards them.

**Sources:** learncpp.com (main text) · cppreference (exact rules) · CppCon "Back to Basics" talks (tired blocks) · an LLM as quizmaster, with every claim checked by an experiment.

---

## 1. Core Fundamentals

### 1.1 The pain: copies nobody needed, and owners that can't be handed over

An owner that copies deep (RAII's `Buffer`) pays a full allocation and copy every time a container takes it or grows,
even when the source dies a moment later: a vector storing 8 MiB of chunks copied 15 MiB (`[1]`). An owner that must
never be copied (a file, a `unique_ptr`) is worse off: with its copy deleted, a factory can't return it and a vector
can't store it, so it doesn't compile at all (`[1]` Act 2). Both want the same thing: *hand the resource over, leave
the old object empty*.

### 1.2 `T&&` and `std::move`: saying "this may be taken from"

An rvalue is an object about to die that nobody can name again: a temporary, a returned value. `T&&` binds only to
those, so a `T&&` overload knows it may take the contents. `std::move(x)` is only a cast that lets a named `x` bind to
`T&&`: it moves nothing. A class with only a copy constructor copies anyway (`[1]` Q2); a `const` object gives
`const T&&` and copies too (`[5]` 2). Inside a function a `T&&` parameter has a name, so it's an lvalue again: passing
it on needs `std::move` once more (capstone bug 2).

### 1.3 The move constructor and move assignment: take, then reset

Take the pointers, then reset the source (null, -1, size 0) so its destructor does nothing and its members still agree
(`[2]`: a stale size crashed `print()`). Assignment first frees what the target owned (`[2]` Q2), and checks for
self-assignment. For an owner of a C handle, the same two steps make a move-only type (`[3]`). Cost: a few words
copied, no allocation: moving a whole `ChunkList` was 0 element copies and 0 element moves (`[4]` d).

### 1.4 `noexcept`: the promise containers check

`vector` growth copies unless the move constructor is declared `noexcept`, because a move that throws halfway would
leave it half-moved (`[2]`: 7 copies → 0). It's a promise checked only by its declaration, so it must be true: a
`noexcept` `push_back` that allocates turned `bad_alloc` into `std::terminate` (`[4]`). Moves get it; anything that
allocates doesn't.

### 1.5 Who writes the moves: Rule of 0 and what switches it off

The compiler writes both moves (member by member, `noexcept` when every member's is) only when I declare no destructor,
copy or move. A declared destructor, even `= default`, makes the moves not declared, and rvalues silently copy
(`[5]` 1, capstone bug 1). A generated move takes what members own (`unique_ptr` nulls its source) but *copies* plain
members, so a size next to a pointer goes stale (`[4]` Q3). So: Rule of 0 when members own themselves; otherwise all
five, written as a set.

### 1.6 Returning and taking: NRVO and sink parameters

`return local;` costs nothing (NRVO builds it in the caller) or, failing that, a move; `return std::move(local);` blocks
NRVO and always costs a move (`[5]` 3). A function that keeps its argument takes `T&&` + `const T&` (the copy made
before anything can invalidate the source, `[4]` c), or one by-value `T` at one extra move (`[4]`'s table).

### 1.7 What a move costs

About `sizeof(T)`: only data behind a pointer is taken; data stored inside the object is copied. A 4 KiB `std::array`
member made a `Packet` move ~8× slower than a vector-backed one (`[5]` 4). A counted handle's move skips the count
update entirely (`[5]` 5), which matters most when the count is atomic.

## 2. Quick Reference

| Situation | Write |
| --------- | ----- |
| class owns a raw resource | all five special members; moves `noexcept`, taking with `std::exchange(other.x, reset)` |
| members own themselves (`unique_ptr`, `vector`, `string`) and nothing must be reset | none of the five (Rule of 0) |
| need a destructor for logging or debugging | then declare all five, `= default` where not customised |
| named object I'm done with, passed to a sink | `std::move(x)`, and don't use `x` again except to assign or destroy it |
| temporary, or `return local;` | nothing: no `std::move` |
| `const` object, or something I keep using | nothing: a copy is what happens and what's wrong to hide |
| a function that keeps its argument | `T&&` + `const T&` overloads, or one by-value `T` it moves from |
| `noexcept` | on moves, `swap`, destructors; never on anything that allocates |

* **How to check a "move" really moved:** a copy counter, an allocation trace, or `-Wall` (`-Wpessimizing-move`). No
  compiler warning catches `std::move` on a `const` or a destructor that suppressed the moves (`[5]`).
* **What a move leaves:** my classes, empty and reusable; library types, "valid but unspecified".
* A generated move copies `int`s, sizes and raw pointers: they are not reset (`[4]` Q3).

### My answer in 2–3 sentences

* **Why move semantics?** Copying an owner whose source is about to die wastes an allocation and a full copy (or a count
  update), and some owners must never be copied at all. A move hands the resource over and leaves the source empty, at
  the cost of a few words. *(From `[1]`: I found the waste; the fix came in `[2]`.)*
* **What does `std::move` do?** Nothing at run time: it's a cast that lets the object bind to `T&&`, and the move
  constructor does the work if there is one. On a `const` object or a class without a move, it copies. *(`[2]`, `[5]` 2:
  my reason was right, the fix for a caller who keeps the object was corrected.)*
* **Why `noexcept` on a move constructor?** `vector` promises a failed `push_back` changes nothing; a move that could
  throw halfway through growth would break that, so the vector copies unless the move is declared `noexcept`. *(`[2]`:
  worked out from three hints, then stated myself.)*
* **When does the compiler write the moves?** Only when I declare no destructor, copy or move; a declared destructor,
  even `= default`, makes them not declared, and rvalues silently copy. *(`[5]` 1, capstone Q1: I predicted "no
  difference" for `= default`; wrong.)*
* **What does `return std::move(local)` cost?** One move more than `return local;`, which NRVO makes free. *(`[5]` 3,
  capstone Q2: corrected twice on "the compiler moves by default".)*
* **Is a move always cheap?** No: it copies `sizeof(T)`, so inline arrays and short strings are copied byte for byte.
  *(`[5]` 4: my answer once the array's layout clicked; capstone Q3 right.)*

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

### [3] `LogFile`: an owner that can be handed over but never copied (`03_logfile_handover.cpp`)

**The pain.** `[1]` Act 2: copying a `LogFile` must stay impossible (two owners would close one file twice), but then a
factory can't return one and a vector can't store one. The task: handing over works, copying doesn't compile, the file
is closed exactly once on every path, with as few of the five special members written by hand as possible.

**What I built.** A class owning a POSIX fd (`::open` / `::write` / `::close`): copies deleted, a `noexcept` move
constructor and move assignment that take the fd and leave -1 behind, and a destructor that closes anything but -1.
`line()` skips a moved-from log and loops until `::write` has written everything.

| Q | My prediction | Actual | Verdict |
| - | ------------- | ------ | ------- |
| 1. the five special members | I wrote three (both moves, the destructor) and deleted the copies; an `int` can't go in a `unique_ptr`, so Rule of 0 would need a wrapper | matches my code | **right count**, wrong reason (below) |
| 2. when the old file closes on rotation | in the move assignment, just before the steal | `closeFile()` there; 1 file open after the rotate | **right** |
| 3. does the vector move or copy on growth? | moves: the copy is deleted, and the move is `noexcept` | 8 open, then 0 | **right**; the deleted copy alone decides it (`[2]`) |

**The bugs, in the order they showed up.** None was about moves; all came from writing the resource handling myself.
1. **No `return *this;`** in the move assignment: a warning, then UBSan stopped the run ("execution reached the end of a
   value-returning function"). Falling off the end of a function that returns a value is undefined behaviour.
2. **`::open(path, O_RDWR)` doesn't create a file.** They didn't exist, so every open returned -1 and every count was 0.
   Creating needs `O_WRONLY | O_CREAT | O_TRUNC`. Without `O_TRUNC`, reopening a longer file would overwrite only its
   start and keep the old tail.
3. **No check for -1 in the constructor**, so part e didn't throw, and a log that silently drops everything hid bug 2.
   Throwing from the constructor is safe: no object exists, so no destructor runs, and nothing was opened to leak.
4. **No newline**, so the file held `headerlast line`.
5. **`O_CREAT` without the permissions argument.** `open` is declared `open(const char*, int, ...)`, so the compiler
   can't require a third argument, but with `O_CREAT` it reads one anyway: garbage. The files got `020`, `0120`,
   `01120`… `c_old.txt` got `01120` (no read for the owner), so the harness's read-back failed with `EACCES`. Writing
   had worked, because permissions are checked only when a file is opened, and my fd was handed out by the call that
   created it. Permissions are 9 switches, `rwx` for owner, group and others, one octal digit each (r 4, w 2, x 1):
   `0644` is `rw-r--r--`. I used `0666`; the umask (`022`) removes write for group and others, giving the same result.

**Why the reason for Q1 was off.** POSIX didn't force the `int`: the task allowed `fopen`, whose `FILE*` fits
`unique_ptr<FILE, closer>` directly. With that one member, the compiler generates both moves (`noexcept`, since
`unique_ptr`'s are), deletes both copies, and closes the file: **none** of the five written by me. That needs no
declared destructor or copy, which would switch the moves off (`[1]`). My hand-written Rule of 5 is where bug 1 came
from. An fd class like mine is still the right tool when the API gives an `int` (a socket, say).

**The lesson.** A move-only type is how C++ says "exactly one owner, and it can change hands": the factory returns it,
the vector stores it, rotation closes the old one, and a copy doesn't compile. The less of that I write by hand, the
fewer places for a bug like 1 or 5 to hide.

### [4] Stage 3: `ChunkList`, a growable list of `Buffer`s, from scratch (`04_chunk_list.cpp`)

**The task.** `vector::push_back`, with me making the choices `[2]` left to the vector: how `push_back` takes a chunk
(the sink-parameter question), and how a whole list is handed over. The growth step (allocate, move across, free) was
given, as off-topic machinery; I wrote `push_back`, the moves, the destructor and `operator[]`. Requirements: (a) 8
dying chunks, 0 copies; (b) a chunk still in use, exactly 1 copy; (c) `list.push_back(list[0])` on a full list;
(d) moving a list costs 0 Buffer copies and 0 Buffer moves, and the source is empty and reusable.

**My design.** Two overloads, `push_back(Buffer&&)` and `push_back(const Buffer&)`; a raw `Buffer*` with size and
capacity; a `noexcept` move constructor and move assignment that take all three members and reset the source.

| Q | My prediction | Actual | Verdict |
| - | ------------- | ------ | ------- |
| 1. moves for 8 dying chunks; would the other parameter choice change it? | 0 copies, each moved in; by value would copy into the parameter first | 0 copies, **15 moves** (8 brought in + 7 during growth); by value: also 15 | **right** for my overloads, **wrong** about by value |
| 2. grow first, then read the argument | "that's what I do now" | part c: heap-use-after-free | **right**: predicted before running |
| 3. `unique_ptr` array + compiler-written moves: does d pass? | don't know; then: the pointer is nulled, not sure about the sizes | the sizes are **copied**: `a.size()` still 5, the next `push_back` writes to a null array (SEGV) | worked out with a hint |

**Part c: the bug I predicted.** `list[0]` returns a reference *into* `m_chunk`. On a full list, `grow()` moves every
chunk to a new array and frees the old one, and only then did `push_back(const Buffer& other)` copy `other`, reading the
freed array. ASan: "freed by `grow`", read by `Buffer(const Buffer&)`. Fix: copy `other` into a local **before**
growing, then move the local in. A `Buffer&&` argument can't have this problem: a temporary never lives in the list.

**Q1: by value is built straight from a temporary.** A parameter taken by value, given a temporary, is constructed
in place (no copy, no move). Measured per push, growth excluded:

| Argument | `&&` + `const&` overloads (mine) | one by-value `push_back` |
| -------- | -------------------------------- | ------------------------ |
| temporary `Buffer(…)` | 0 copies, 1 move | 0 copies, 1 move |
| `std::move(named)` | 0 copies, 1 move | 0 copies, **2 moves** |
| named, still in use | 1 copy, 1 move | 1 copy, 1 move |

By value costs one extra move, only for `std::move(named)` (16 bytes for a `Buffer`). In exchange it's one function,
and it's safe in part c automatically, because the copy happens before the body runs. The overloads save that move but
need two functions and the copy-first fix. Either is a good answer if the trade-off is stated.

**Q3: what a compiler-written move does with each member.** It moves member by member, and "move" means whatever the
member's type says. A `unique_ptr` has a move constructor that nulls its source. A `size_t`, an `int` or a raw pointer
has nothing to take, so moving it **copies** it, and the source keeps its value. Measured on a `unique_ptr` + `size_t`
struct: after `b = std::move(a)`, `a.p` is null and `a.size` is still 5. So Rule of 0 works only when every member
cleans up after its own move; a size that must agree with a pointer doesn't. The same kind of bug as the stale `size_`
in `[2]`, made by the compiler this time.

**The review.**
1. **`noexcept` on both `push_back`s was false.** They allocate (`grow()`, and the copy of a `Buffer`), so they can
   throw `bad_alloc`. Forced: `terminate called after throwing an instance of 'std::bad_alloc'`, with the caller's
   `catch` never reached. `noexcept` says "this can't throw"; here it turned a recoverable error into a crash. Kept on
   the moves, `size()` and `capacity()`, which genuinely can't throw.
2. **It hid a second bug.** I set `m_capacity` to the doubled value *before* `grow()`. With `noexcept` removed, a failed
   growth left capacity 2 on a 1-slot array, and the next push overflowed it (ASan: heap-buffer-overflow). Fix: do the
   step that can throw first, update the members after. (Exception safety is RAII's topic; it's here because item 1 made
   it reachable.)
3. The growth block was duplicated in both overloads, which is how the bug existed twice. Now the `const&` version
   copies and hands the copy to the `&&` version: one growth path, the same 1 copy + 1 move.
4. Style: `std::exchange` in the move constructor's initializer list.

After the fixes: all parts pass, and a forced failed growth is caught with the list unchanged (size 1, capacity 1) and
still usable.

**The lesson.** `noexcept` works both ways. True on a move, it lets containers move instead of copy (`[2]`). False on
anything that allocates, it turns a catchable error into `std::terminate`. And the sink parameter is a real design
choice: overloads save one move; by value is one function that copies before it can alias.

### [5] Stage 4 drill: spot the bug + follow-ups

One question at a time; every answer checked by a compiled run first.

**Carry-forward from 02, asked cold first: what does a surviving `weak_ptr` keep?** A `Config` with a long `std::string
name`, the last `shared_ptr` destroyed, one `weak_ptr` left. Measured with a traced `new`/`delete`:

| | `make_shared` | `shared_ptr(new)` |
| - | ------------- | ----------------- |
| last `shared_ptr` destroyed | `~Config()` runs; the string's text (28 bytes) freed | `~Config()` runs; text (28) and the `Config` (40) freed |
| only the `weak_ptr` left | `lock()` null; the combined block (56) still allocated | `lock()` null; the control block (24) still allocated |
| `weak_ptr` destroyed | 56 freed | 24 freed |

My answer: the control block stays until the weak count is 0; with `make_shared` the memory isn't freed until the
`weak_ptr` goes; with `new` only the control block stays. **Right** (the fourth time this came up, and the first right).
One wrong word: with `make_shared` the `Config` "stays alive". It doesn't: its destructor has run and its string is
freed; only the **bytes it used** stay allocated, because they share a block with the control block. *Destroyed, memory
not returned yet.*

| # | Snippet | My answer | Verdict and correction |
| - | ------- | --------- | ---------------------- |
| 1 | The traced `Config` above had a debug `~Config()`; `make_shared<Config>(Config{…})` showed a **second** 28-byte string allocation, gone when the destructor line was deleted | the destructor removes the generated move, so the temporary is copied | **right**; wrong word "deletes": the move is **not declared**. Measured: not declared → silently copies; `= delete` → compile error (`use of deleted function`), because a deleted function still wins overload resolution and then fails |
| 1b | follow-up: keep the debug destructor and get the move back | add `Config(Config&&) = default;` | **half**: fixes that line, breaks the rest. Measured: declaring a move deletes the implicit copies (`Config b = a;` error), and the move *assignment* is still not declared, so `c = std::move(a)` falls back to the deleted copy assignment. Fix: all five, `= default` where not customised (Rule of 5), or no destructor at all (Rule of 0). Side fact: any declared constructor also stops `Config{"a", 1}` (no longer an aggregate) |
| 2 | `void keep(const Chunk& c) { v.push_back(std::move(c)); }`: 1 copy, 0 moves, no warning even with `-Wall -Wextra` | `const Chunk&` can't become `Chunk&&`, so it falls back to the copy | **right** (`std::move` gives `const Chunk&&`; the move constructor needs a non-`const` source) |
| 2b | the fix, for (a) a caller that keeps `c`, (b) one that hands it over | (a) keep the signature, the move falls back to a copy; (b) add a `Chunk&&` overload | (b) **right**, plus the caller must write `keep(std::move(c))`. (a) **half**: leaving `std::move` in *is* the bug; the copy is correct there, so write a plain `push_back(c)`. Never `std::move` what can't be moved from: it only misleads. Or one by-value `keep(Chunk c)` for both (`[4]`'s trade-off) |
| 3 | `return std::move(c);` from a factory: 1 move | NRVO; "the compiler moves by default"; move makes it slow | **half**. `return c;` measured **0 copies, 0 moves**: NRVO builds `c` directly in the caller's variable, so nothing moves. `std::move(c)` isn't the *name* of a local, so NRVO can't apply. Without NRVO, `return c;` is moved automatically anyway, so `std::move` on a returned local never helps. GCC `-Wall`: `-Wpessimizing-move` |
| 4 | `Packet { std::array<char, 4096>; std::string }`: moving 20 000 took ~15 ms vs ~1.9 ms for 20 000 4 KiB strings. What's left in `p` after a move? | `payload` and `tag` both default values; the speed: not sure, then (after fixing the first part) the array copies 4 KiB, the string moves its pointer; a `vector` payload would be far cheaper | `tag` **right** (empty here; formally "valid but unspecified"). `payload` **wrong**: still `'P'`. The chars *are* the member, with no pointer to take, so moving an array copies every element (like `[4]`'s `size_t`). The speed: **right** once that clicked. Vector prediction measured: `sizeof(Packet)` 4128 → 56, ~15 ms → ~2.1 ms. Correction: a `vector` is 24 bytes and a `string` 32, not "one pointer" each. Reading `p.payload[0]` after moving the vector version crashed: the buffer really was taken |
| 5 | my 02 `ConfigPtr` (copies only) in a `vector`, 4 `push_back`s of a temporary: **14** count updates, every count ending where it started (1) | each push: copy (+1), temporary destroyed (−1); growth copies each old element too: 1 + 2 + 3 copies; 0 updates needed with a `noexcept` move constructor | **right**, measured 0 with one added. Missing: the move must **null both pointers** in the source, or the temporary's destructor does a `--` no `++` matched and frees the stored config |
| 5b | why a count update costs more than its `++` | pointer chasing: the count is a separate block | **right** for `ConfigPtr`. For `std::shared_ptr` the update is also **atomic** once there are threads (02 `[3]`'s `lock` instructions). My question's premise ("more than `Buffer`") was wrong: a wasted `Buffer` copy costs a MiB |

**Gaps found.** No concept missed outright; the misses were precision: "deletes" vs "not declared", "alive" vs "destroyed,
memory kept", NRVO meaning *no* move, an array's move being a copy, and saying what a move leaves in its source.

---

## 4. Capstone

**Debug: a log pipeline that copies what it should move** (`06_capstone_pipeline.cpp`). Cold and unassisted.

A producer builds `Batch`es of `Record`s (each with a 4 KiB `Payload` on the heap and a 256-byte inline header), pushes
them into a `Queue`, and a consumer pops them and sums a checksum. The program compiles, runs and prints the right
checksum, and it still copies payloads it should hand over, and leaves moved-from batches reporting contents they no
longer have. This topic's bugs are silent, so the capstone is judged by counters, not crashes.

**Done when:** (a) 0 `Payload` copies over the whole run; (b) every `Batch` the harness moved from reports size 0 and
bytes 0; (c) 0 warnings with `-Wall -Wextra`, sanitizer-clean; (d) the checksum is right. `Payload` and the harness are
given; everything between the PIPELINE markers is mine to change. Predictions first: a defaulted destructor, a
`return std::move`, and whether moving a `Record` is as cheap as moving its `Payload`.

**Outcome (Jan 2, 2027): passed, cold and unassisted.** `ALL PASS`, 0 warnings, sanitizer-clean, harness unchanged.
167 Payload copies → **0**; every moved-from batch empty.

**The eight planted bugs, all found and fixed:**

| # | Bug | Cold question | Symptom | My fix |
| - | --- | ------------- | ------- | ------ |
| 1 | `~Record() = default;` | 6 | a declared destructor, even defaulted, makes the moves not declared: every `Record` copied | removed it (Rule of 0) |
| 2 | `add(Record&& r) { records_.push_back(r); }` | 2 | a named `T&&` is an lvalue: copied | `std::move(r)` |
| 3 | `Batch(Batch&&)` without `noexcept` | 5 | `vector<Batch>` growth copied whole batches | `noexcept` |
| 4 | the move constructor copied `bytes_` | 4 | a moved-from batch reported bytes it no longer had | `std::exchange(other.bytes_, 0)` |
| 5 | `Batch& operator=(Batch&&) = default;` | 4, 6 | the generated move assignment copies `bytes_` too | hand-written, resetting `bytes_` |
| 6 | `push(const Batch& b) { …push_back(std::move(b)); }` | 3, 8 | `std::move` on `const`: copied, and the caller's batch was never emptied | `push(Batch&& b)` |
| 7 | `return std::move(b);` in `make_batch` | 7 | 1 extra Batch move per batch, `-Wpessimizing-move` | `return b;` |
| 8 | `Batch b = batches_.back();` in `pop` | 1, 3 | copied an element about to be popped: the one place `std::move` is needed | `std::move(batches_.back())` |

(Bugs 4 and 5 are the same missing reset, in the move constructor and the move assignment.)

**Predictions:**

| Q | My prediction | Actual | Verdict |
| - | ------------- | ------ | ------- |
| 1. is `~Record() = default;` different from no line? | no; if wrong, no moves generated and copies used | different: user-declared, so moves not declared: 72 Payload copies with only this bug left (measured) | **wrong**, the hedge named the right mechanism |
| 2. Batch moves from `return std::move(b);` vs `return b;` | one, on the vector member, which moves the `Record`s too | **1** vs **0** per call; Payload moves 12 in both: a `vector` move takes its buffer and touches no element | **half**: the count right, "moves the Records" wrong (the same as `[4]` d) |
| 3. is moving a `Record` as cheap as moving its `Payload`? | no: the array is stored inline | `sizeof(Record)` 296 vs `sizeof(Payload)` 32 | **right** |

**Review notes** (none affect correctness): `records_.clear()` before the move assignment is redundant, since a
`vector`'s move assignment frees its old elements anyway. Counting moves in the move assignment made the printed Batch
moves 26 instead of 20; that counter was informational.
