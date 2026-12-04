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
// Sample Constructor used for localA
// Main after localA
// Sample Constructor used for Scoped localB
// Destroyed Sample Scoped localB
// Main after localB
// Sample Constructor used for lock
// Sample Constructor used for file
// Sample Constructor used for socket
// Multi Value Session2 Constructor body
// Main after localB
// Sample Constructor used for localC1
// Sample Constructor used for localC2
// Sample Constructor used for localC3
// Main before Exit
// (Assuming objects are destroyed in LIFO order of creation even in main stack)
// Destroyed Sample localC1
// Destroyed Sample localC2
// Destroyed Sample localC3
// Destructor body for Session2
// Destroyed Sample socket
// Destroyed Sample file
// Destroyed Sample lock
// Destroyed Sample localA
// Wall complains about different order in initializer list compared to declaration order?
// ACTUAL:
//Sample Constructor used for localA
// Main after localA
// Sample Constructor used for Scoped localB
// Destroyed Sample Scoped localB
// Main after localB
// Sample Constructor used for lock
// Sample Constructor used for file
// Sample Constructor used for socket
// Multi Value Session2 Constructor body
// Main after localB
// Sample Constructor used for localC1
// Sample Constructor used for localC2
// Sample Constructor used for localC3
// Main before Exit
// Destroyed Sample localC3
// Destroyed Sample localC2
// Destroyed Sample localC1
// Destructor body for Session2
// Destroyed Sample socket
// Destroyed Sample file
// Destroyed Sample lock
// Destroyed Sample localA
// Build: g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined 04_destruction_order.cpp && ./a.out

#include <iostream>
#include <string>
#include <string_view>
struct Sample {
    std::string name;

    Sample() {std::cout << "Empty Sample Constructor called!" << std::endl;}
    Sample(std::string_view val) : name(val) {std::cout << "Sample Constructor used for " << val << std::endl;}
    ~Sample() {std::cout << "Destroyed Sample " << name << std::endl;}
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
        }

        ~Session2() {std::cout << "Destructor body for Session2" << std::endl;}
};


int main() {
    Sample a("localA");
    std::cout << "Main after localA" << std::endl;
    {
        Sample b("Scoped localB");
    }
    std::cout << "Main after localB" << std::endl;

    Session2 obj("lock", "file", "socket");
    std::cout << "Main after localB" << std::endl;

    Sample c[3] = {{"localC1"}, {"localC2"}, {"localC3"}};
    std::cout << "Main before Exit" << std::endl;
}