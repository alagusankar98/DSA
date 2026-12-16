# Linked List - Topic Guide

## 1. Core Fundamentals

### Standard Node Structure (C++)
```cpp
struct ListNode {
    int val;
    ListNode* next;
    ListNode() : val(0), next(nullptr) {}
    ListNode(int x) : val(x), next(nullptr) {}
    ListNode(int x, ListNode *next) : val(x), next(next) {}
};

```

### Doubly Linked List Node (C++)
```cpp
class Node {
    public:
        int val;
        int key;
        Node* next;
        Node* prev;
        Node() : val(-1), key(-1), next(nullptr), prev(nullptr) {}
        Node(int val_, int key_) : val(val_), key(key_), next(nullptr), prev(nullptr) {}
};
```

### Time & Space Complexity

| Operation | Time Complexity | Space Complexity | Notes |
| --- | --- | --- | --- |
| **Access (Index)** | O(N) | O(1) | Must traverse from the head node. |
| **Search (Value)** | O(N) | O(1) | Must traverse until value is found. |
| **Insert / Remove (Head)** | O(1) | O(1) | Just update the head pointer. |
| **Insert / Remove (Tail)** | O(1) or O(N) | O(1) | O(1) only if a `tail` pointer is explicitly maintained. Otherwise, O(N) to traverse to the end. |
| **Insert / Remove (Middle)** | O(N) | O(1) | O(N) to reach the insertion/deletion point, but the actual pointer swap is O(1). |

---

## 2. General Summary / Quick Reference

When tackling Linked List problems, keep these core patterns in mind:

* **Dummy Node:** Use when the `head` might change or when merging/creating lists. It prevents complex `nullptr` checks for the first element.
* **Two Pointers (Fast/Slow):** Used for cycle detection (Tortoise and Hare) and finding the middle of a list.
* **Two Pointers (Fixed-Distance):** Used for finding elements at a specific offset from the end. Maintain a gap of $n$ between two pointers.
* **Three Pointers (`prev`, `curr`, `next`):** The standard for reversing links in place.
* **Mandatory Guard Clauses:** Defensive programming is critical. Always check for `!head` and/or `!head->next` at the very top of your function, especially before initializing advanced pointer setups (like `fast = head->next`) to prevent segmentation faults.
* **Unified Loop Conditions:** When processing multiple lists or tracking a carry, combine conditions (e.g., `while(l1 || l2 || carry)`) to avoid redundant cleanup loops.
* **Owning Classes (design problems):** if the class `new`s its own nodes, `= delete` the copy constructor and copy assignment. Keep link/unlink helpers to pointer rewiring only; put every heap and map side-effect (`delete`, `erase`) in one dedicated eviction/cleanup helper, so the hot path never allocates.

---

## 3. Problem Strategies & Patterns

### [1] Reverse Linked List

* **The Core Pattern:** The 3-pointer technique (`prev`, `current`, `next`).
* **The "Gotcha":** `next` is purely a temporary placeholder to prevent losing the rest of the list. Also, beware of **pass-by-value pointer reassignment**: reassigning `head = dummyNode.next` at the very end of a `void` function only updates the local copy of the pointer, leaving the caller's pointer completely unchanged.
* **Time & Space Complexity:** O(N) Time / O(1) Space.
* **The Struggle & Insights:** The mental model of the three pointers was solid. Initialization: `prev = nullptr`, `curr = head`. Termination: Loop until `curr == nullptr`. Return `prev` as the new head.

### [2] Merge Two Sorted Lists

* **The Core Pattern:** The Dummy Node pattern.
* **The "Gotcha":** Forgetting to append the remainder of the list outside the loop. Once the loop `while (list1 != nullptr && list2 != nullptr)` breaks, attach the remaining non-empty nodes with a single pointer assignment: `tail->next = list1 ? list1 : list2;`.
* **Time & Space Complexity:** O(M + N) Time / O(1) Space.
* **The Struggle & Insights:** Recognized the dummy node approach early to track the changing head node and avoid empty list initialization checks.

### [3] Linked List Cycle

