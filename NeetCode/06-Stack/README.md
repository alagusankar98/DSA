# Stack - Topic Guide

## 1. Core Fundamentals

A Stack is a Last-In, First-Out (LIFO) data structure. In modern C++, you have two primary ways to implement this, and choosing between them is a classic systems engineering tradeoff.

### Option 1: The `std::vector` (The Bare-Metal Choice)
* **Interface:** `push_back()`, `pop_back()`, `back()`, `empty()`.
* **The Empty Trap (UB):** Calling `.pop_back()` or `.back()` on an empty vector is **Undefined Behavior**. You must *always* verify `!stack.empty()` before peeking or popping.
* **Why use it?** A `std::vector` is a single contiguous block of memory. It offers the absolute best L1 cache locality. Furthermore, because it's just a vector, you can iterate over it (`for (int x : stack)`) if you get stuck in an interview and need to print your state. 
* **The Catch:** It doesn't strictly enforce the LIFO contract. You have to enforce it through discipline.

### Option 2: `std::stack` (The Semantic Choice)
* **Interface:** `push()`, `pop()`, `top()`, `empty()`.
* **The Empty Trap (UB):** Exactly like vectors, calling `.pop()` or `.top()` on an empty stack is **Undefined Behavior**. It will not throw a safe exception; it will simply crash or corrupt memory. Always check `!stack.empty()`.
* **Why use it?** It strictly enforces the LIFO contract. You cannot accidentally index into the middle of it. It immediately signals your algorithmic intent to the interviewer.
* **The Catch:** It is a "Container Adaptor", meaning it wraps another container. By default, it wraps a `std::deque`, which allocates in chunks and has slightly worse cache locality. Furthermore, you **cannot iterate over it** to print or debug your state without destroying it.

### The "Senior Flex": `std::stack<int, std::vector<int>>`
If you want to use the strict `std::stack` API but maintain the bare-metal performance of a `std::vector`, you can explicitly tell the STL to back the stack with a vector:
```cpp
std::stack<int, std::vector<int>> st;
```
This gives you the semantic clarity of `push()`/`pop()` while mathematically guaranteeing single-block contiguous memory.

### Systems Design: Why is `deque` the default instead of `vector`?
If `vector` offers better L1 cache locality, why did the C++ Standards Committee make `std::deque` the default backing for `std::stack`? It comes down to **Reallocation Penalties** and **Memory Waste**:
1. **The $O(N)$ Reallocation Spike:** A `vector` must be a single unbroken block of RAM. When it fills up, it must allocate a larger block, copy/move *every single element* over, and delete the old block. If your stack has 10 million elements, that single `push` causes a massive latency spike. A `deque` grows by just allocating a new tiny "chunk" of memory. It *never* copies old elements when growing, meaning pushes never suffer massive latency spikes.
2. **Pointer Invalidation:** Because a `vector` physically moves elements in RAM during reallocation, any references/pointers to existing elements instantly become dangling. A `deque` never moves existing elements, so pointers to them remain perfectly valid.
3. **Memory Hoarding:** Vectors typically double their capacity when growing. If you grow from 1GB to 2GB but only add a few elements, you waste nearly 1GB of RAM. Deques only allocate small chunks exactly as needed.
* **The Verdict:** Use a `vector` backend if you care about raw, average-case CPU speed (or can `.reserve()` the capacity upfront). Use the default `deque` backend if you need to avoid unpredictable latency spikes or memory hoarding.

### The Monotonic Stack Concept
You just got a taste of this with the Monotonic Deque! A Monotonic Stack is simply a stack whose elements are strictly increasing or strictly decreasing.
* If you need to find the "Next Greater Element", you maintain a decreasing stack. When a new element arrives that is *larger* than the top of the stack, the top element has found its "Next Greater", so you pop it and resolve it.
* Just like the deque, you often push the *indices* of the elements onto the stack, not the values themselves, so you can easily calculate distances (like days passed or width of a rectangle).

