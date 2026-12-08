// [2] Experiment (stage 2): unique_ptr as the owner of a C handle and of a factory's object. MY CODE goes below.
// Build: g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined 02_unique_ptr_owners.cpp && ./a.out
//
// READ FIRST (aimed at the first three cold questions in README; skim the rest):
//   * learncpp 22.1  https://www.learncpp.com/cpp-tutorial/introduction-to-smart-pointers-move-semantics/
//       Read up to and including "std::auto_ptr, and why it was a bad idea". Skim "Move semantics": for now,
//       std::move just means "hand ownership over"; how it works is topic 3.
//   * learncpp 22.5  https://www.learncpp.com/cpp-tutorial/stdunique_ptr/
//       All of it except "Passing std::unique_ptr to a function" (skim: it leans on moves).
//       "Misusing std::unique_ptr" is the two cases from our chat (a unique_ptr built from &a, and two from one raw pointer).
//   * Custom deleters (learncpp doesn't cover them):
//       cppreference https://en.cppreference.com/w/cpp/memory/unique_ptr : the second template parameter, Deleter,
//       and the example's "custom deleter" part. Two ways to name a deleter type:
//         - a function pointer type: learncpp 20.1 https://www.learncpp.com/cpp-tutorial/function-pointers/
//           (`decltype(&closedir)` just means "the type of a pointer to closedir", i.e. int (*)(DIR*))
//         - a small struct with operator(): learncpp 21.10 https://www.learncpp.com/cpp-tutorial/overloading-the-parenthesis-operator/
//
// TASKS
//   A. Copy count_short_names() from 01_anchor_demo.cpp, and make the DIR* owned by a std::unique_ptr with closedir as
//      its deleter, so no manual closedir() is left in the function. Run it 5 times on "/proc/self" with maxLen = 12
//      (every call throws, as in [1]), printing the fd count before and after (copy fd_count() too).
//   B. Write the deleter both ways (a function pointer type, and an empty struct with operator()). Print sizeof of:
//      a raw DIR*, your unique_ptr with the function-pointer deleter, and your unique_ptr with the struct deleter.
//   C. Rewrite load_config() so it returns std::unique_ptr<Config>, built with std::make_unique. In a caller, use it
//      and return without any delete. Then add the line `auto copy = cfg;` once, note the compiler's error, comment it out.
//   D. Call your function from A on a directory that doesn't exist ("/no/such/dir"), so opendir returns nullptr.
//
// PREDICT BEFORE RUNNING:
//   Q1. A: the fd count before and after the 5 throws? And does ASan still report Act 1's 164 KB leak?
//   Q2. B: the three sizes, in bytes. Why might the two deleter styles differ?
//   Q3. C: what does the compiler say about `auto copy = cfg;`, in your own words? Why does unique_ptr refuse?
//   Q4. D: opendir returned nullptr. When the unique_ptr goes out of scope, does closedir(nullptr) get called?
//       (Decide what *should* happen, then find out what does: a struct deleter that prints a line before closing shows it.)
//   Q5. Compile A and B with -Wall -Wextra: 0 warnings, or not?
//
// PREDICTION:
//
//
// ACTUAL:
//
