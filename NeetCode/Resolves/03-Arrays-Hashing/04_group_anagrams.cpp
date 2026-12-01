struct customHasher {
    std::size_t operator() (const std::array<uint16_t, 26>& val) const {
        std::size_t count = 17;
        for(const uint16_t v : val) {
            count  = (count * 31) + v;
        }
        return count;
    }
};
std::vector<std::vector<std::string>> groupAnagrams(const std::vector<std::string>& strs) {
    std::unordered_map<std::array<uint16_t, 26>, std::vector<std::string>, customHasher> stringMap;

    for(const auto& str : strs) {
        std::array<uint16_t, 26> count {};
        for(const char c : str) {
            count[c - 'a']++;
        }
        stringMap[count].push_back(str);
    }

    std::vector<std::vector<std::string>> resultVector;
    resultVector.reserve(stringMap.size());
    for(const auto& [_, strVec] : stringMap) {
        resultVector.push_back(std::move(strVec));
    }
    return resultVector;
}