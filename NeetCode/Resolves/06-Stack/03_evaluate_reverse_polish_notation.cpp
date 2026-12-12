int evalRPN(const std::vector<std::string>& tokens) {
    std::vector<int> numberStack;
    const int n = static_cast<int>(tokens.size());
    numberStack.reserve(n - 1);

    for(const auto& token : tokens) {
        if(token.size() == 1) {
            if(token[0] >= '0' && token[0] <= '9') {
                numberStack.push_back(token[0] - '0');
            } else {
                assert(numberStack.size() > 1);
                int lhs = numberStack.back(); numberStack.pop_back();
                int rhs = numberStack.back(); numberStack.pop_back();

                if(token[0] == '+') {
                    numberStack.push_back(rhs + lhs);
                } else if(token[0] == '-') {
                    numberStack.push_back(rhs - lhs);
                } else if(token[0] == '*') {
                    numberStack.push_back(rhs * lhs);
                } else if(token[0] == '/') {
                    assert(lhs != 0);
                    numberStack.push_back(rhs / lhs);
                }
            }
        } else {
            int negativeConstant = 1;
            const char* current = token.c_str();
            const char* end = current + token.size();

            // if(token[0] == '-') {
            //     // Negative number
            //     current++;
            //     negativeConstant = -1;
            // }

            int number = 0;
            auto [_, ec] = std::from_chars(current, end, number);
            numberStack.push_back(number * negativeConstant);
        }
    }

    return numberStack.back();
}