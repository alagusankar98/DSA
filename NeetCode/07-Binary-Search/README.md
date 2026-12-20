# Binary Search - Topic Guide

## 1. Core Fundamentals

Binary Search is the ultimate $O(\log N)$ optimization pattern. It strictly requires a **sorted** search space (or a space that exhibits a monotonic boolean property, like "False, False, True, True").

### The Standard Template
The safest and most universal Binary Search skeleton prevents infinite loops and integer overflows:
```cpp
int left = 0;
int right = static_cast<int>(nums.size()) - 1;

while (left <= right) {
    // PREVENTS INTEGER OVERFLOW! Do NOT use (left + right) / 2
    int mid = left + (right - left) / 2;
    
    if (nums[mid] == target) {
        return mid; // Found it
    } else if (nums[mid] < target) {
        left = mid + 1; // Discard left half
    } else {
        right = mid - 1; // Discard right half
    }
}
return -1; // Not found
```

### The Convergence Rule (how to set up any closed-interval search)
Every closed-interval search (`left <= right`, `mid ± 1`) is built in five steps. Get them in order and the `if`, the pointer moves and the return value all follow; skip one and the search silently answers a different question.

**1. The predicate (the "variant").** A yes/no question asked about **one index**: `P(i)`. It looks at `nums[i]` (or at `i` itself, when the "array" is a range of answers, like Koko's speeds) and nothing else: no neighbours, no pointers. Apply it to every index and the array becomes a row of T/F.
```
nums:  1  3  4  6  7  9        question: "first value >= 6"
P(i) = nums[i] >= 6
P:     F  F  F  T  T  T
```
The loop never computes the whole row; it samples it at `mid`. **Writing the row out for a 5-element input is the setup step**, before any code.

**2. The row must be monotonic: one block, then the other.** `F…F T…T` or `T…T F…F`, at most one switch point. **A single solid block (`F F F F`) is still monotonic**: it has zero switches and just means one group is **empty**, so the boundary sits at an end of the array. It isn't a failed predicate. Binary search looks at one cell and throws away a whole half on the strength of it: seeing F at `mid` in an `F…F T…T` row means "everything left of `mid` is F too", which is only true if the row never switches back. A second switch means a discarded half may hold the answer, and the loop converges somewhere meaningless.
* **Measured break:** Find Minimum with `P = nums[i] < nums[n-1]` (`<` instead of `<=`). The last element compares with itself and comes out F, so `[3,4,5,1,2]` gives `F F F T F`: not monotonic. Over every rotation of sizes 1–6 it fails exactly when the minimum is the last element (`[2,3,4,1]` → `F F F F`): the only T was the answer itself, P erased it, and `left` runs to `n`, out of bounds. With `<=` the last cell is always T, so the row is `F…F T…T` for every rotation.
* **The test:** walk the row left to right; if T/F flips more than once on any input, change P.

**3. Where the pointers move: each pointer jumps over its own group only.** Call the first block the *left group* and the second the *right group*. `left` only ever jumps over left-group cells, `right` only over right-group cells:
```
if (mid is in the left group) left = mid + 1;   // the answer boundary is to the right
else                          right = mid - 1;  // mid is right-group: the boundary is here or to the left
```
Whether the left group is the Ts or the Fs depends on how P was phrased; it doesn't matter. Find which value the left group has in your row, and that's the branch that moves `left`. Getting this backwards (moving `left` past a right-group cell) throws the boundary away on the first step: `[4,5,1,2,3]`, `P = nums[i] <= 3` (`F F T T T`), with T moving `left`, jumps `left` over index 2, the minimum, and returns 3.

**4. Where they land.** Always the same place, whatever the input:
```
P:     F  F  F  T  T  T
             ↑  ↑
         right  left
```
* **`left` ends on the first cell of the right group; `right` ends on the last cell of the left group; `left == right + 1`.**
* **Why:** `left` only passes a cell after seeing it's left-group, and `right` only after seeing it's right-group. So everything before `left` is known left-group and everything after `right` is known right-group. The loop runs until no cell is unknown, so they cross by exactly one, on the switch point.
* **Trace** (the row above, `P = nums[i] >= 6`, F = left group):

| left | right | mid | nums[mid] | P | Move |
| ---- | ---- | ---- | ---- | ---- | ---- |
| 0 | 5 | 2 | 4 | F | left = 3 |
| 3 | 5 | 4 | 7 | T | right = 3 |
| 3 | 3 | 3 | 6 | T | right = 2 |

  Ends `left = 3` (value 6, the first T), `right = 2` (value 4, the last F).

**5. Read the answer off the pointer that lands on it.** Want the first cell of the second block? `left`. The last cell of the first block? `right`. And return what the problem asks for: the index, or `nums[pointer]`.
* **The bounds caveat:** if the whole row is left-group, `left` ends at `hi + 1`; if it's all right-group, `right` ends at `lo − 1`. **A pointer used after the loop gets bounds-checked before it indexes anything**, unless P guarantees **the group it lands in is never empty**. Find Minimum's `P = nums[i] > nums[n-1]` does: the last cell is always F, so the F group always exists and `left` (its first cell) is always a real index. The T group *can* be empty (an unrotated array gives `F F F F`), and that's fine: `left` stays at 0, the minimum. With `>=` the last cell lands in the T group instead: `[3,4,5,1,2]` gives `T T T F T` (two switches), and `[11,13,15,17]` gives `F F F T`, the wrong way round for a search where T moves `left`, so `right` ran to −1 and `nums[right]` read out of bounds.
* **The `==` case decides the split.** Putting equality in the left or right group moves the switch point by one (Koko: `hours <= h` vs `hours < h` returns 4 vs 6). Decide it in step 1, on purpose.

| Problem | Left group (`left` jumps it) | Right group (`right` jumps it) | Answer |
| ---- | ---- | ---- | ---- |
| [1] Binary Search, target missing | `nums[mid] < target` | `nums[mid] >= target` | `left` = insertion point |
| [2] Search a 2D Matrix (row pass) | `matrix[mid][0] < target` (`==` is a hit) | `matrix[mid][0] > target` | `right` = the row, if `right >= 0` |
| [3] Koko Eating Bananas | `hours(mid) > h` (too slow) | `hours(mid) <= h` (works) | `left` = slowest speed that works |
| [4] Find Minimum in Rotated Sorted Array | `nums[mid] > nums[n-1]` (rotated-off high part) | `nums[mid] <= nums[n-1]` | `nums[left]`, never out of range (`n-1` is always right-group) |

### Choosing P: draw the arrow (one template, one decision)
Choosing a comparison by trying `<`, `<=`, `>`, `>=` in turn and checking each row is slow and error-prone: four candidates, two inputs, and a pointer to pick afterwards. Fix the template instead, so the comparison is the **only** thing left to decide:
```
if (P(mid)) right = mid - 1; else left = mid + 1;   // never changes
return left;                                         // never changes: left lands on the first T
```
Then build P with a pen, from a tiny example:
1. **Find the answer by eye and put an arrow on it.**
2. **Mark the arrow cell and everything to its right T, everything to its left F.** That's the row the search must see, `F…F T…T`, drawn before any code.
3. **Find the comparison on `nums[i]` that produces exactly that row**, and check it cell by cell.
4. **Plug it in.** `left` lands on the arrow, because the arrow is the first T.
```
nums:  4  5  1  2  3        Find Minimum: the answer is 1
             ↓
row:   F  F  T  T  T        what do 1, 2, 3 share that 4, 5 don't?  ≤ 3, the last element
P = nums[i] <= nums[n-1]    check: 4 F, 5 F, 1 T, 2 T, 3 T  ✓
```
Two one-cell checks finish it:
* **Is the arrow cell itself T?** This settles `<` vs `<=` (where `==` goes).
* **Is the last cell always T?** Then `left` can never leave the array. If it can't be guaranteed (the answer may not exist), check `left < n` before indexing.

| Problem | Arrow on | Row | P | Last cell always T? |
| ---- | ---- | ---- | ---- | ---- |
| [1] Binary Search, target 5 in `1 3 5 7 9` | the 5 | `F F T T T` | `nums[i] >= target` | no: check `left < n && nums[left] == target` |
| [3] Koko, `[3,6,7,11]`, h = 8 | speed 4 (of 1…11) | `F F F T … T` | `hours(speed) <= h` | yes: the max pile always works |
| [4] Find Minimum | the minimum | `F F T T T` | `nums[i] <= nums[n-1]` | yes: `last <= last`. With `<` it's F, the out-of-bounds bug |

**"The last X" questions** (last timestamp ≤ query, last row starting ≤ target): put the arrow on the cell **just after** the answer, the first one past it. P = `ts > query` (or `row first > target`), the template runs unchanged, and the answer is `left − 1`, if it's `>= 0`. Time Map, `[1,2,3,5]` at 4: row `F F F T`, `left = 3`, answer index 2 (timestamp 3). At 0: all T, `left − 1 = −1`, so return `""`.

### The C++ STL Mastery (`<algorithm>`)
As a Systems Engineer, you must know that C++ provides natively optimized Binary Search functions. If a problem is a trivial binary search, you can often use these. If the problem asks you to *implement* it, knowing these exist proves your STL mastery.
* **`std::binary_search(begin, end, val)`:** Returns a `bool`. Is it there or not?
* **`std::lower_bound(begin, end, val)`:** Returns an iterator to the **first** element that is $\ge$ `val`. (Crucial for finding the start of duplicates).
* **`std::upper_bound(begin, end, val)`:** Returns an iterator to the **first** element that is strictly $>$ `val`.

---

## 2. General Summary / Quick Reference

When tackling Binary Search problems, keep these core variations in mind:

### Variation 1: The Exact Match
The standard template. Search a sorted array for a specific target. `left <= right` with `mid +/- 1` bounds update.

### No Match: Where the Pointers Land
When the exact-match loop (`left <= right`, `mid ± 1`) ends without finding the target, the pointers have **crossed** and sit side by side (`left == right + 1`), with the target in the gap between them:

* `right` = the last element **smaller** than the target (the **left** neighbour). Range `[-1, n - 1]`: it can only fall off the **low** end, so guard `right >= 0`.
* `left` = the first element **bigger** than the target (the **right** neighbour). Range `[0, n]`: it can only fall off the **high** end, so guard `left < n`.

| Target in `[10, 20, 30]` | `right` | `left` |
| --- | --- | --- |
| `5` (before all) | `-1` (nothing smaller) | `0` → 10 |
| `25` (in between) | `1` → 20 | `2` → 30 |
| `35` (past all) | `2` → 30 | `3 = n` (nothing bigger) |

**The names read backwards after the loop:** want the left neighbour ("largest value ≤ target")? Return `right`. Want the right neighbour ("smallest value ≥ target", the insert position)? Return `left`. To choose, test the **in-between** row: the two end cases alone can hide a wrong pointer behind a guard. Used in `[6]`.

### Variation 2: Finding Boundaries (First / Last Occurrence)
Instead of returning immediately when `nums[mid] == target`, you record the index and *keep searching* in the left half (to find the first occurrence) or the right half (to find the last occurrence).

### Variation 3: Search Space on Answers (Meta Binary Search)
The hardest and most common FAANG variation (e.g., Koko Eating Bananas). You aren't searching an array of numbers; you are searching a *range of possible answers* (like "1 to 1000 bananas per hour"). You guess a speed (`mid`), run a verification function, and binary search your guess up or down.

---

## 3. Problem Strategies & Patterns

### [1] Binary Search

* **The Core Pattern:** The Exact Match Template. Establish `left` and `right` boundaries. Calculate `mid`. If `nums[mid]` is too large, discard the right half. If it's too small, discard the left half.
* **The "Gotcha":**
    * **The `<=` Condition:** Using `while (left < right)` is a fatal logic error for finding exact matches. If the target is sitting exactly at the boundary where `left` and `right` converge (or if the array only has 1 element), the loop will break before evaluating it. You *must* use `<=` to evaluate the final remaining index.
    * **The Integer Overflow Trap:** Using `mid = (left + right) / 2` is mathematically correct but fundamentally broken in systems engineering. If `left` and `right` are both extremely large indices (e.g., both $> 1$ Billion), their sum exceeds the 32-bit signed integer limit (`2.14 Billion`), overflowing into a negative number and instantly segfaulting your array lookup. Always use `left + (right - left) / 2`.
    * **Directional Awareness:** Do not blindly memorize `right = mid - 1`. That only works for an ascending array. If the array is strictly descending, a number *exceeding* the target means the target is further right, requiring `left = mid + 1`. Always anchor your logic to the sort direction.
* **Time & Space Complexity:** $O(\log N)$ Time / $O(1)$ Space.
* **The Struggle & Insights:**
    * **Visualization:** Taking the time to visualize the search space halving was critical. It makes the bounds logic (`mid - 1` vs `mid + 1`) intuitive rather than just memorized syntax.
    * **Systems-Level Math:** Learned the integer overflow trick exactly as documented in the core fundamentals. It is one of the most commonly tested "hidden" traps in FAANG interviews.

### [2] Search a 2D Matrix

* **The Core Pattern:** Binary Search Expansion. You can approach this in two ways: 
    1. **Two-Pass:** Run a binary search on the first column to locate the exact row (`matrix[mid][0] <= target && target <= matrix[mid][cols-1]`). Once the row is found, run a standard binary search on that specific row.
    2. **Simulated 1D:** Treat the total elements as `M * N`. Run a standard binary search from `0` to `total - 1`, converting `mid` back into 2D coordinates on the fly.
* **The "Gotcha":**
    * **The Empty Trap:** Checking `!matrix.empty()` isn't enough. You must also check `!matrix[0].empty()` before reading `matrix[mid][0]`.
    * **The 1D Coordinate Math:** `row = mid / cols` and `col = mid % cols`. Why doesn't the total number of `rows` matter in this calculation? Because `cols` represents the physical width of one chunk. Dividing by width tells you how many full chunks (rows) you've bypassed. Modulo tells you your exact offset within the current chunk.
    * **Multiplication Overflow:** If using the 1D approach, `int total = rows * cols` can instantly overflow if the matrix is large. You must cast it: `int64_t total = static_cast<int64_t>(rows) * cols;`.
    * **The Hardware Reality (ALU Costs):** The Simulated 1D approach looks cleaner on paper, but the **Two-Pass approach is actually faster**. Why? The 1D approach forces the CPU to execute integer division (`/`) and modulo (`%`) on *every single iteration* of the loop. Division is incredibly expensive for the ALU compared to the simple pointer math/comparisons used in the Two-Pass approach.
    * **The "Contiguous" Trap:** You cannot use raw pointer arithmetic to jump between rows in a `std::vector<std::vector<int>>`. Unlike a flat C-style array `int[5][5]`, a vector of vectors is an array of pointers to scattered heap allocations.
* **Time & Space Complexity:** $O(\log(M \times N))$ Time / $O(1)$ Space.
* **The Struggle & Insights:**
    * **Logic Fumbles:** Initially flipped the `>=` and `<=` logic when searching for the row bounding box.
    * **Mathematical Visualizations:** Spent time mapping out `mid / cols` by hand to finally trust the math. Realizing that the number of rows only dictates the *maximum* possible `mid`, but has zero impact on extracting coordinates from a given `mid`, was a massive lightbulb moment.
    * **Re-solve (Dec 2026):** Ran the row search to the end instead of the bounding-box check and took `right` (last row whose first value is below the target) as the row. Cleaner, but `[[5]]` with target `3` ends with `right = -1` and reads `matrix[-1]` (ASan heap-buffer-overflow). One guard, `if (right < 0) return false;`, fixed it. See *The Convergence Rule* in §1.

### [3] Koko Eating Bananas

* **The Core Pattern:** Binary Search on Answers (Boundary Finding). Instead of searching a physical array, your search space is a range of *potential answers*: from `1` (minimum possible speed) to `max(piles)` (maximum useful speed). The validation function checks if a speed allows finishing within `h` hours. Because speed linearly correlates with time, the validation array maps out monotonically: `[False, False, True, True, True]`. You want the *first* `True`.
* **The "Gotcha":**
    * **Integer Ceiling Math:** Using `(pile / mid) + ((pile % mid == 0) ? 0 : 1)` relies on modulo and branching. Using `std::ceil((double)pile / mid)` requires expensive floating-point conversions. The FAANG systems standard for integer ceiling is **`(pile + mid - 1) / mid`**. This achieves a perfect ceiling using pure, branchless integer math.
    * **The `std::max_element` Trap:** `std::max()` only compares two values. For a vector, you must use `std::max_element(piles.begin(), piles.end())`. But crucially, this returns an *iterator*. You must dereference it `*std::max_element(...)` to get the value, which means you **must** ensure `!piles.empty()` first, otherwise you dereference `.end()` and trigger a Segfault (Undefined Behavior).
    * **Summation Overflow:** Target `h` is an `int`, but the *sum* of the hours taken at speed `1` on a massive array of piles will easily exceed 2.14 Billion. You must use `int64_t` or `uint64_t` for your running total of hours inside the validation function.
* **Time & Space Complexity:** $O(N \log M)$ Time (where $N$ is piles size, $M$ is max pile size) / $O(1)$ Space.
* **The Struggle & Insights:**
    * **Why `return left;` works:** It feels much safer to track `minH = min(minH, mid)` inside the `hours <= h` block. But let's prove why `return left;` is perfectly safe:
        1. We only move `left = mid + 1` when the speed is **invalid** (`False`). Therefore, `left` can never settle on an invalid answer.
        2. We only move `right = mid - 1` when the speed is **valid** (`True`). We are aggressively squeezing the right boundary down to find a smaller valid answer.
        3. When the loop finally breaks (`left > right`), `right` has squeezed past the valid boundary and is resting on the last `False`. `left` has just pushed past the invalid boundary and is resting exactly on the very first `True`. 
        4. Thus, when the loop ends, `left` is mathematically guaranteed to be pointing at the minimum valid speed. Trusting `left` here is the ultimate mark of binary search mastery.
    * **Re-solve (Dec 2026), five bugs before passing:**
        1. **Early exit on `hours == h`.** Many speeds can hit exactly `h`: `[3,6,7,11]`, `h = 8` takes 8 hours at both speed 4 and 5. Returning on `==` gave 5, not 4. There are only two outcomes: works (go left) or too slow (go right).
        2. **Returned `right`**, which is the last too-slow speed.
        3. **Ceiling `(b + k) / k`** overcounts whenever `k` divides `b` (pile 3 at speed 3 → 2 hours instead of 1).
        4. **`left = 0`**: `piles = [1]`, `h = 10` makes the first `mid` 0, a divide by zero. The range starts at the smallest legal answer, 1.
        5. **`int` hours**: overflowed at 10⁴ piles × 10⁹.
    * **Why `< h` instead of `<= h` fails:** "works" means finishing *within* `h`, so speeds landing on exactly `h` are valid. With `<` they count as too slow and the search skips them: `[3,6,7,11]`, `h = 8` returns 6 (7 hours) instead of 4. Changing the comparison moves the True/False split (see *The Convergence Rule* in §1).

### [4] Find Minimum in Rotated Sorted Array

* **The Core Pattern:** Binary Search on Rotated Arrays. The goal is to find the "pivot" (the minimum element) by constantly comparing `nums[mid]` against `nums[right]` to determine which half is perfectly sorted and which half contains the anomaly.
* **Addressing The Core Doubts:**
    * **Direction & Duplicates:** Standard FAANG problems implicitly assume an *ascending* array that was rotated *clockwise*. (Anti-clockwise rotation by $K$ is mathematically identical to clockwise rotation by $N-K$, so the algorithm is the exact same). Standard versions also assume *unique* elements. If there are duplicates (e.g., `[3, 1, 3, 3]`), you can't tell which half is sorted, and the $O(\log N)$ guarantee collapses into $O(N)$.
    * **The "Sorted Segment" Rule (`nums[left] < nums[right]`):** Why is `left` automatically the minimum if this is true? Because a rotated array only has exactly *one* drop-off point. If `nums[left] < nums[right]`, it proves the drop-off point is *not* inside this segment. The segment is perfectly increasing, meaning the leftmost element is mathematically guaranteed to be the smallest.
    * **The Two Ramps (the picture behind both moves):** A rotated array is a high ramp followed by a low ramp, and every value on the high one is bigger than every value on the low one. While the window isn't sorted, `nums[right]` is always on the low ramp, and the minimum is the low ramp's **first** cell.

      ```
      [3, 4, 5, 6, 7, 1, 2]

                   7
                6
             5
          4
       3
                         2
                      1
       |--- high ---| |low|
      ```

      So comparing `nums[mid]` with `nums[right]` asks one question: **which ramp is `mid` on?**

      | Comparison | `mid` is on | The minimum is | Move |
      | --- | --- | --- | --- |
      | `nums[mid] > nums[right]` | the high ramp | ahead of `mid`, never `mid` itself | `left = mid + 1` |
      | `nums[mid] <= nums[right]` | the low ramp | behind `mid`, **or `mid` itself** | `right = mid` |

      * **Why the whole left half goes, not just `mid`:** left of a high-ramp cell there is only more high ramp, all of it bigger than `nums[right]`.
      * **Why `mid` stays in the other case:** on the low ramp, the cells *after* `mid` are ruled out because `mid` is smaller than them, but nothing has ruled out `mid`: `[5, 1, 3]` with `right = mid - 1` throws away the 1 and returns 5.
    * **Asymmetric Bounds (`right = mid` vs `left = mid + 1`):** 
        * When `nums[mid] > nums[right]`, you *know* the pivot is to the right. But could `mid` itself be the minimum? **No**, because it is strictly greater than `nums[right]`. Since `mid` is impossible, you safely skip it: `left = mid + 1`.
        * When `nums[mid] < nums[right]`, the right half is sorted, so the pivot is to the left. But could `mid` itself be the minimum? **Yes!** If you just dropped into the sorted half, `mid` might be the start of it. Because `mid` is a valid candidate, you *cannot* discard it: `right = mid`.
        * *The Ghost Equality (`<` vs `<=`):* If you use `if (nums[mid] < nums[right])` and catch the rest with `else`, your `else` block technically catches `>=`. Why does this work without explicitly checking `>`? Because the `=` condition is mathematically impossible. Since all elements are unique, `nums[mid]` only equals `nums[right]` if `mid == right`. However, because integer division `mid = left + (right - left) / 2` always rounds down, and `left` is strictly less than `right` (enforced by the early return guard), `mid` will **never** equal `right`. Thus, the `else` block acts purely on `nums[mid] > nums[right]`.
        * *The Early Return Guard (`nums[left] <= nums[right]`):* If you use a `while (left <= right)` loop, checking if the current boundary is perfectly sorted *before* calculating `mid` is a massive optimization. If `nums[left] <= nums[right]`, you instantly `return nums[left];`. Not only does this save iterations by exiting the moment a sorted segment is found, but it completely nullifies the `left == right` infinite loop trap. When the pointers converge, `nums[left] <= nums[left]` is guaranteed to be true, safely returning the answer before `mid` is even calculated.
* **The "Gotcha":**
    * **The Empty Trap:** Failing to check `!nums.empty()` at the very beginning is lethal. If the array is empty, setting `right = nums.size() - 1` causes an unsigned integer underflow. `size_t` flips to `18,446,744,073,709,551,615`, instantly throwing you into an infinite loop or Segfault.
* **Time & Space Complexity:** $O(\log N)$ Time / $O(1)$ Space.
* **The Struggle & Insights:**
    * **The Convergence Rule:** Setting the loop to `while (left < right)` instead of `<=` is required here. Because we assign `right = mid`, using `<=` would cause an infinite loop when `left == right`. The search logically stops when the two pointers collapse onto the single minimum element.
    * **Re-solve (Dec 2026), a simpler version via the Convergence Rule (§1):** Compare `nums[mid]` against the **fixed last element**, not the moving `nums[right]`. Every element of the rotated-off high part is `> last`; every element of the sorted low part is `<= last`. So `P = nums[mid] > last` is T…T F…F, the standard `left <= right` / `mid ± 1` template applies unchanged, and the first F (`nums[left]`) is the minimum. No early-return guard, no `right = mid`, no special case for an unrotated array (all F → `left = 0`).
        * **The first attempt's two bugs:** comparing against the moving `nums[right]` with `right = mid - 1` threw away the minimum when it sat at `mid` (`[4,5,1,2,3]` → 4), and `>=` when `mid == right` pushed `left` past the end (`[1]` → reads `nums[1]`, ASan heap-buffer-overflow). A predicate measured against a moving bound is not monotonic.
        * **Measured (n = 5000, 320k calls, `-O2`):** fixed-compare version 1.99 ms vs 2.41 ms for the early-return version. The per-iteration `nums[left] <= nums[right]` check costs more than the iterations it saves, so "massive optimization" above doesn't hold up.

### [5] Search in Rotated Sorted Array

* **The Core Pattern:** Segment Identification. You cannot run standard binary search directly on a rotated array. However, every time you calculate `mid`, **at least one half of the array is guaranteed to be perfectly sorted**.
    1. Identify the sorted half (e.g., if `nums[left] <= nums[mid]`, the left half is sorted).
    2. Ask: "Is the target mathematically inside this sorted boundary?" (e.g., `target >= nums[left] && target < nums[mid]`).
    3. If yes, it is guaranteed to be in that half. Discard the unsorted half.
    4. If no, it *must* be in the unsorted half. Discard the sorted half.
* **The "Gotcha":**
    * **The Nested Binary Search Trap:** A common beginner instinct is to identify the sorted half and immediately launch a *new, separate* standard binary search function on it. This causes messy code duplication. Simply adjusting your `left` and `right` pointers lets the main loop naturally converge without any helper functions.
    * **The 2-Element Infinite Loop:** If your first check is `if (nums[mid] == target) return mid;` and it fails, you **must** strictly exclude `mid` from your next boundaries (`left = mid + 1` or `right = mid - 1`). If you mistakenly do `right = mid`, the moment your search space drops to 2 elements (`left - right == 1`), `mid` will repeatedly equal `left`, it won't equal the target, `right` will become `mid`, and the pointers will never change. Infinite loop.
* **Time & Space Complexity:** $O(\log N)$ Time / $O(1)$ Space.
* **The Struggle & Insights:**
    * **Blind vs Informed Search:** Learned a profound binary search rule: You cannot make any mathematical assumptions about an unsorted array, but you *can* use a sorted half to completely rule out possibilities. Finding the sorted half first is the key that unlocks the problem.

### [6] Time Based Key-Value Store

* **The Core Pattern:** Data Design + Binary Search for "Floor". The data structure is an `unordered_map<string, vector<pair<int, string>>>`. Because the problem guarantees that timestamps are always added in strictly increasing order, every `vector` is naturally sorted just by calling `.emplace_back()`. This allows you to run $O(\log N)$ binary searches on the values.
* **The Mathematical Partition (`left` vs `right`):** 
    * When searching for a timestamp that isn't exactly in the array, you want the largest timestamp that is `< target`.
    * A common instinct is to create a variable like `closestValidIndex` and record `mid` every time you move right (`left = mid + 1`). This is safe, but fundamentally unnecessary.
    * In a standard `while(left <= right)` loop, `left` constantly hunts for invalid (too large) numbers by moving right, and `right` constantly hunts for valid (too small) numbers by moving left.
    * The exact moment the loop breaks (`left > right`), the pointers cross paths and perfectly partition the array. `left` will mathematically *always* land on the first element `> target`. `right` will mathematically *always* land on the last element `< target`. Thus, you can just return `array[right].second`. The algorithm's constraints force `right` into the exact position you want.
* **The "Gotcha":**
    * **Early Exit Optimizations:** You can completely bypass the $O(\log N)$ binary search with $O(1)$ bounds checks. If `timestamp < array.front().first`, it's before any records existed (`return ""`). If `timestamp >= array.back().first`, it's after the latest record (`return array.back().second`). While `right` would naturally point to `.back()` anyway, the early exit saves ALU cycles.
    * **Naming Conventions:** Avoid complex names like `personMoodMap_`. In a systems environment, simple and generic names like `data_` or `store_` are preferred for scalable data structures.
* **Time & Space Complexity:** `set()` is $O(1)$ Time. `get()` is $O(\log N)$ Time. Space is $O(N)$.
* **The Struggle & Insights:**
    * **Pointer Confidence:** Initially struggled to figure out how to catch the "closest" value if an exact match wasn't found. Doing the micro-execution trace by hand proved that the `right` pointer flawlessly tracks the floor boundary. Trusting the math of the crossover state is a massive milestone in binary search mastery.

### [7] Median of Two Sorted Arrays

> **Read this first (the one-paragraph summary):** You are *not* binary searching for a number. You are binary searching for a **cut**. Draw a vertical line through *both* arrays so that everything to the left of both lines forms the exact *first half* of the merged array. Because both arrays are already sorted, you never build the merged array — you just hunt for the correct cut position, and the median falls out of the **four elements physically touching the two cut lines**. This is the hardest problem in the Neetcode 150; it breaks almost everyone on the first pass. If it feels murky, that is normal.

* **The Core Pattern:** Binary Search on the **Partition** (not on a value). Run the search on the *smaller* array only, and let the larger array's cut be mathematically forced by it.

#### The Whole Algorithm as Six Questions (rewritten on the Dec 2026 re-solve)
The sections below explain each piece in depth. This is the path through them, in the order the code runs, on one example: `A = [8, 10, 12, 14]`, `B = [1, 2, 3, 4, 5, 6, 7, 9, 11, 13]` (merged: `1 … 14`, median `7.5`).

1. **What are we building?** A **left half that holds the smallest `combinedHalf` numbers** of the merged array. The right half then holds the biggest ones, and the median sits at the wall between them. Only *which* numbers are in each half matters, not their order inside it, so nothing is ever merged or sorted.
2. **Why `combinedHalf = (n1 + n2 + 1) / 2`?** For an even total it's exactly half (the `+1` is truncated away); for an odd total the left half takes the extra element. That way the odd-case median is always *the biggest number on the left*, with no case split (details: *The `+1`* below). Here: `(4 + 10 + 1) / 2 = 7`.
3. **What gets binary searched, and why `rightA = n1`?** One number: `sectionA`, **how many** of A's elements go to the left half. It's a count, not an index, so it runs from `0` (A gives nothing) to `n1` (A gives everything): `n1 + 1` possible cuts, hence the range `[0, n1]` and `rightA = n1`. B's count is then forced: `sectionB = combinedHalf - sectionA`. Searching the smaller array keeps `sectionB` between `0` and `n2`.
4. **Where are the min and max?** At the walls. Each array is sorted, so the biggest of A's left part is its **last element before the wall**, `nums1[sectionA - 1]`, and the smallest of A's right part is its **first element after the wall**, `nums1[sectionA]`. Same for B. A count of `0` means no left part (use `-∞`); a count equal to the size means no right part (use `+∞`). The guard is `sectionA > 0`, **not `> 1`**: a count of 1 is one real element, `nums1[0]` (writing `> 1` failed 43% of random cases on the re-solve).
   ```
   sectionA = 2:   A:  8  10 | 12  14          B:  1  2  3  4  5 | 6  7  9  11  13
                          ↑    ↑                               ↑   ↑
                   maxLeftA=10  minRightA=12             maxLeftB=5  minRightB=6
   ```
5. **How do we verify the left half really holds the smallest numbers?** Every left number must be ≤ every right number. Of the four pairs, sorting already settles two (A-left ≤ A-right, B-left ≤ B-right); only the **two cross pairs** need checking: `maxLeftA <= minRightB` and `maxLeftB <= minRightA`. Both must allow **equality** (`<=`): with `[1]` + `[1]`, the only valid cut has a `1` on each side of the wall, and `<` would reject it. Here: `10 <= 6` fails.
6. **How does the cut move?** The failed check names the array that gave too much. The left half's size is fixed, so giving fewer from A automatically takes more from B (the seesaw).

   | Failed check | Meaning | Move |
   | ---- | ---- | ---- |
   | `maxLeftA > minRightB` | A put a number on the left that's bigger than one B kept on the right | A gives fewer: `rightA = sectionA - 1` |
   | `maxLeftB > minRightA` | B put a number on the left that's bigger than one A kept on the right | A gives more: `leftA = sectionA + 1` |

   **Both checks can never fail together:** that would chain to `maxLeftA > minRightB ≥ maxLeftB > minRightA ≥ maxLeftA`, a number bigger than itself. So the move condition can be written `>` or `>=` (measured: identical), but the validity check must stay `<=`.

   Here: `10 > 6`, so A gives fewer → range `[0, 1]` → `sectionA = 0`, `sectionB = 7`: A gives nothing (`maxLeftA = -∞`, `minRightA = 8`), B gives `1 … 7` (`maxLeftB = 7`, `minRightB = 9`). Checks: `-∞ <= 9` ✓, `7 <= 8` ✓, valid. Even total, so `(max(-∞, 7) + min(8, 9)) / 2.0 = 7.5`.

   The other direction, on `A = [1, 2]`, `B = [3, 4, 5]` (`combinedHalf = 3`): `sectionA = 1` puts `4` from B on the left while A keeps `2` on the right, so `4 <= 2` fails and A gives more → `sectionA = 2`: `2 <= 4` ✓, `3 <= +∞` ✓, odd total, median `max(2, 3) = 3`.

#### The Mental Model (build this before touching code)
Imagine both arrays merged and sorted into one line, then a wall dropped down the exact middle:
* **The Left Bag** = everything left of the wall. **The Right Bag** = everything right of it.
* The median lives *at the wall*. For it to be the true median, two things must hold:
    1. **Size:** the Left Bag holds exactly half the elements (or one extra when the total is odd).
    2. **Order:** *everything* in the Left Bag ≤ *everything* in the Right Bag.
* **The Left Bag is built from `Left A` + `Left B`.** That is the only combination that matters. If the total is odd, the single biggest number in that bag *is* the median — you never look at the Right side at all.
* **The Right side is only a tripwire.** Sorting already guarantees `Left A ≤ Right A` and `Left B ≤ Right B` inside each array. The one thing we *don't* get for free is how `Left A` compares to `Right B` (and vice-versa). So the Right side exists purely as an alarm system to prove the Left Bag is valid.

#### The Cut is a Wall, Not an Element (the #1 source of bugs)
`sectionA` is **the count of elements Array A contributes to the Left Bag**, not an index into A.
* If `sectionA == 2`, then A donates `nums1[0]` and `nums1[1]` to the Left Bag.
* Therefore the boundary elements are:
    * **Left max of A** = `nums1[sectionA - 1]` (the last element *before* the wall)
    * **Right min of A** = `nums1[sectionA]` (the first element *after* the wall)
* The two arrays are a **seesaw**: the Left Bag's total size is fixed, so once A's contribution is chosen, B's is forced: `sectionB = totalHalf - sectionA`.

#### The `+1` in `totalHalf = (n1 + n2 + 1) / 2`
This single offset lets one formula handle both parities via C++ truncating division:
* **Even total** (e.g. 8): `(8 + 1) / 2 = 4`. The `+1` is eaten by truncation → both sides get exactly half.
* **Odd total** (e.g. 9): `(9 + 1) / 2 = 5`. The Left Bag is forced to take the **extra** element.
* **The payoff:** when odd, the median is simply `max(leftMax)` — no branching on which side the middle landed. Without the `+1`, the extra element lands on the Right side and you'd need separate pointer math for odd vs even.

#### The Four Boundaries + Virtual Infinity
The wall can legally fall *outside* an array (A contributes nothing, or everything). Reading `nums1[sectionA - 1]` when `sectionA == 0` is `nums1[-1]` → segfault; reading `nums1[sectionA]` when `sectionA == n1` reads past the end → segfault. The fix is to treat a missing left side as `-∞` and a missing right side as `+∞`, which *always* pass the ≤ comparisons harmlessly:
```cpp
int maxLeftA  = (sectionA > 0)  ? nums1[sectionA - 1] : std::numeric_limits<int>::min();
int maxLeftB  = (sectionB > 0)  ? nums2[sectionB - 1] : std::numeric_limits<int>::min();
int minRightA = (sectionA < n1) ? nums1[sectionA]     : std::numeric_limits<int>::max();
int minRightB = (sectionB < n2) ? nums2[sectionB]     : std::numeric_limits<int>::max();
```

#### The Tripwire + Pointer Updates
Only the **two** cross-array pairs need checking (the in-array order is free from sorting):
```cpp
if (maxLeftA <= minRightB && maxLeftB <= minRightA) {
    // PERFECT CUT. Left Bag is valid → compute median and return.
    if ((n1 + n2) % 2 != 0)
        return std::max(maxLeftA, maxLeftB);                                    // odd: biggest in Left Bag
    return (std::max(maxLeftA, maxLeftB) + std::min(minRightA, minRightB)) / 2.0; // even: average across the wall
} else if (maxLeftA > minRightB) {
    // A donated a number too big for the Left Bag → shrink A's contribution.
    rightA = sectionA - 1;
} else {
    // B spilled a big number into the Left Bag → A must contribute more.
    leftA = sectionA + 1;
}
```
Why the median needs *only* these four values: every other element in the Left Bag sits *behind* its champion (`maxLeftA` or `maxLeftB`) and every element in the Right Bag sits *ahead* of its champion. The number at the dead center of the universe can only be one of the four elements kissing the wall.

* **The "Gotcha":**
    * **Search bounds are `[0, n1]`, NOT `[0, n1 - 1]`.** The cut is a *count*, and A can legally contribute **all** `n1` of its elements to the Left Bag. Initialize `int rightA = n1;` (not `n1 - 1`). Capping at `n1 - 1` blocks the "A gives everything" scenario, which forces `sectionB` to demand more elements than B physically has, and the math collapses. *(This was the final one-line bug — everything else was correct.)*
    * **The left guards are `> 0`, not `> 1` (re-solve, Dec 2026).** A section is a count, so the left side is empty only at 0. With `> 1`, a count of 1 (one real element) was read as `-∞`: `[1]` + `[2, 3]` returned `INT_MIN`, and 43% of random cases were wrong.
    * **The Cut ≠ Element index.** Left boundary is `section - 1`, right boundary is `section`. Assuming the left half "includes `sectionA` itself" (using `nums[sectionA]` for the left max and `nums[sectionA + 1]` for the right min) misaligns the entire partition and leaves a gap.
    * **The Copy-Paste Index Bug:** When writing the four boundaries, it is fatally easy to write `minRightSectionB = nums1[...]` instead of `nums2[...]`. If B is the larger array, that reads out of bounds instantly. Every A-boundary indexes `nums1`; every B-boundary indexes `nums2`.
    * **Always search the smaller array:** Start with `if (nums1.size() > nums2.size()) return findMedianSortedArrays(nums2, nums1);`. This guarantees `sectionB = totalHalf - sectionA` never goes negative and pins the complexity to `O(log(min(m, n)))`.
    * **The `2.0` (not `2`) Trap:** In the even case, divide by `2.0` (and `static_cast<double>` the sum first) or integer division silently truncates your median.
    * **Defensive `> 0` / `< n` over `== 0` / `== size`:** Using range guards instead of strict equality means that even if a pointer ever drifted out of range from an upstream bug, the ternary gracefully falls back to the infinity sentinel instead of slipping past an `==` check into invalid memory.
* **Time & Space Complexity:** $O(\log(\min(m, n)))$ Time / $O(1)$ Space. (The recursion swap is a single tail call, not real recursion depth.)
* **The Brute-Force Detour (and why it's a failure here):** The instinct is to half-merge: walk both arrays up to `(m + n) / 2`, always advancing the pointer at the smaller value. The trap is trying to *reverse-engineer* the median from the pointer positions after the loop — the pointers point at the *future* candidates, not the values you just consumed, so `idx - 1` needs a messy web of "which array supplied the last element" checks (worse when one array is exhausted). **The fix is to decouple data from pointers:** carry two explicit value variables, `prevVal` and `currVal`, shifting `currVal → prevVal` and reassigning `currVal` each step. Then odd → `currVal`, even → `(prevVal + currVal) / 2.0`, and you never look at the pointers. But this is $O(m + n)$ — the problem *mandates* $O(\log(m + n))$, so brute force is an automatic interview failure. Worth coding once to feel the pointer-vs-value distinction, then discard.
* **The Struggle & Insights:**
    * **Three days on the wall.** Dragged this one across three sessions. The murk was never the code — it was refusing to accept that the four boundary elements are *sufficient*. The unlock: internalizing that a sorted array means the interior of each bag is provably irrelevant; only the elements touching the wall can ever be the center.
    * **"Why bother with the Right side?"** The reframe that finally landed: the Right side is not part of the answer, it is a *measuring stick*. Bad cut example — `A: [1, 100 | 105, 106]`, `B: [2, 3 | 4, 5]` → Left Bag `[1, 100, 2, 3]`. The `100` (champion of Left A) dwarfs the `4` (min of Right B), so the alarm fires: `100` must be thrown right, `4` pulled left. That single comparison is the entire correction signal.
    * **The seesaw clicked the pointer logic:** because `sectionB` is forced by `sectionA`, moving *only* A's cut left or right automatically rebalances B in the opposite direction. `maxLeftA > minRightB` means "A is too heavy" → `rightA = sectionA - 1` → next iteration picks a smaller `sectionA`, which pulls more from B to compensate.
    * **Systems takeaway:** the `+1` offset and the `±∞` sentinels are both branch-elimination tricks — they collapse "odd vs even" and "in-bounds vs cliff" into unified arithmetic instead of nested `if/else`, exactly the kind of ALU-level tidiness this whole track keeps drilling.
    * **Re-solve (Dec 2026): cast before the add, not after it.** In the even case the first solve cast the *finished sum* to `double`, and the *`2.0` Trap* above says the same ("`static_cast<double>` the sum first"). **Correction:** that's too late. The two `int`s are added first, and the overflow happens there: `[INT_MAX]` + `[INT_MAX]` returned `-1` (UBSan: signed integer overflow). Dividing by `2.0` doesn't help either, for the same reason. Cast **one operand**, `static_cast<double>(leftMax) + rightMin`, and the addition itself runs in `double`, which holds any sum of two `int`s exactly: the same input returns `2147483647`. LeetCode's values stop at ±10⁶, so both versions pass there.
