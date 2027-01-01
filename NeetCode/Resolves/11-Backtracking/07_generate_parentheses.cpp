struct ParanthesisContext {
    std::vector<std::string>& resultVector;
    std::string& path;
};

void paranthesisHelper(ParanthesisContext& obj, int open, int close) {
    if(open == 0 && close == 0) {
        obj.resultVector.push_back(obj.path);
        return;
    }

    // Open bracket
    if(open > 0) {
        obj.path.push_back('(');
        paranthesisHelper(obj, open - 1, close);
        obj.path.pop_back();
    }

    // Close bracket
    if(close > open) {
        obj.path.push_back(')');
        paranthesisHelper(obj, open, close - 1);
        obj.path.pop_back();
    }
}

std::vector<std::string> generateParenthesis(int n) {
    std::vector<std::string> resultVector;
    std::string path;
    path.reserve(2*n);

    ParanthesisContext obj{resultVector, path};

    paranthesisHelper(obj, n, n);
    return resultVector;
}

//obj:@0x7ffff5c00160: {resultVector = {"((()))", "(()())", "(())()"}, path = "(())"}
// open:1
// close:1