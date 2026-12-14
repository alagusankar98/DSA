bool isValid(std::string s) {
    const int n = static_cast<int>(s.size());
    if(n & 1) return false; // Odd number of chars
    std::string bracketStack;
    bracketStack.reserve(n); // Incorrect '((((' could grow to n

    for(const char c : s) {
        switch(c) {
            case '(' : bracketStack.push_back(')'); break;
            case '{' : bracketStack.push_back('}'); break;
            case '[' : bracketStack.push_back(']'); break;
            case ')' :
            case '}' :
            case ']' :
                if(bracketStack.empty() || bracketStack.back() != c) return false;
                bracketStack.pop_back();
                break;
            default:
                throw std::runtime_error("Unexpected Character");
                break;
        }
    }
    return bracketStack.empty();
}