### Systems-Level String Parsing (`<charconv>`)
When parsing numbers from strings, avoid `std::stoi` (which throws expensive exceptions and requires null-termination). Systems engineers use `std::from_chars`, but it comes with strict low-level rules:
* **Raw Pointers Only:** It requires `const char*` bounds. You cannot use iterators like `.begin()`. You must pass the base memory address `str.data()` and the end boundary `str.data() + str.size()`.
* **The `+` Quirk:** It parses negative numbers (`-2`) perfectly, but natively fails on explicit positives (`+2`). You must manually advance the pointer: 
  ```cpp
  const char* first = str.data();
  const char* last = str.data() + str.size();
  if (first != last && *first == '+') ++first;
  ```
* **The Range Guard:** Why `first != last`? Because in modern C++ range logic (like with `string_view`), an empty string means `first` and `last` are the exact same address. Dereferencing `*first` without checking `first != last` can result in out-of-bounds Undefined Behavior if the payload isn't null-terminated.
* **Asserting Success:** Always assert the error code to guarantee valid parsing: `assert(res.ec == std::errc());`.

### C++ Production Standards (The Office Reality Check)
In FAANG interviews and strict corporate builds (compiling with `-Wall -Werror`), logic alone isn't enough. You will fail code reviews for these two common violations:
* **Const Correctness:** If a function takes a vector that it only reads from (like a histogram), passing it as `std::vector<int>& heights` is a massive red flag. You must guarantee to the caller that you won't silently modify their data. Always use `const std::vector<int>& heights`.
* **Type Safety (`-Wsign-compare`):** Standard library `.size()` returns an unsigned `size_t`. Iterating with a signed integer `for (int i = 0; i < vec.size(); i++)` forces the compiler to compare a signed and unsigned type. This is a classic vulnerability vector. Always cache the size safely: `const int n = static_cast<int>(vec.size());` and use `n` in your loop.

---

## 2. General Summary / Quick Reference

When tackling Stack problems, keep these core patterns in mind:

### Variation 1: The String/Syntax Parser
Used for matching parentheses, validating paths, or evaluating postfix notation.
* Every time you see an "opening" symbol, `push_back()`.
* Every time you see a "closing" symbol, check if the stack is `empty()`. If not, verify the `back()` element matches your closing symbol, then `pop_back()`.

### Variation 2: The Monotonic Stack
Used for finding the "Next Greater" or "Previous Smaller" element, often for histograms or temperature span problems.
* While the stack is not empty and the current element breaks the monotonic rule (e.g. current is `>` than `stack.back()`), you `pop_back()` the old element and process its result using the current index.
* After crushing the weak elements, `push_back(i)` the current index.

### Variation 3: `std::string` as a Stack
For string manipulation and de-duplication problems (e.g., removing adjacent duplicate characters like `abbaca` -> `ca`, or building directory paths), a raw `std::string` acts exactly like a stack! You can call `str.push_back()` and `str.pop_back()` directly on the string, completely eliminating the need to use a `std::vector` and then waste $O(N)$ time building a string out of it at the end.

### Variation 4: Multi-Stack State Machines
Some architectural problems require shifting data back and forth between two stacks to simulate other data structures (like undo/redo logic). A classic FAANG systems question is "Implement Queue using Stacks", where you use an `inStack` purely for data ingestion, and physically pour it into an `outStack` (reversing the order) only when a pop/peek is requested.

---

## 3. Problem Strategies & Patterns

### [1] Valid Parentheses

* **The Core Pattern:** String/Syntax Parser. Use a Stack (`std::vector`) to keep track of unclosed brackets. When you encounter a closing bracket, verify it matches the most recently opened bracket at the top of the stack.
* **The "Gotcha":**
    * **The Empty Stack Trap (UB):** You *must* check if the stack is `.empty()` before calling `.back()` or `.pop_back()`. If you get a closing bracket `]` as your very first character, checking `.back()` immediately causes Undefined Behavior and will crash.
    * **Odd Length Early Return:** A valid pairing requires an even number of characters. `if (s.size() % 2 != 0) return false;` instantly drops impossible cases without processing a single character.
    * **Push the Counterpart:** Instead of pushing the opening bracket `(` onto the stack and looking up its counterpart later, push the *expected closing bracket* `)` right now. When you actually encounter a closing bracket in the string, the verification becomes a trivial `if (stack.back() != currentChar)`.