* **The Core Pattern:** Two Pointers (Floyd’s Cycle-Finding / Tortoise and Hare).
* **The "Gotcha":** **Missing Guard Clauses** with `fast = head->next`. Initializing a pointer to `head->next` without first verifying `head != nullptr` will cause a segmentation fault on empty lists. If using this initialization, you must use `if (!head) return false;`. Starting `slow = head` and `fast = head` and checking equality *after* moving avoids this entirely.
* **Time & Space Complexity:** O(N) Time / O(1) Space.
* **The Struggle & Insights:** Forgot the algorithm name (Floyd's). Debated between checking equality before or after moving pointers depending on initialization (Approach A vs Approach B).

### [4] Reorder List

* **The Core Pattern:** Two Pointers (Fast/Slow) to find middle + Reverse second half + Interweave.
* **The "Gotcha":** **Using Dummy Nodes for In-Place Interweaving**. Dummy nodes are excellent for merging, but overcomplicate in-place zipping. It's cleaner to use temporary pointers to hold `next` nodes and directly rewire existing nodes. Also, missing the `if (!head || !head->next) return;` guard clause will cause segfaults here.
* **Time & Space Complexity:** O(N) Time / O(1) Space.
* **The Struggle & Insights:** Struggled with the separation and weaving points, specifically trying to sever the connection of the first half and tracking a `prev` node. Solved it by changing initialization to perfectly land `slow` on the exact tail of the first half:
* **Initialization:** `slow = head` and `fast = head->next`.
* **The Split:** When `while (fast && fast->next)` finishes, `slow` points exactly to the tail of the first half.
* *Even Length (n):* First half = n/2, Second half = n/2.
* *Odd Length (n):* First half = (n/2) + 1, Second half = n/2.
* The second half is *always* equal to or exactly one element shorter.
* **Severing:** `ListNode* second = slow->next; slow->next = nullptr;`
* **Interweaving:** Because of the length split, simply loop `while (second != nullptr)`. The first half's final node is already correctly pointing to `nullptr`.
* **Re-solve (Oct 12, 2026), and the same wall again:**
    * **What happened:** started `slow` at a dummy node, which puts the split one node earlier, so the first half is the **shorter** one (`⌊n/2⌋`). Merging into a **new list** via dummy + tail pointer worked. Switching to the in-place zip then failed whenever the first half was shorter, whatever I tried. It only worked after starting `slow` at `head` (my loop starts both `slow` and `fast` at `head`, so the first half is `⌊n/2⌋ + 1`: never shorter than the second; see the table below).
    * **Why the dummy + tail merge doesn't care about lengths:** the tail only ever *appends*. It takes one node from each list in turn and finishes with the Merge Two Sorted Lists remainder rule, `tail->next = first ? first : second;`. Whichever list has a leftover node gets attached, so either split works.
    * **Why the in-place zip does care:** each step is `first->next = second; second->next = firstNext;`. Every second-half node gets its `next` **overwritten** with a first-half node. That's only safe if a first-half node exists to point to. Trace `1→2→3→4→5`, shorter first half `[1, 2]`, reversed second `[5, 4, 3]`:
        * step 1: `1→5→2`, now `first = 2`, `second = 4`
        * step 2: `2→4`, then `4->next = firstNext = nullptr`. **Node 3 is lost** (its only incoming link was `4->next`), and `first` is now `nullptr`.
        * `while (second)` keeps going with `second = 3` and dereferences `first->next` on `nullptr` → crash. `while (first && second)` stops, but drops 3.
    * **Rule:** in an in-place zip, **the list that goes first must be the longer one** (or equal). Then the extra node is the *middle* node, it ends up last, and it already points to `nullptr` from the split (`slow->next = nullptr`). No leftover handling needed.
    * **Midpoint cheat sheet** (all with `while (fast && fast->next) { slow = slow->next; fast = fast->next->next; }`, then split after `slow`; **`slow` always ends on the tail of the first half**, and only the split point moves). Measured for n = 1…8, along with whether the in-place zip comes out right:

        | Start | First-half size | n = 1…8 | Zip |
        | -- | -- | -- | -- |
        | `slow = head, fast = head` (my re-solve) | `⌊n/2⌋ + 1` | 1 2 2 3 3 4 4 5 | ✅ |
        | `slow = head, fast = head->next` (`b055cbc`) | `⌈n/2⌉` | 1 1 2 2 3 3 4 4 | ✅ |
        | `slow = dummy, fast = dummy` | `⌈n/2⌉` | 1 1 2 2 3 3 4 4 | ✅ |
        | `slow = dummy, fast = head` | `⌊n/2⌋` | 0 1 1 2 2 3 3 4 | ❌ (shorter first half) |

        * **Both at `head` works too, even though it isn't a "true" middle:** for even n the first half gets **two** more nodes than the second (`1→2→3 | 4`). The zip still produces `1, 4, 2, 3` ✔, because the extra first-half nodes are never touched: they stay chained in order and end the list. **The zip only needs first ≥ second.** It doesn't need the halves balanced.
        * The one that fails is the only one where the **first** half can be shorter (odd n). Before writing the loop, check which half gets the extra node.
    * **"The merge version was slow":** both are O(N) time, O(1) space, with about the same number of pointer writes. Different LeetCode runtimes at n ≤ 5·10⁴ are mostly noise between runs, not an algorithmic difference.
    * **Leftover in the committed file (`b055cbc`):** `ListNode dummyNode; newList = &dummyNode; … newList->next = head; head = dummyNode.next;` is dead code from the earlier version. `head` is a by-value parameter, so the last line only changes the local copy (exactly the `[1]` gotcha). Harmless, but it reads as if the zip needs a dummy, which is the opposite of the lesson above.

### [5] Remove Nth Node From End of List

* **The Core Pattern:** Two Pointers (Fixed-Distance) + Dummy Node.
* **The "Gotcha":**
* **Memory Leaks vs Stack Allocation:** Allocating a dummy node on the stack (`ListNode dummyNode;`) is optimal for automatic cleanup, but explicitly calling `delete nodeToDelete;` is mandatory in production C++ to prevent heap memory leaks.
* **Type Mismatch Warnings:** Iterating with `for (size_t i = 0; i < n; ...)` against a signed `int n` triggers `-Wsign-compare` compiler warnings. Always match types.
* **Post-increment vs. Pre-increment:** Using `i++` creates unnecessary temporary copies under the hood. Standardize on `++i` in `for` loops.
* **Redundant Pointer Unlinking:** Setting `nodeToDelete->next = nullptr` immediately before calling `delete nodeToDelete` is unnecessary computation.
* **Time & Space Complexity:** O(N) Time / O(1) Space.
* **The Struggle & Insights:** Started moving `current` forward $n$ steps, then ran another loop. Tracked `prev` node in a temp variable, but realized the corner case of `prev` being the head or uninitialized. Moving the starting point of `prev` to a dummy node perfectly caught the edge case of deleting the head node itself and simplified getting the `nodeToDelete`.

### [6] Add Two Numbers

* **The Core Pattern:** Unified Iteration + Dummy Node (Building a new list).
* **The "Gotcha":** **Implicit Type Conversions**. Avoid mixing types like `uint8_t` for carries with `int` for sums. While functionally fine for small values, it triggers implicit integer promotion in C++. Sticking to standard `int` for mathematical operations keeps the code clean and avoids compiler warnings.
* **Time & Space Complexity:** O(max(M, N)) Time / O(max(M, N)) Space.
* **The Struggle & Insights:** Solved the case of carry by adding till carry is 0 using a combined `while(carry || l1 || l2)` loop. Used dummy node to avoid complex cases for the first insertion. Extracted values using ternary operators (`l1 ? l1->val : 0`) when one list ran out faster.

### [7] Copy List with Random Pointer

* **The Core Pattern:** Hash Map (Two-Pass) OR Interweaving (Three-Pass for O(1) Space).
* **The "Gotcha":** **Infinite Loops & Null Dereferences.** Forgetting to advance loop pointers (`current = current->next`) at the end of while loops is a classic logical trap. Additionally, explicitly checking `if(current->random)` is required before map lookups to avoid inserting and mapping `nullptr` keys.
* **Time & Space Complexity:** O(N) Time / O(N) Space (Hash Map) or O(1) Space (Interweaving).
* **The Struggle & Insights:** Creating the copy was straightforward with a dummy node, but initially tried running the random-mapping loop on the copy list. Realized the map strictly goes Original -> Copy, requiring the second loop to iterate on the original list. Caught the edge cases of missing loop increments and null random pointers. Successfully conceptualized the optimal O(1) space approach: 1) Interweave copies after originals, 2) Map randoms (`copy->random = orig->random->next`), 3) Unweave to restore both lists cleanly.

