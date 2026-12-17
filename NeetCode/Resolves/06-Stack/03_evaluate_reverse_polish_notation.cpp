int evalRPN(const std::vector<std::string>& tokens) {
    const int N = static_cast<int>(tokens.size());
    // (n-1) operands for reducing 'n' numbers to 1
    // 2*n - 1 total chars in N
    // n = (N + 1) / 2
    std::vector<int> numberStack;
    numberStack.reserve((N + 1) >> 1);

    for(const auto& token : tokens) {
        if(token.size() == 1 && !std::isdigit(static_cast<unsigned char>(token[0]))) {
            assert(numberStack.size() > 1);
            auto rhs = numberStack.back(); numberStack.pop_back();
            auto lhs = numberStack.back(); numberStack.pop_back();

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
                    throw std::runtime_error("Unexpected character");
                    break;
            }
        } else {
            const char* current = token.c_str();
            const char* end = current + token.size();
            int number = 0;
            const auto [ptr, ec] = std::from_chars(current, end, number);
            if(ptr == end && ec == std::errc{}) numberStack.push_back(number);
        }
    }
    assert(numberStack.size() == 1);
    return numberStack.back();
}