* **Time & Space Complexity:** $O(N)$ Time / $O(N)$ Space.
* **The Struggle & Insights:**
    * **Hash Maps vs `switch`:** My first instinct was to use a `std::unordered_map` to link `(` to `)`. In systems C++, a `switch` statement completely bypasses hash computation and evaluates in bare-metal $O(1)$ time via a jump table.
    * **The `reserve()` Micro-Optimization:** Since we are only pushing expected closing brackets, the maximum possible size the stack can reach for a valid string is exactly `s.size() / 2`. By calling `stack.reserve(s.size() / 2)` upfront, you mathematically eliminate all dynamic memory reallocation overhead during the loop.

### [2] Min Stack

* **The Core Pattern:** Dual-State Tracking. To retrieve the minimum element in $O(1)$ time without searching, you must store the historical minimum *alongside* every single value. When you push, you calculate the new minimum. When you pop, both the value and its corresponding minimum are removed, instantly rolling the state back.
* **The "Gotcha":**
    * **Cache Locality (Struct vs Parallel Vectors):** Using two separate vectors (`dataStack` and `minStack`) fragments memory. Creating a single `std::vector<MinData>` where `struct MinData { int val; int min; };` guarantees that both the value and the minimum are pulled into the L1 cache simultaneously.
    * **Ternary Initialization:** Calculating the minimum to push can get messy with `if/else` logic. A clean ternary operator handles it branchlessly: `int currentMin = stack.empty() ? val : std::min(val, stack.back().min);`.
    * **Defensive Assertions (`<cassert>`):** Even if a problem guarantees valid inputs, never call `.pop_back()` or `.back()` blindly. Use `assert(!stack.empty());` to prove to the interviewer that you understand the Undefined Behavior risks and are actively guarding against them.
    * **Constructor Pre-allocation:** The constraints explicitly state a maximum of 30,000 operations. Adding a constructor that calls `stack.reserve(30000)` instantly drops all reallocation latency to zero, making every operation strictly $O(1)$.
* **Time & Space Complexity:** $O(1)$ Time for all operations / $O(N)$ Space.
* **The Struggle & Insights:**
    * **Overcomplicating with Deques:** Initially tried to shoehorn yesterday's Monotonic Deque logic into this, forgetting that a strict Stack interface doesn't allow removing expired minimums from the middle or back. Duplicating the minimum alongside the data is the LIFO-compliant way.
    * **C++ Naming Conventions:** A struct definition is a user-defined type, so it should follow PascalCase (`MinData`), not camelCase (`minData`), to distinguish it from variables.

### [3] Evaluate Reverse Polish Notation

* **The Core Pattern:** The Accumulator Stack. The algorithm is incredibly rigid: if it's a number, push it. If it's an operator, pop two numbers, evaluate them, and push the result back.
* **The "Gotcha":**
    * **The Order of Operands:** When you hit an operator and pop twice, the *first* number you pop is the **Right** operand, and the *second* number is the **Left** operand. Reversing this will cause subtraction and division to fail completely.
    * **The Mathematical `reserve()`:** An RPN expression of length $N$ tokens contains exactly $n$ numbers and $n-1$ operators (because every operator consumes 2 numbers and returns 1). Therefore, $N = 2n - 1$, which means $n = (N + 1) / 2$. You can pre-allocate the exact maximum capacity your stack will ever need via `stack.reserve((tokens.size() + 1) / 2)`.
    * **Switching on Strings:** You cannot pass a `std::string_view` into a `switch` statement. Since all valid operators are single characters, use `if (str.size() == 1 && !std::isdigit(str[0]))` to confirm it's an operator, then run a `switch (str[0])` for blazing fast $O(1)$ evaluation.
    * **Relentless Assertions:** 
        * Assert the stack has at least 2 elements before operating (`assert(stack.size() >= 2)`).
        * Assert `std::from_chars` succeeded (`assert(res.ec == std::errc{})`).
        * Assert the stack ends with exactly 1 element (`assert(stack.size() == 1)`). 
