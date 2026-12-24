bool isValid(std::string_view s) {
    const int n = static_cast<int>(s.size());
    if(n & 1) return false; // Odd number of characters won't match in pairs
    std::vector<char> bracketStack;
    bracketStack.reserve(n);

    for(const char c : s) {
        switch(c) {
            case '(': bracketStack.push_back(')'); break;
            case '[': bracketStack.push_back(']'); break;
            case '{': bracketStack.push_back('}'); break;
            case ')':
            case ']':
            case '}':
                if(bracketStack.empty() || bracketStack.back() != c) return false;
                bracketStack.pop_back();
                break;
            default:
                return false; // Unexpected character
                break;
        }
    }
    return bracketStack.empty();
}