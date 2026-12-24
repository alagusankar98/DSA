int evalRPN(const std::vector<string>& tokens) {
    const int N = static_cast<int>(tokens.size());
    std::vector<int> numberStack;
    // One operator to reduces 2 numbers to 1
    // So for 'n' numbers, need 'n-1' operators
    // Total needed -> n + (n -1) -> 2n - 1 => N
    // n => (N + 1) / 2
    numberStack.reserve((N + 1) >> 1);
    for(const auto& token : tokens) {
        if(token.size() == 1 && !std::isdigit(static_cast<unsigned char>(token[0]))) {
            assert(numberStack.size() > 1);
            int rhs = numberStack.back(); numberStack.pop_back();
            int lhs = numberStack.back(); numberStack.pop_back();

            switch(token[0]) {
                case '+':
                    numberStack.push_back(lhs + rhs);
                    break;
                case '-':
                    numberStack.push_back(lhs - rhs);
                    break;
                case '*':
                    numberStack.push_back(lhs * rhs);
                    break;
                case '/':
                    assert(rhs != 0);
                    numberStack.push_back(lhs / rhs);
                    break;
                default:
                    throw std::runtime_error("Unexpected token");
                    break;
            }
        } else {
            int number = 0;
            const char* begin = token.c_str();
            const char* end = begin + token.size();
            auto [ptr, ec] = std::from_chars(begin, end, number);
            if(ptr == end && ec == std::errc{}) numberStack.push_back(number);
        }
    }
    assert(numberStack.size() == 1);
    return numberStack.back();
}