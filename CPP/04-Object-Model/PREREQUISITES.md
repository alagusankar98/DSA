# 04-Object model: Prerequisites (inheritance)

Every exercise in this topic puts a `Cache`, a `HealthChecker` or a `MetricsExporter` *on top of* a common
`Component`. That's inheritance, and no earlier topic covered it. These notes cover only the part the exercises
need, in reading order. The topic's main notes are in `README.md`.

**Not here:** `virtual`, `override` and the vtable (learncpp chapter 25). Those are the topic itself, and the anchor
demo starts where section 4 below ends.

**Questions I should be able to answer cold after this:**
* What does a derived object contain, and where is its base part?
* In what order do the base, the members and the derived body get constructed, and in what order are they destroyed?
* How does a derived constructor set up the base part, and why can't it initialise a base member directly?
* `public`, `protected`, `private`: which can a derived class reach?
* A derived class defines a function with the same name as the base's. Which one runs when I call it through a
  `Component&`?

## Reading order (learncpp)

| # | Lesson | Answer after reading |
|---|---|---|
| 1 | [24.1 Introduction to inheritance](https://www.learncpp.com/cpp-tutorial/introduction-to-inheritance/) | what "is-a" means |
| 2 | [24.2 Basic inheritance in C++](https://www.learncpp.com/cpp-tutorial/basic-inheritance-in-c/) | the syntax; what a derived object contains |
| 3 | [24.3 Order of construction of derived classes](https://www.learncpp.com/cpp-tutorial/order-of-construction-of-derived-classes/) | base first, then derived |
| 4 | [24.4 Constructors and initialization of derived classes](https://www.learncpp.com/cpp-tutorial/constructors-and-initialization-of-derived-classes/) | calling a base constructor |
| 5 | [24.5 Inheritance and access specifiers](https://www.learncpp.com/cpp-tutorial/inheritance-and-access-specifiers/) | `protected`; read the part on **public** inheritance only |
| 6 | [24.7 Calling inherited functions and overriding behavior](https://www.learncpp.com/cpp-tutorial/calling-inherited-functions-and-overriding-behavior/) | a derived function with the base's name |

Skip 24.6 and 24.8 (small variations on 24.7), and 24.9 (multiple inheritance, out of scope for this topic).

---

## 1. What a derived object is (24.1, 24.2)

```cpp
struct Component { int id; };
struct Cache : public Component { int capacity; };   // a Cache IS-A Component, plus more
```

A `Cache` object **contains a whole `Component` inside it**, the *base subobject*, followed by its own members. No
pointer, no separate allocation: it's the same as a C struct whose first member is another struct.

Measured (GCC, x86-64): `sizeof(Component)` = 4, `sizeof(Cache)` = 8, and a `Cache`'s address equals its
`Component` part's address (the base part sits first here).

That's why a `Cache&` converts to a `Component&` with no cast: the `Component` is really in there. The conversion
never goes the other way on its own, because not every `Component` is a `Cache`.

*My notes:*

## 2. Construction and destruction order (24.3)

The base part is built first, because the derived part may use it. Destruction runs in exactly the reverse order,
like everything else in C++ (members: `CPP/01-RAII/README.md` §2, "constructed in declaration order, destroyed in reverse").

For `Cache c;`, where both classes have a member that prints:

| Step | What runs |
|---|---|
| 1 | `Component`'s members |
| 2 | `Component`'s constructor body |
| 3 | `Cache`'s members |
| 4 | `Cache`'s constructor body |
| end of scope | `~Cache()` body, `Cache`'s members, `~Component()` body, `Component`'s members |

Tie to the topic: when `~Cache()` runs, the `Component` part is still alive; when `~Component()` runs, the `Cache`
part is already gone. Question 6 of the topic (virtual calls in constructors and destructors) rests on this table.

*My notes:*

## 3. Base constructors (24.4)

A derived constructor **doesn't initialise base members itself**. It calls a base constructor, first in its
initialiser list:

```cpp
Cache(std::string name, int cap) : Component(std::move(name)), capacity(cap) {}
```

Two compile errors to expect (measured, GCC):

| You write | Error |
|---|---|
| `: name(n), capacity(cap)` (a base member in the derived list) | `class 'Cache' does not have any field named 'name'` |
| no `Component(...)` call, and `Component` has no default constructor | `no matching function for call to 'Component::Component()'` |

If you don't name a base constructor, the compiler calls the default one. If there isn't one, that's the second error.

*My notes:*

## 4. Access, and a function with the base's name (24.5, 24.7)

**Access under `public` inheritance** (the only kind this topic uses):

| In `Component` | Reachable from `Cache`'s code | Reachable from outside |
|---|---|---|
| `public` | yes | yes |
| `protected` | yes | no |
| `private` | no (it's still inside the object, just not nameable) | no |

**A derived function with the base's name** *hides* the base one for calls made **through the derived type**. Through
a base reference or pointer, the base version still runs:

```cpp
struct Component { void on_reload() const; };   // prints "Component::on_reload"
struct Cache : Component { void on_reload() const; };   // prints "Cache::on_reload (flush)"

Cache c;
c.on_reload();                          // Cache::on_reload (flush)
const Component& r = c;  r.on_reload(); // Component::on_reload  <- measured
```

Without `virtual`, the compiler picks the function from the **type it sees at the call** (`Component&`), at compile
time. It doesn't look at what the object really is. So a manager holding `Component&`s can never reach `Cache`'s
version. That's the gap the topic's anchor opens with, and what `virtual` is for.

*My notes:*

---

## Drill: inheritance (run after the reading, one question at a time)

Each question is a snippet to predict before it's run. The answers and corrections go here afterwards, as in
`CPP/01-RAII/PREREQUISITES.md`.

1. **Order:** `Component` and `Cache` each have one member that prints in its constructor and destructor, and each
   constructor and destructor prints too. Write the full output of `{ Cache c; }`.
2. **Base constructors:** `Component` has only `explicit Component(std::string)`. Which of two `Cache` constructors
   compile, and what does each error say in your own words?
3. **Containment:** `sizeof(Component)`, `sizeof(Cache)`, and is `&c` the same address as `static_cast<Component*>(&c)`?
4. **Which `on_reload` runs?** `c.on_reload()`, `notify(c)` where `notify` takes a `const Component&`, and the same
   call through a `const Component*`. What would the config manager have to do to reach `Cache`'s version without
   knowing it's a `Cache`?