### [8] LRU Cache

* **The Core Pattern:** Doubly Linked List + Hash Map. Track both head and tail using dummy nodes to ensure O(1) insertions and removals without complex null-pointer checks. Write generic `removeNode()` and `insertAtHead()` methods.
* **The "Gotcha":**
    * **Tracking the Key:** You must store the `key` (not just the value) inside the doubly linked list node. When the cache exceeds capacity, you need this `key` from the evicted tail node to delete the corresponding entry from the hash map.
    * **The 4-Link Update:** When inserting a node, it is easy to miss a link. You must update exactly 4 pointers to satisfy the insertion criteria (e.g., `newNode->prev`, `newNode->next`, `prevNode->next`, `nextNode->prev`).
    * **DRY Code:** Failing to reuse the generic `removeNode()` method inside your `deleteFromTail()` method leads to unnecessary code repetition and increases the surface area for bugs.
    * **C++ Rule of 3/5:** Forgetting to explicitly delete copy and move semantics (e.g., `LRUCache(const LRUCache&) = delete;`) violates core C++ principles and can lead to memory corruption if the cache object is ever copied.
* **Time & Space Complexity:** O(1) Time for both `get` and `put` / O(C) Space where C is the capacity.
* **The Struggle & Insights:** Realized the absolute necessity of a doubly linked list, since removing a node from the middle of the list requires an O(1) operation. Adding generic `removeNode()` and `insertAtHead()` methods became remarkably easy by ensuring two dummy nodes (head and tail) are always present at a minimum, meaning we never insert anywhere else or deal with empty list edge cases.
* **Re-solve (cold, 27 min, two runs): three lessons above came back missing.** The structure returned on its own: map + list + two dummies. The three bullets in *Gotcha* didn't, even though they were written down. Knowing a rule isn't the same as recalling it under the clock:
    1. **The key again.** The first run failed because the node held only the value. Eviction starts at the *list* (`dummyTail_->prev`) and has to reach back into the *map*. The map goes key → node, so the reverse trip only works if the node carries its key. Rule: **any structure you evict from must be able to name its own map entry.**
    2. **Rule of three again.** The class owns raw `new`ed nodes and has a destructor, yet nothing stopped a copy. `LRUCache b = a;` compiled, both objects pointed at the same nodes, and ASan reported a heap-use-after-free in the second destructor. LeetCode never copies the object, so the online judge can't catch this; only reading the class can. Two lines fix it: `= delete` the copy constructor and copy assignment. Once those (and the destructor) are user-declared, the compiler generates no move operations either, so a move fails to compile instead of silently shallow-copying.
    3. **Unlink written twice**, once in move-to-front and once in evict, plus a `size_` counter duplicating `nodeMap_.size()` that every move-to-front did a pointless `--`/`++` on.
