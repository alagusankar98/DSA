class Solution {
private:
    using letterCount = std::array<uint16_t, 26>;
    struct customHash {
        std::size_t operator() (const letterCount& sCount) const {
            std::size_t hashVal = 17;
            for(const uint16_t num : sCount) {
                hashVal = (hashVal * 31) + num;
            }
            return hashVal;
        }
    };
public:
    std::vector<std::vector<std::string>> groupAnagrams(const std::vector<std::string>& strs) {
        
        std::unordered_map<letterCount, std::vector<std::string>, customHash> anagramMap;
        anagramMap.reserve(strs.size());

        for(const auto& str : strs) {
            letterCount sCount{};

            for(const char c : str) {
                sCount[c - 'a']++;
            }
            anagramMap[sCount].push_back(str);
        }

        std::vector<std::vector<std::string>> resultVector;
        resultVector.reserve(anagramMap.size());
        for(auto& [_, vec] : anagramMap) {
            resultVector.push_back(std::move(vec));
        }
        return resultVector;
    }
};