* **Time & Space Complexity:** $O(N)$ Time / $O(N)$ Space (technically bounded to $N/2$ elements).
* **The Struggle & Insights:**
    * **Why a Stack?** Initially tried to solve this with just two variables, completely failing to realize that RPN expressions can stack an arbitrary number of operands before ever encountering a single operator (e.g., `5 4 3 2 + + +`).
    * **The `std::from_chars` Nuances:** Struggled with the pointer arguments until realizing `.data()` provides the base memory address. Got blocked by its refusal to parse `+2` natively, which forced me to write the memory-safe pointer advancement check (`first != last && *first == '+'`).

### [4] Daily Temperatures

* **The Core Pattern:** The Monotonic Stack (Decreasing). The stack acts as a "waiting room" for unresolved indices. As you iterate, the current element acts as a resolver. While the current temperature is hotter than the temperature of the day sitting at the top of the stack, the current day is the answer for that waiting day. Pop the waiting day, calculate the distance (`current_index - popped_index`), and repeat the chain reaction. Finally, push the current day into the waiting room.
* **The "Gotcha":**
    * **The Implicit Zero Cleanup:** If you encounter a strictly descending array (e.g., `[50, 40, 30]`), no day will ever find a warmer day. Instead of writing a second loop at the end to pop leftover stack elements and set them to `0`, simply initialize the entire result array with zeros upfront: `std::vector<int> res(n, 0);`. Unresolved days are inherently handled.
    * **Logic Flattening:** Don't wrap the logic in `if/else` blocks based on whether the stack is empty or the current day is hotter/colder. Every single day *must* enter the waiting room. Just run a `while (!stack.empty() && temp > temps[stack.back()])` loop to resolve old days, and then unconditionally `stack.push_back(i);`.
    * **The Worst-Case Pre-allocation:** In the worst-case scenario (a descending array), every single element will sit in the stack at once. Therefore, you can safely `stack.reserve(n)` to mathematically guarantee zero reallocations.
* **Time & Space Complexity:** $O(N)$ Time / $O(N)$ Space.
* **The Struggle & Insights:**
    * **Breaking the Sliding Window Habit:** Stared at the problem initially trying to shoehorn a sliding window/deque into it. Realized it fundamentally failed because a window expects fixed boundaries, whereas this problem demands resolving a "Next Greater Element" at an unknown future distance.
    * **The "Waiting Room" Epiphany:** The visual of the stack as a waiting room clicked perfectly. The values naturally sort themselves in strictly decreasing order because any hot day instantly annihilates all colder days before entering the room itself.

### [5] Car Fleet

* **The Core Pattern:** Sorting + Bottleneck Tracking (Simulated Stack). To know if cars collide, evaluate them from the target backwards. Pair the starting `position` with the `timeToTarget` (`(target - pos) / speed`). Sort the cars by position. A car coming from behind will only form a *new* fleet if its `timeToTarget` is strictly greater than the bottleneck time of the fleet ahead of it.
* **The "Gotcha":**
    * **The Integer Division Trap:** `(target - position) / speed` silently truncates decimal times if both variables are integers, ruining the collision mathematics. You must promote the divisor: `static_cast<double>(speed)`.
    * **The Reverse Iterator Bypass:** Evaluating cars closest to the target first implies a reverse loop (`rbegin()` to `rend()`). Reverse iterators can be cognitively messy. Instead, sort the array *descending* via `std::greater<std::pair<int, double>>()`. The car closest to the target is now at index `0`, allowing a clean, standard forward iteration.
    * **The Empty Stack Crash:** If using an actual stack (or a vector with `pop_back()`), failing to write `!empty()` in the inner destruction loop instantly crashes the program when duplicates cause the stack to fully drain.
* **Time & Space Complexity:** $O(N \log N)$ Time (due to sorting) / $O(N)$ Space (for the pairs array).
* **The Struggle & Insights:**
    * **Why is this a Stack Problem?** Initially tried to physically `pop()` merged fleets. Then realized a physical stack isn't actually needed. Tracking `double prevBottleNeckTime = std::numeric_limits<double>::min();` completely mimics the `.top()` of a stack without needing memory allocation or pop loops. A variable and a counter achieve the exact same state machine as a full stack.
    * **Sorting Paired Data:** Learned how to safely tie derivative data (`hoursRemaining`) to its original sorting key (`position`) by packing them into a `std::vector<std::pair<int, double>>`. Since `std::sort` inherently evaluates `.first`, the pairing is perfectly maintained.