* **The over-correction (measured).** The first "one helper" rewrite merged the steps the wrong way: `removeNode` unlinked **and** erased the map entry **and** `delete`d the node, so every hit rebuilt the node with `new` and re-inserted it into the map (which allocates its own hash node too). Still O(1) on paper, but on 2M operations at `-O2` an all-hit workload took **~97 ms vs ~17 ms** for the version below: 5–6× slower on the path a cache exists to make cheap. A hit should never touch the heap.
* **The layering that fixed it (three helpers, each with one job):**
    * **`removeNode(node)`: pointers only.** Rewire the two neighbours. No map, no `delete`.
    * **`addToHead(node)`: pointers only.** The 4-link insert after the dummy head, for a node that already exists.
    * **`evict()`: the only place that frees.** Take `dummyTail_->prev`, `removeNode` it, erase its `key` from the map, `delete` it. This is where both heap-touching steps live.
    * **Then the public methods are just compositions:** a hit (in `get`, or `put` on an existing key) is `removeNode` + `addToHead` on the same node, and the map entry stays valid untouched. A new key is `new` → `evict()` if full → `addToHead` → map insert. Allocating before evicting is also the safer order: if `new` throws, nothing has been lost yet.
    * Measured: ~64 ms (mostly misses) and ~17 ms (all hits), slightly ahead of the first solve (~67 / ~19 ms).
