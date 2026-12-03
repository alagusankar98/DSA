// [3] What gets cleaned up when a constructor throws?
//
// TASK
//   * Write a small Noisy struct: takes a name, prints "ctor <name>" in its constructor and "dtor <name>" in its
//     destructor.
//   * Session has three members: Noisy "lock", Noisy "file", and a third member whose constructor prints and then
//     throws. Session has its own destructor that prints "~Session".
//   * main: construct a Session inside try { }, print in catch.
//   * Part 2: make the third member normal, and throw from Session's constructor BODY instead. Run again.
//
// PREDICT (before running)
//   Part 1: which lines print, in what order? Does "~Session" print?
//   Part 2: same questions.
//
// PREDICTION:
//
// ACTUAL:
//
// Build: g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined 03_ctor_throws.cpp && ./a.out
