struct LetterContext {
    std::string_view digits;
    const std::array<std::string_view, 8>& numberMap;
    std::vector<std::string>& resultVector;
    std::string& path;
};

void combinationHelper(LetterContext& obj, std::size_t currentIdx) {
    if(currentIdx >= obj.digits.size()) {
        obj.resultVector.push_back(obj.path);
        return;
    }

    for(const unsigned char c : obj.numberMap[obj.digits[currentIdx] - '2']) {
        obj.path.push_back(c);
        combinationHelper(obj, currentIdx + 1);
        obj.path.pop_back();
    }
}

std::vector<std::string> letterCombinations(std::string_view digits) {
    if(digits.empty()) return {};
    static constexpr std::array<std::string_view, 8> numberMap = { "abc", "def", "ghi", "jkl", "mno", "pqrs", "tuv", "wxyz"};
    std::size_t numberOfElements = 1;
    for(const unsigned char c : digits) {
        assert(std::isdigit(c) && c > '1');
        numberOfElements *= numberMap[c - '2'].size();
    }

    std::vector<std::string> resultVector;
    resultVector.reserve(numberOfElements);

    std::string path;
    path.reserve(digits.size());

    LetterContext obj{digits, numberMap, resultVector, path};
    combinationHelper(obj, 0);
    return resultVector;
}