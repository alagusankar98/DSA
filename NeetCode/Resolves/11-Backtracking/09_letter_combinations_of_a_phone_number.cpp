struct LetterContext {
    const std::array<std::string_view, 8>& digitMap;
    std::string_view digits;
    std::string& path;
    std::vector<std::string>& resultVector;
};

void letterGenerator(LetterContext& obj, std::size_t i) {
    if(i >= obj.digits.size()) {
        obj.resultVector.push_back(obj.path);
        return;
    }

    const unsigned char digit = obj.digits[i];
    for(const unsigned char letter : obj.digitMap[digit - '2']) {
        obj.path.push_back(letter);
        letterGenerator(obj, i + 1);
        obj.path.pop_back();
    }
}
std::vector<std::string> letterCombinations(std::string_view digits) {
    if(digits.empty()) return {};
    static constexpr std::array<std::string_view, 8> digitMap = {"abc", "def", "ghi", "jkl", "mno", "pqrs", "tuv", "wxyz"};

    std::size_t numberOfElements = 1;
    for(const unsigned char digit : digits) {
        assert(std::isdigit(digit) && digit > '1');
        numberOfElements *= digitMap[digit - '2'].size();
    }

    std::vector<std::string> resultVector;
    resultVector.reserve(numberOfElements);
    std::string path;
    path.reserve(digits.size());

    LetterContext obj{digitMap, digits, path, resultVector};
    letterGenerator(obj, 0);
    return resultVector;
}