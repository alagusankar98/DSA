struct customHash {
    std::size_t operator() (const std::array<uint16_t, 26> frequency) const {
        std::size_t hashVal = 17;
        for(const auto val : frequency) {
            hashVal = (hashVal * 13) + val;
        }
        return hashVal;
    }
};
std::vector<std::vector<std::string>> groupAnagrams(std::vector<std::string>& strs) {
    using letterCount = std::array<uint16_t, 26>;
    std::unordered_map<letterCount, std::vector<std::string>, customHash> anagramMap;
    anagramMap.reserve(strs.size());

    for(const auto& str : strs) {
        letterCount current{};
        for(const char c : str) {
            current[c - 'a']++;
        }
        anagramMap[current].emplace_back(str);
    }

    std::vector<std::vector<std::string>> resultVector;
    resultVector.reserve(anagramMap.size());
    for(auto& [_, anagramVector] : anagramMap) {
        resultVector.push_back(std::move(anagramVector));
    }

    return resultVector;
}