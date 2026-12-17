bool isValid(std::string_view s) {
    if(s.size() & 1) return false;
    std::vector<char> bracketStack;
    bracketStack.reserve(s.size());

    for(const char c : s) {
        switch(c) {
            case '{':
                bracketStack.push_back('}');
                break;
            case '[':
                bracketStack.push_back(']');
                break;
            case '(':
                bracketStack.push_back(')');
                break;
            case ')':
            case '}':
            case ']':
                if(bracketStack.empty() || bracketStack.back() != c) return false;
                bracketStack.pop_back();
                break;
            default:
                // Unexpected character
                return false;
                break;
        }
    }
    return bracketStack.empty();
}