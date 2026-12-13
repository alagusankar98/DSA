// Capstone, part 1 (build from scratch): config hot-reload, finished. Cold and unassisted. MY CODE below.
// Build: g++ -std=c++20 -Wall -Wextra -Werror -g -fsanitize=address,undefined 08_capstone_config_reload.cpp && ./a.out
//
// THE PROBLEM (where I saw it)
//   The running problem of this topic. [1]: a factory's config leaked, was freed twice, or dangled. [6] Q2: a reload
//   must not pull the config out from under a part that is still using it. [6] Q3: the admin page must never keep a
//   replaced config alive. [6] Q5 (revisited): on a reload, the components should be told, but the list of components
//   must not keep a removed one alive. Here all of it runs together in one program. No threads: a check that is
//   "in flight" during a reload is simulated by holding on to the config a checker gave out.
//
// THE PARTS (every type and every pointer choice is mine; the requirements say what each part needs, not how)
//   * Config: a host name and an fd opened on a path (use "/dev/null" for a good one). Not copyable. If the open
//     fails, the constructor throws. (Reuse [7]'s Config.)
//   * load_config(host, path): the factory. Builds one Config and hands it to the caller.
//   * HealthChecker: has a name and the config it checks against. It needs its config alive for as long as it uses
//     it. on_reload(new config) switches it to the new one and prints "<name>: now on <host>". config() hands out
//     the config it is currently on (a caller holding that = a check in flight). Keep a global count of live
//     HealthCheckers (constructor +1, destructor -1) so removal can be measured.
//   * ConfigManager: owns the current config. reload(host, path) loads a new one and makes it current, then tells
//     every registered checker that is still alive, and drops the entries of checkers that are gone.
//     register a checker; current(); and listener_count() (how many entries its list holds right now).
//       - the manager's list must not keep a checker alive, but must know when one is gone.
//       - if load_config throws, reload lets the exception reach the caller and changes nothing: same current
//         config, same list, no fd opened or lost.
//   * The server (main) owns the checkers. Removing a checker from the server must destroy it.
//   * The admin page shows the current host. It must never keep a replaced config alive, and must not crash when the
//     config it was showing is gone: then it prints "admin: config reloaded, refresh".
//
// CHECKS (main prints each; open_fds() from [7]; S = the fd count at the start)
//   a. reload("alpha"). The server makes checkers "disk" and "net", registered with the manager, both on alpha.
//      The admin page is set to the current config. fds = S+1. listener_count 2, live checkers 2.
//   b. pinned = disk's config() (a check in flight). reload("beta"): both checkers print "now on beta". fds = S+2
//      (alpha is still held). The admin page still shows alpha.
//   c. The pin ends. fds = S+1 (alpha's fd closed exactly here). The admin page prints "config reloaded, refresh".
//   d. The server removes "net". live checkers 1, but listener_count still 2 (nothing has looked yet).
//      reload("gamma"): only disk prints "now on gamma"; listener_count 1. fds = S+1.
//   e. reload with path "/no/such/file": the caller catches the exception and prints it. Current host still gamma,
//      listener_count 1, fds = S+1.
//   f. Everything goes out of scope: fds = S.
//
// DONE WHEN
//   * a-f print as described; the fd count at the end equals S.
//   * ASan/UBSan clean and no LeakSanitizer report; 0 warnings with -Werror.
//   * Then ask for the strict review.
//
// PREDICT BEFORE CODING (at most three):
//   Q1. In b, right after reload("beta") with the pin held: what is alpha's use_count, who holds it, and why does
//       the admin page still show alpha though it holds nothing that keeps alpha alive?
//   Q2. In c, the admin page's pointer is the only thing left that refers to alpha. Is alpha's Config destroyed and
//       its fd closed at that moment? What memory (if any) stays allocated until the admin page lets go, and would
//       the answer change if load_config had built the Config with make_shared?
//   Q3. Why must the manager's list be weak? What would d show (live checkers, who prints "now on gamma") if it
//       held owning pointers? And what would leak if, on top of that, each checker kept an owning pointer to the
//       manager?
//
// PREDICTION:
//
//
// ACTUAL:
//

