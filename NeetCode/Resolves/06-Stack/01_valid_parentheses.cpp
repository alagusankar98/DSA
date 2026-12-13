bool isValid(std::string_view s) {
    std::vector<char> bracketStack;
    bracketStack.reserve(s.size());

    for(const char c : s) {
        switch(c) {
            case '(' : bracketStack.push_back(')'); break;
            case '{' : bracketStack.push_back('}'); break;
            case '[' : bracketStack.push_back(']'); break;
            case ']' :
            case ')' :
            case '}' :
                if(bracketStack.empty() || bracketStack.back() != c) return false;
                bracketStack.pop_back();
                break;
            default:
                return false;
                break;
        }
    }
    return bracketStack.empty();
}