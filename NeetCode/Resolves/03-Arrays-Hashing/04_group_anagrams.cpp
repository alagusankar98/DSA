class Solution {
private:
    struct CustomHash {
        std::size_t operator() (const std::array<uint16_t, 26>& letterCount) const {
            std::size_t hashVal = 17;
            for(const uint16_t val : letterCount) {
                hashVal = (hashVal * 31) + val;
            }
            return hashVal;
        }
    };
public:
    std::vector<std::vector<std::string>> groupAnagrams(const std::vector<std::string>& strs) {
        std::unordered_map<std::array<uint16_t, 26>, std::vector<std::string>, CustomHash> anagramMap;
        anagramMap.reserve(strs.size());

        for(const auto& str : strs) {
            std::array<uint16_t, 26> letterCount{};

            for(const char c : str) {
                letterCount[c - 'a']++;
            }

            anagramMap[letterCount].push_back(str);
        }

        std::vector<std::vector<std::string>> resultVector;
        resultVector.reserve(anagramMap.size());

        for(auto& [_, vec] : anagramMap) {
            resultVector.push_back(std::move(vec));
        }

        return resultVector;
    }
};