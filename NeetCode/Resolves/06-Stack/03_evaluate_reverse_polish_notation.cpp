int evalRPN(const std::vector<string>& tokens) {
    const int N = static_cast<int>(tokens.size());
    std::vector<int> numberStack;
    numberStack.reserve((N + 1) >> 1);

    for(const auto& token : tokens) {
        if(token.size() == 1 && !std::isdigit(static_cast<unsigned char>(token[0]))) {
            assert(numberStack.size() > 1);
            const int rhs = numberStack.back(); numberStack.pop_back();
            const int lhs = numberStack.back(); numberStack.pop_back();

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
            const char* current = token.c_str();
            const char* end = current + token.size();

            const auto [ptr, ec] = std::from_chars(current, end, number);
            assert(ec == std::errc{} && ptr == end);
            numberStack.push_back(number);
        }
    }

    assert(numberStack.size() == 1);
    return numberStack.back();
}