* **Re-solve (Dec 2026): the one-line rule for the counting loop.**
    * **"If I take more time than the guy ahead of me, I start a new fleet."** Everything in the loop follows from that sentence:
        * **"The guy ahead of me"** is the *fleet* ahead, and its arrival time is the bottleneck. Name it for that (`aheadArrival`), not `minRemainingTime`: it only ever goes **up**, a running max, so a "min" name makes the comparison read backwards.
        * **"More time" is strict `>`.** Taking less time or *the same* time means I catch up (or arrive together) and join that fleet; nothing changes. One lane, no overtaking: I can never arrive before the fleet ahead.
        * **"I start a new fleet"** means `fleetCount++` and I become the guy ahead for everyone behind me: `aheadArrival = myTime`. Joining cars never update it.
        * **Start at `0.0`:** the first car has nobody ahead, so nothing blocks it; every real time is `> 0`, so it always starts fleet 1. (`numeric_limits<double>::min()` above also works, but it's the smallest *positive* double, not the most negative: that's `lowest()`. Plain `0.0` says what's meant. Same trap, with real damage, in `08-Trees/README.md` → `[11] Validate Binary Search Tree`.)
    * **Trace:** target 12, positions `[10,8,0,5,3]`, speeds `[2,4,1,1,3]`, sorted front to back:

        | Car | myTime | aheadArrival | myTime > ahead? | Fleets |
        | ---- | ---- | ---- | ---- | ---- |
        | 10 | 1 | 0 | yes, new | 1 (ahead = 1) |
        | 8 | 1 | 1 | no, equal: joins | 1 |
        | 5 | 7 | 1 | yes, new | 2 (ahead = 7) |
        | 3 | 3 | 7 | no: stuck behind 5 | 2 |
        | 0 | 12 | 7 | yes, new | 3 |

        The car at 3 is why it's the fleet ahead, not the car ahead: its own time (3) beats everything but the first fleet, yet it's stuck behind the car at 5.

### [6] Largest Rectangle in Histogram

* **The Core Pattern:** Increasing Monotonic Stack. Store indices. The core logic is to ask: "If this bar is the shortest bar in a rectangle, how far left and right can I stretch?"
    * **Right Boundary:** The right boundary is always the current index `i` (the blocker). The moment you encounter a shorter bar, the taller bars on the stack are permanently blocked from extending further right.
    * **Left Boundary:** The left boundary is the *new* top of the stack after popping. (Or `-1` if the stack becomes empty).
    * **Width Math:** `Width = Right - Left - 1`. This equation is pure magic. It completely spans across the physical space of any taller bars you previously popped, bridging the gap perfectly.
* **The "Gotcha":**
    * **The "Dummy Zero" Cleanup:** If the array keeps increasing (e.g., `[1, 5, 6]`), bars sit on the stack indefinitely because they never hit a blocker. Instead of writing a massive duplicated `while` loop at the end to clean them up, run your main loop exactly one iteration out of bounds: `for (int i = 0; i <= n; i++)`. When `i == n`, simulate a height of `0`. This invisible zero-height cliff forces the stack to flawlessly flush every remaining survivor using the exact same logic.
    * **Width Misfires:** Simply subtracting the popped index from the current index (`i - poppedIndex`) is a fatal math error. It completely ignores the space available to the left. You *must* use the new top of the stack.
* **Time & Space Complexity:** $O(N)$ Time / $O(N)$ Space.
* **The Struggle & Insights:**
    * **Understanding Space vs Stack Disappearance:** The hardest conceptual hurdle was realizing that popping a tall bar does not erase its physical x-axis coordinate. When a shorter bar underneath it calculates `Right - Left - 1`, the math effortlessly absorbs the physical space where the tall bar used to stand.
    * **Systems Engineering Reality Check:** Suffered intense code reviews for failing `const std::vector<int>&` correctness (allowing silent mutation risk) and comparing `int i < vec.size()` (failing `-Wsign-compare` type safety). Learned how to write production-grade code that satisfies strict corporate build flags.
