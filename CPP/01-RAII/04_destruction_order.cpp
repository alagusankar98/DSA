// [4] Construction and destruction order: members, locals, arrays.
//
// TASK
//   * Reuse Noisy from 03.
//   * A class with three Noisy members declared in the order A, B, C, but with the constructor's initialiser list
//     written C, B, A.
//   * main: one Noisy local, then a nested { } block with another Noisy local inside, then an object of the class,
//     then Noisy arr[3] with three names.
//
// PREDICT (before running)
//   1. The order of the "ctor" prints.
//   2. The order of the "dtor" prints (including when the nested block's local dies).
//   3. Does the compiler warn about the initialiser list? Which flag?
//
// PREDICTION:
//
// ACTUAL:
//
// Build: g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined 04_destruction_order.cpp && ./a.out
