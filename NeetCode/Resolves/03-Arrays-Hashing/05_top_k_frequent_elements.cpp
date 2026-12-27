std::vector<int> topKFrequent(const std::vector<int>& nums, int k) {
    const int n = static_cast<int>(nums.size());
    std::unordered_map<int, int> frequencyMap;
    frequencyMap.reserve(n);
    int maxFrequency = 0;
    for(const int num : nums) {
        maxFrequency = std::max(maxFrequency, ++frequencyMap[num]);
    }

    std::vector<std::vector<int>> bucketVector(maxFrequency);
    for(const auto& [key, frequency] : frequencyMap) {
        bucketVector[frequency - 1].emplace_back(key);
    }

    std::vector<int> resultVector;
    const std::size_t maxSize = static_cast<std::size_t>(k);
    resultVector.reserve(k);
    for(int i = maxFrequency - 1; (resultVector.size() < maxSize) && (i >= 0); i--) {
        for(std::size_t j = 0; (resultVector.size() < maxSize) && (j < bucketVector[i].size()); j++) {
            resultVector.push_back(bucketVector[i][j]);
        }
    }
    return resultVector;
}