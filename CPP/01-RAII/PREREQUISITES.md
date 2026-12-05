# 01-RAII: Prerequisites (class mechanics)

The Rule of 3 exercise (`07_buffer_rule_of_3.cpp`) leans on several class mechanics that the RAII topic itself
doesn't teach. These notes cover them, in reading order, each tied to where it shows up in `07`. The topic's
main notes are in `README.md`.

**Questions I should be able to answer cold after this:**
* What's the difference between a reference and a pointer? Why can a `const T&` bind to a temporary when a `T&` can't?
* When does lifetime extension keep a temporary alive, and when doesn't it?
* When do I pass by value, and when by `const&`?
* What does `const` after a member function's parameter list change? What does it **not** protect?
* What is `this`, and when do I have to write it?
* When does the copy constructor run, and why must its parameter be a reference?
* What do `a = b` and `b[i]` turn into when the compiler sees a class type?
* Copy constructor vs copy assignment: which one runs for `Buffer b = a;` and which for `b = a;`? Why does only one of
  them have to free something?

## Reading order (learncpp)

| # | Lesson | Answer after reading |
|---|---|---|
| (optional) | [12.3 Lvalue references](https://www.learncpp.com/cpp-tutorial/lvalue-references/) | reference vs pointer |
| 1 | [12.4 Lvalue references to const](https://www.learncpp.com/cpp-tutorial/lvalue-references-to-const/) | what `const T&` can bind to |
| 2 | [12.6 Pass by const lvalue reference](https://www.learncpp.com/cpp-tutorial/pass-by-const-lvalue-reference/) | value vs `const&` |
| 3 | [14.4 Const class objects and const member functions](https://www.learncpp.com/cpp-tutorial/const-class-objects-and-const-member-functions/) | what a trailing `const` does |
| 4 | [15.1 The hidden "this" pointer and member function chaining](https://www.learncpp.com/cpp-tutorial/the-hidden-this-pointer-and-member-function-chaining/) | when to write `this` |
| 5 | [14.14 Introduction to the copy constructor](https://www.learncpp.com/cpp-tutorial/introduction-to-the-copy-constructor/) | when it runs, what the default does |
| (optional) | [21.1 Introduction to operator overloading](https://www.learncpp.com/cpp-tutorial/introduction-to-operator-overloading/) | what an operator call really is |
| 6 | [21.9 Overloading the subscript operator](https://www.learncpp.com/cpp-tutorial/overloading-the-subscript-operator/) | why it returns a reference; the const overload |
| 7 | [21.12 Overloading the assignment operator](https://www.learncpp.com/cpp-tutorial/overloading-the-assignment-operator/) | assignment vs copy construction; self-assignment |

---

## 1. References (12.3, 12.4)

A reference is **another name for an object that already exists**. No copy is made.

| | Pointer `T*` | Reference `T&` |
|---|---|---|
| Can be null | yes | no: it must be bound when it's declared |
| Can be pointed at something else later | yes | no: `r = x;` assigns *to the object*, it doesn't rebind |
| Syntax to use it | `*p`, `p->m` | just `r`, `r.m` |
| Under the hood | an address | usually also an address (the compiler passes a pointer) |

**`const T&`** is a read-only view: you can read the object through it, not change it.

**The binding rule that matters later:** a `T&` binds only to a named, changeable object (an *lvalue*). A
`const T&` binds to anything, including a temporary (`const int& r = 5;`), and keeps that temporary alive for as
long as the reference lives. That's why `const T&` is the usual parameter type: callers can pass anything.

*My notes:*

## 2. Pass by value vs pass by `const&` (12.6)

Passing by value calls the copy constructor. For `int`, `char`, `std::size_t` or a pointer, that's a register move,
so pass them by value. For a class type it can be expensive: copying a `Buffer` allocates and copies `n` bytes.

**Rule of thumb:** built-in types (and other cheap ones) by value; class types by `const&`.

**In `07`:** `Buffer(const Buffer& other)`, `operator=(const Buffer& other)` and `operator[](std::size_t i)`.

*My notes:*

## Drill: lvalues, references and lifetimes (interview-style, Dec 5)

Asked one question at a time with follow-ups; every answer below was compiled and run (GCC, `-Wall -Wextra`, ASan).

**Starting point (my own summary, corrected):** "an lvalue has an address and can be converted to an rvalue; an rvalue
is a temporary value." Mostly right, with two fixes:
* lvalue and rvalue describe **expressions**, not variables. `x` is an lvalue, `x + 1` is an rvalue, though both use
  `x`. Better rule: an lvalue *names* an object; an rvalue is a value nothing names. "Converted to an rvalue" just
  means the value is read (`y = x;`).
* `&` and `&&` do different jobs in an expression and in a type. `&x` takes an address; `int& r = x;` makes `r`
  another name for `x`. `&&x` doesn't compile (GCC reads it as a jump label); `int&&` is a type, the rvalue reference
  used by move semantics (later topic).

**Q1. lvalue or rvalue?** `x`, `x + 1`, `arr[0]`, `getValue()` (returns `int`), `getRef()` (returns `int&`), `42`.
* Right: `x` lvalue; `42` and `getValue()` rvalues.
* Missed: `arr[0]` (answered for `arr`): an **lvalue**, since it names an element (`arr[0] = 7` and `&arr[0]` work).
  `x + 1` skipped: an **rvalue** (`&(x + 1)` gives the same error as `&5`).
* **Wrong:** "`getRef()` returns an address, so it can be both." A reference isn't an address; the call *is* the int it
  refers to, so it's an **lvalue**, and `getRef() = 7;` sets that int. An expression is never both: a function
  returning `int` gives an rvalue, one returning `int&` an lvalue.

**Q1b. Which compile?** `getValue() = 7;` (no), `getRef() = 7;` (yes, `g` becomes 7), `int& r1 = getValue();`
(no), `const int& r2 = getValue();` (yes). All four verdicts right. But my reason for `r1` ("the compiler gives the
temporary an address and it lives as long as `r1`") describes **`r2`**: that's **lifetime extension**, and only a
`const&` gets it. A non-const `&` refuses to bind at all (*"cannot bind non-const lvalue reference of type 'int&' to
an rvalue of type 'int'"*), because writing into a temporary that's about to vanish is almost always a bug.

**Q1c.** After `const int& r2 = getValue();` set `g = 50`: `r2` prints **1**. After `const int& r3 = g;` set
`g = 60`: `r3` prints **60**. Both right. Both are `const int&`; they differ in what they're bound to (a temporary copy
vs `g` itself). `const` means read-only *through this name*, not frozen.

**Q2. Returning a reference.** `const int& makeA() { int local = 5; return local; }` and
`const int& makeB() { return 42; }`, each bound to a `const int&` in `main`.
* `makeA`: right, `ra` dangles. Measured: `-Wall` warns (*reference to local variable 'local' returned*), and it
  **segfaults at address 0** at `-O0`, `-O2` and under ASan: GCC deliberately returns null for a returned local's
  address, so the bug crashes instead of printing a stale value. (Other compilers may print garbage; it's UB either way.)
* **`makeB`: wrong.** I said the temporary is extended to `rb`'s lifetime. It isn't: the `42` lives inside `makeB` and
  dies at its return. Warning (*returning reference to temporary*) and a segfault, measured.
* Link to `06`: the same "handle outlives its object" bug, but here the compiler can see it and warns. Never ignore
  `-Wreturn-local-addr`.

**The rule:** lifetime extension applies only when a temporary binds **directly** to a reference in the same scope.

| The function returns | `const int& r = f();` |
|---|---|
| `int` (a value) | safe: the temporary is created in the caller and extended |
| a reference to a local or a temporary | dangling, whatever `r` is |

**Q3. Passing a `Buffer`.** `f1(Buffer)`, `f2(Buffer&)`, `f3(const Buffer&)`, each called with `a` and with
`Buffer(3, 'y')`. Traced with prints in every special member:

| | `f1(Buffer b)` | `f2(Buffer& b)` | `f3(const Buffer& b)` |
|---|---|---|---|
| `fN(a)` | copy **constructor** | no copy | no copy |
| `fN(Buffer(3, 'y'))` | **no copy**: built in place | compile error | no copy |

* **Wrong:** "`f1(a)` needs copy assignment, since it does `b = a`." The parameter is a *new* object, so this is
  initialisation (`Buffer b = a;`): the copy constructor runs, and the trace showed no assignment. With only the
  compiler's shallow copy, `b`'s destructor would free `a`'s array when `f1` returns.
* **Wrong:** "`f1(temp)` may not work." It compiles with no copy at all: since C++17, a temporary that initialises an
  object of the same type is built directly in its place (guaranteed copy elision).
* `f2(temp)`: right verdict, reason reversed. It's a **non-const** reference that can't bind to a **temporary**.

**How to pass:** `const T&` to read (accepts names and temporaries, no copy); `T&` only to change the caller's object;
by value when the function needs its own copy anyway.

**Q4.** `const Buffer& pick(const Buffer& x) { return x; }` then `const Buffer& r = pick(Buffer(3, 'z'));`. Is
`r[0]` safe? **Right: `r` dangles.** The temporary is bound to the parameter `x`, not to `r`, and dies at the `;`.
ASan: *stack-use-after-scope* inside `operator[]`. The catch: **0 warnings** with `-Wall -Wextra`, since `pick` and
the call are each fine alone. The same trap: a `const T&` getter called on a temporary, or
`const int& m = std::min(x, 5);`.

*My notes:*

## 3. `const` member functions (14.4)

```cpp
std::size_t size() const;   // the trailing const applies to the object it's called on
```

* A **const object** (or a `const Buffer&`) can call **only const member functions**. So in the copy constructor,
  `other.size()` compiles only if `size()` is `const`.
* Inside a const member function, `this` is a `const Buffer*`, so every member is treated as `const`.
* **`const` is shallow.** The member `char* head_` becomes `char* const`: the *pointer* can't change, but the chars
  it points to can. The compiler doesn't stop a const function from returning `char&` into the array. Returning
  `const char&` is your own promise (the bug found in `07`'s first check).
* You can **overload on const**: two functions with the same name, one `const` and one not. The compiler picks by
  the object's constness. That's how `operator[]` gives read-write access on a normal `Buffer` and read-only
  access on a const one.

*My notes:*

## 4. `this` (15.1)

Inside a member function, `this` is a pointer to the object the function was called on. `head_` is shorthand for
`this->head_`, so you never need `this` just to reach a member. You need it to refer to **the object as a whole**:

| Need | Write |
|---|---|
| return the object itself (to allow `a = b = c` or chaining) | `return *this;` |
| "is `other` the same object as me?" | `this == &other` |
| hand myself to other code | `registry.add(this)` |
| a parameter has the same name as a member | `this->size = size;` (the `_` suffix on members avoids this) |

*My notes:*

## 5. The copy constructor (14.14)

```cpp
Buffer(const Buffer& other);   // builds a NEW object as a copy of other
```

**It runs whenever a new object is created from an existing one:**
* `Buffer b = a;` (the `=` here is initialisation, not assignment) and `Buffer b(a);`
* passing a `Buffer` **by value** into a function
* returning a `Buffer` by value (often removed by the compiler: copy elision)

**What it starts from:** raw memory, not an object. Nothing is allocated yet, so there's nothing to free. It must
acquire its own resource (allocate) before writing into it.

**What the compiler generates if you don't write one:** a member-by-member copy. For `char* head_` that copies the
**address**, not the array, so two objects own one array and the second destructor frees it again (the Rule of 3
case in `README.md` §1.6).

**Why the parameter must be a reference:** a by-value parameter would itself need a copy, which calls the copy
constructor, which needs a copy... The compiler rejects `Buffer(Buffer other)` outright.

**No return type,** not even `void`: a constructor fills in `this`, it doesn't hand anything back.

*My notes:*

## 6. Operator overloading (21.1, 21.9)

For a class type, an operator is a function call with special syntax:

| You write | The compiler calls |
|---|---|
| `a = b` | `a.operator=(b)` |
| `b[i]` | `b.operator[](i)` |

`operator=` and `operator[]` must be member functions.

**`operator[]` returns a reference** (`char&`), so `b[0] = 'q'` writes into the object's array. Returning a plain
`char` would return a copy, and `b[0] = 'q'` wouldn't compile. Add a `const` overload returning `const char&` (or
`char` by value) so a const `Buffer` can be read. Like `std::vector::operator[]`, it does no bounds check (`.at()`
is the checked version).

*My notes:*

## 7. Copy assignment (21.12)

```cpp
Buffer& operator=(const Buffer& other);   // overwrites an EXISTING object
```

| | Copy constructor | Copy assignment |
|---|---|---|
| Runs for | `Buffer b = a;` (b is new) | `b = a;` (b already exists) |
| Starts from | raw memory | a live object that already owns an array |
| Must deal with the old array | no | yes: release it, or it leaks |
| Returns | nothing | `*this`, by reference (so `a = b = c` works without extra copies) |

**Self-assignment (`a = a`):** if the function frees its own array first, it then copies from the array it just
freed. The usual fix is an `if (this == &other)` check. `07` also asks for something stronger: if the allocation
throws, the object must be left unchanged. The order of the steps decides both (see `07`'s predict questions).

*My notes:*
