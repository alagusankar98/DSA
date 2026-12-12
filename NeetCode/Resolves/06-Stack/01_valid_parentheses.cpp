bool isValid(std::string_view s) {
    std::vector<char> bracketStack;
    bracketStack.reserve(s.size());

    for(const char c : s) {
        switch(c) {
            case ')':
                if(bracketStack.empty() || bracketStack.back() != '(') return false;
                bracketStack.pop_back();
                break;
            case '}':
                if(bracketStack.empty() || bracketStack.back() != '{') return false;
                bracketStack.pop_back();
                break;
            case ']':
                if(bracketStack.empty() || bracketStack.back() != '[') return false;
                bracketStack.pop_back();
                break;
            default:
                bracketStack.push_back(c);
                break;
        }
    }
    return bracketStack.empty();
}