* **Re-solve (Dec 2026): recycle the evicted node.** When the cache is full, the node being evicted is exactly the node the new key needs, so `evict()` returns it ("a node to reuse, or `nullptr`") instead of `delete`-ing it, and the one shared path overwrites its `key` and `value`. A full cache then does no heap work at all on a miss: one free and one allocation saved per eviction. Measured at `-O2`, 2M mixed operations, capacity 1000, 3000 keys: **54.4 ms** vs **58.7 ms** for the first solve; swapping only the recycling back to `delete` + `new` gives 55.9 ms, so recycling is ~3% of the ~7% (the rest is the tighter structure). A constant factor, not an interview point. It also strengthens the exception-safety note above: when the cache is full there's no `new` left to throw mid-eviction. The trap to watch is the recycled node keeping its old key or value: overwrite both on the path new and recycled nodes share.
* **Interview framing:** the cold target is this version with at most one self-caught bug, so dry-run the eviction step (capacity 2: put, put, get, put) before running. Saying "this class owns raw nodes, so copy is deleted" out loud is the senior signal. Next steps if the interviewer opens the door: `std::list` + `splice` (ownership for free), all `capacity` nodes allocated up front in a `vector` linked by index (no `new` after construction), `nodeMap_.reserve(capacity)`, and sharded locks for concurrency (even `get` mutates the list, so a reader–writer lock doesn't help).

### [9] Find the Duplicate Number

* **The Core Pattern:** Floyd's Cycle-Finding Algorithm (Tortoise and Hare) applied to an array. The array values act as `next` pointers, where `next_node = nums[current_node]`.
* **The "Gotcha":**
    * **The Initialization Trap:** If you initialize `slow` and `fast` differently (e.g., `slow = nums[0]` and `fast = nums[nums[0]]`) just to make a `while (slow != fast)` condition work cleanly, you break the exact offset required for the math to work. The intersection point shifts, requiring a reset point behind index `0`. You **must** start both pointers at `nums[0]` (the conceptual head) and use a `do-while` loop or a `while (true)` with an internal break.
    * **Invalid Indexing:** Since the array contains values in the range `[1, n]`, index `0` is mathematically guaranteed to be the start of the list and outside the cycle. Do not use `-1` or other arbitrary numbers as placeholders for indexing; `nums[0]` is your definitive starting node. 
* **Time & Space Complexity:** O(N) Time / O(1) Space.
* **The Struggle & Insights:** Visualizing Phase 2 of the algorithm is a massive mind bend. The math proves why it works:
    * Let $L$ = distance from start to the cycle entry.
    * Let $X$ = distance from the cycle entry to the intersection point.
    * Let $C$ = cycle length.
    * Slow travels: $L + X$
    * Fast travels twice that: $2(L + X)$. It also travels $L + X + kC$ (where $k$ is the number of laps).
    * Equating them: $2(L + X) = L + X + kC \implies L + X = kC \implies L = kC - X$.
    * Conclusion: The distance from the head to the cycle start ($L$) is perfectly equal to the remaining distance from the intersection to the cycle start ($kC - X$). Moving two pointers at 1 step/time from the head and the intersection guarantees they collide exactly at the cycle entry (the duplicate number).
* **Re-solve: the algebra above didn't survive three months.** Phase 1 came back on its own; phase 2 didn't. I needed the code and still couldn't say *why* the second walk is guaranteed to meet. What made it click was three questions, in this order, all traced on `[1,3,4,2,2]`:
    * **The picture first: arrows `i → nums[i]`.** `0→1, 1→3, 3→2, 2→4, 4→2`:

      ```
      0 → 1 → 3 → 2 → 4
                  ↑   │
                  └───┘
      ```

      A **driveway** (0, 1, 3) leading onto a **track** (2 ⇄ 4). Index 0 is always on the driveway (no value is 0, so nothing points back to it). Every node has **one** arrow in, except the duplicate, which has **two** (`nums[3] = nums[4] = 2`). That makes the duplicate the track's entrance.
    * **Q1: "How does phase 1's collision turn into a *guaranteed* collision in phase 2?"** Write slow's whole walk as one row, `p[t]` = the node after t steps from 0:

      | t | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
      | ---- | ---- | ---- | ---- | ---- | ---- | ---- | ---- | ---- | ---- |
      | p[t] | 0 | 1 | 3 | 2 | 4 | 2 | 4 | 2 | 4 |

      Every pointer in both loops lives on this row. Slow after t steps is `p[t]`; fast is `p[2t]` (same path, double speed). Phase 1 meets at m = 4: **`p[4] = p[8]`**. That's the only fact phase 1 establishes: on the track, a node equals the node **m columns to its right**.

      Phase 2 is **two copies of slow, m steps apart**. The pointer restarted at 0 is slow *replayed*: `p[t]`. The pointer left at the meeting node is slow *carrying on*: `p[m + t]`.

      | t | restarted = p[t] | left behind = p[t + 4] | same? |
      | ---- | ---- | ---- | ---- |
      | 0 | 0 | 4 | |
      | 1 | 1 | 2 | |
      | 2 | 3 | 4 | |
      | 3 | **2** | **2** | ✅ |

      **Why the wrong starting nodes never meet:** on the track both move one step at a time, so the gap between them never changes. They meet only if that gap is a whole number of laps. Start either pointer anywhere else and the gap is no longer m, so there's no reason for it to be whole laps. The only pair that keeps the gap at exactly m is **the start of slow's walk and the end of it**.
    * **Q2: "The restarted pointer reaches the meeting node after m steps, but how does the other one *also* arrive there?"** Because fast already walked those exact m steps in phase 1. Fast covered 2m nodes; split its route in half:

      | fast's route | nodes | from → to |
      | ---- | ---- | ---- |
      | first half (m nodes) | 0 → 1 → 3 → 2 → 4 | start → meeting node (slow's route) |
      | second half (m nodes) | 4 → 2 → 4 → 2 → 4 | meeting node → **meeting node** |

      So phase 1 also proved that **m steps from the meeting node is a round trip** ("m is whole laps"). In phase 2 the pointer left at the meeting node, now moving one node per step, **re-walks fast's second half exactly** and is back on the meeting node at step m. The restarted pointer re-walks slow's route and is there too. **Same node at step m.**
    * **Q3: "Fine, they're together at step m, so why is the *first* meeting the duplicate?"** Walk backwards from step m, asking "were they together one step earlier?":

      | going back from | they share node | arrows into it | one step earlier | still together? |
      | ---- | ---- | ---- | ---- | ---- |
      | step 4 | 4 | **one** (from 2) | both must have been on 2 | ✅ keep going back |
      | step 3 | 2 | **two** (from 3 and from 4) | one on 3 (driveway), one on 4 (track) | ❌ **split here** |

      While the shared node has one arrow in, they were together a step earlier too. The first node where they can split is the one with two arrows in: the duplicate. The forward loop `while (slow != fast)` finds that same node by stopping at the first match.
    * **The whole chain in one line:** phase 1 meets at step m → fast's second half shows m steps from the meeting node is a round trip → in phase 2 the restarted pointer (slow replayed) and the left-behind one (fast's second half re-walked) are both on the meeting node at step m → walking back, they stay together until the node with two arrows in → the first meeting is the duplicate. The $L = kC - X$ equation is this chain in symbols.
    * **Starting node:** `slow = fast = 0` (the index) or `= nums[0]` (one step in) both work, as long as **both phases start from the same node**: that node *is* `p[0]`.

### [10] Merge K Sorted Lists

* **The Core Pattern:** Divide and Conquer (Iterative). Write a helper function for `Merge Two Sorted Lists`, then repeatedly apply it to pairs of lists in the array until only one remains.
* **The "Gotcha":**
    * **Redundant Guard Clauses:** If your two-list merge helper is written cleanly (looping `while (l1 && l2)` and appending the remainder), explicit `if (!l1) return l2;` checks at the top are unnecessary overhead.
    * **Index Pairing Complexity:** Pairing the $i$-th and $(n - i - 1)$-th indices inward requires careful management of the boundary $n$. If $n$ becomes odd, halving it to $n / 2$ will skip the middle element.
    * **The Odd-Length Fix:** Updating the boundary using `n = (n + 1) / 2` perfectly rounds up odd lengths, ensuring the leftover list is carried over into the next merging round without being dropped.
* **Alternative Pattern (Min-Heap):** Using a Priority Queue to track the head of every list. (Note: Divide and conquer is arguably better as it uses $O(1)$ auxiliary space, whereas the heap takes $O(K)$ space). Also, can pair neighboring elements for sort, push them to a new vector, assign new vector as original vector and proceed as well.
* **Time & Space Complexity:** O(N log K) Time (where N is total nodes, K is number of lists) / O(1) Space.
* **The Struggle & Insights:** Abstracting the two-list merge into a helper function made the problem significantly easier. The true difficulty was visualizing the recursive/iterative reduction of the array. Initially missed the constraint where an odd number of lists left one list entirely unmerged. Solved this mathematically by rounding the interval up with `(n + 1) / 2` at the end of each pass.

### [11] Reverse Nodes in k-Group

* **The Core Pattern:** Segment Isolation + Reversal. Explicitly pinpoint the boundary nodes before attempting any reversal: the node *before* the group, the *head* of the group, the *last node* of the group, and the *head of the next* group.
* **The "Gotcha":**
    * **Variable Naming Hell:** Using generic names like `prev`, `next`, `prevNode`, and `nextNode` simultaneously will cause your mental model to collapse. Use hyper-explicit names (e.g., `prevNodeToCurrentGroup`, `currentGroupHead`) to maintain sanity.
    * **Traversal Exit Condition:** When finding the $k$-th node, the loop condition simply needs to break or return if the traversing pointer hits `nullptr` (meaning there aren't enough nodes left to form a full $k$-group). Overcomplicating it with combined index bounds and null checks (like `i < k && !lastNode`) leads to off-by-one errors.
    * **The Next Loop Update:** After reversing and reconnecting a group, you must advance your "previous node" pointer for the next iteration. It must be updated to point to the *original* head of the current group (which has now become the tail of the reversed group). A common mistake is accidentally setting it to `nextGroupHead`.
* **Time & Space Complexity:** O(N) Time / O(1) Space.
* **The Struggle & Insights:** Even having solved this twice four months prior, it still took an hour to visualize and polish. The breakthrough came from stepping back from the messy variable soup and writing a strict blueprint in the comments before coding:
    * **Nodes to track:**
        1. Previous Node to current group (`prevNodeToCurrentGroup`)
        2. Current group's head (`currentGroupHead`)
        3. Last Node of current group / Reverse Head (`lastNode` / `revHead`)
        4. Next Group's head (`nextGroupHead`)
    * **Links to update (in exact order):**
        1. Track next group's head and sever the last node of the current group.
        2. Attach `prevNodeToCurrentGroup->next` to the newly reversed head.
        3. Attach `currentGroupHead->next` (which is now the tail) to `nextGroupHead`.
        4. Update `prevNodeToCurrentGroup = currentGroupHead` before the loop ends to set up the next iteration.

### [12] Reverse Linked List II

* **The Core Pattern:** Bounded Reversal + Segment Isolation. Similar to reversing in k-groups, you must isolate the sub-list by pinpointing the node immediately *before* the start (`left`) and the node immediately *after* the end (`right`), using a dummy node to handle edge cases where `left = 1`.
* **The "Gotcha":**
    * **Traversal Offsets:** To land exactly on the node *before* the reversal group, you must start at the `dummy` node and traverse exactly `left - 1` steps. 
    * **Relative vs. Absolute Stepping:** A major blunder is taking `right` steps to find the end of the group instead of `right - left` steps. 
    * **Starting Point for the End Node:** When traversing those `right - left` steps to find the last node of the sub-list, you must begin the traversal from the *actual reversal head* (the first node of the target group), not from the node *before* the group.
* **Time & Space Complexity:** O(N) Time / O(1) Space.
* **The Struggle & Insights:** The problem shares the exact same DNA as *Reverse Nodes in k-Group*. The sequence of operations must be strict and explicit: 
    1. Traverse to find the node before the target group (`prevNode`).
    2. Traverse `right - left` steps from the group's head to find the group's tail.
    3. Track the next group's head (the node after the tail) and sever the target group's tail.
    4. Reverse the isolated target group.
    5. Reconnect the boundaries: link `prevNode->next` to the new reversed head (formerly the tail), and link the old head (which is now the tail of the reversed section) to the next group's head.