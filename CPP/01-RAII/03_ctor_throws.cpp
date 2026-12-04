// [3] What gets cleaned up when a constructor throws?
//
// TASK
//   * Write a small Noisy struct: takes a name, prints "ctor <name>" in its constructor and "dtor <name>" in its
//     destructor.
//   * Session has three members: Noisy "lock", Noisy "file", and a third member whose constructor prints and then
//     throws AT RUNTIME (it compiles fine: a throw is an ordinary statement). Either give it its own small type
//     (e.g. a Thrower struct whose constructor has a throw), or give Noisy a second constructor parameter
//     ("throw after printing?") and pass true only for the third member. Session has its own destructor that
//     prints "~Session".
//   * main: construct a Session inside try { }, print in catch.
//   * Part 2: make the third member normal, and throw from Session's constructor BODY instead. Run again.
//
// PREDICT (before running)
//   Part 1: which lines print, in what order? Does "~Session" print?
//   Part 2: same questions.
//
// PREDICTION:
// Main before Session obj
// Sample Constructor used for Session 1 lock
// Sample Constructor used for Session 1 file
// SampleThrow Constructor used for Session 1 socket
// Destroyed Sample Session 1 file
// Destroyed Sample Session 1 lock
// Exception on creation of SampleThrow object
// Main after Session obj
// Main before Session2 obj
// Sample Constructor used for Session 2 lock
// Sample Constructor used for Session 2 file
// Sample Constructor used for Session 2 socket
// Multi Value Session2 Constructor body
// Destroyed Sample Session 2 socket
// Destroyed Sample Session 2 file
// Destroyed Sample Session 2 lock
// Exception on creation of Session2 object
// Main after Session2 obj
//
// ACTUAL:
// Main before Session obj
// Sample Constructor used for Session 1 lock
// Sample Constructor used for Session 1 file
// SampleThrow Constructor used for Session 1 socket
// Destroyed Sample Session 1 file
// Destroyed Sample Session 1 lock
// Exception on creation of SampleThrow object
// Main after Session obj
// Main before Session2 obj
// Sample Constructor used for Session 2 lock
// Sample Constructor used for Session 2 file
// Sample Constructor used for Session 2 socket
// Multi Value Session2 Constructor body
// Destroyed Sample Session 2 socket
// Destroyed Sample Session 2 file
// Destroyed Sample Session 2 lock
// Exception on creation of Session2 object
// Main after Session2 obj
// Build: g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined 03_ctor_throws.cpp && ./a.out

#include <iostream>
#include <string>
#include <string_view>
struct Sample {
    std::string name;

    Sample() {std::cout << "Empty Sample Constructor called!" << std::endl;}
    Sample(std::string_view val) : name(val) {std::cout << "Sample Constructor used for " << val << std::endl;}
    ~Sample() {std::cout << "Destroyed Sample " << name << std::endl;}
};

struct SampleThrow {
    std::string name;

    SampleThrow() {
        std::cout << "Empty SampleThrow Constructor called!" << std::endl; 
    }
    SampleThrow(std::string_view val) : name(val) {
        std::cout << "SampleThrow Constructor used for " << val << std::endl;
        throw std::runtime_error("Exception on creation of SampleThrow object");
    }
    ~SampleThrow() {std::cout << "Destroyed SampleThrow " << name << std::endl;}
};

class Session {
    private:
        Sample lock;
        Sample file;
        SampleThrow socket;
    
    public:
        Session() {std::cout << "Empty Session Constructor called!" << std::endl;}
        Session(std::string_view val) : socket(val), file(val), lock(val) {std::cout << "Single Value Session Constructor body" << std::endl;}
        Session(std::string_view a, std::string_view b, std::string_view c) : file(b), socket(c), lock(a) {std::cout << "Multi Value Session Constructor body" << std::endl;}

        ~Session() {std::cout << "Destructor body for Session" << std::endl;}
};

class Session2 {
    private:
        Sample lock;
        Sample file;
        Sample socket;
    
    public:
        Session2() {std::cout << "Empty Session2 Constructor called!" << std::endl;}
        Session2(std::string_view val) : socket(val), file(val), lock(val) {std::cout << "Single Value Session2 Constructor body" << std::endl;}
        Session2(std::string_view a, std::string_view b, std::string_view c) : file(b), socket(c), lock(a) {
            std::cout << "Multi Value Session2 Constructor body" << std::endl;
            throw std::runtime_error("Exception on creation of Session2 object");
        }

        ~Session2() {std::cout << "Destructor body for Session2" << std::endl;}
};


int main() {
    std::cout << "Main before Session obj" << std::endl;
    try {
        Session obj("Session 1 lock", "Session 1 file", "Session 1 socket");
    } catch (const std::exception& ex) {
        std::cerr << ex.what() << std::endl;
    }
    std::cout << "Main after Session obj" << std::endl;

    std::cout << "Main before Session2 obj" << std::endl;
    try {
        Session2 obj("Session 2 lock", "Session 2 file", "Session 2 socket");
    } catch (const std::exception& ex) {
        std::cerr << ex.what() << std::endl;
    }
    std::cout << "Main after Session2 obj" << std::endl;
}