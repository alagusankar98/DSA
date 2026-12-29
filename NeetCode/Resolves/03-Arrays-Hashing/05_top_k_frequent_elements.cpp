std::vector<int> topKFrequent(const std::vector<int>& nums, int k) {
    std::unordered_map<int, int> frequencyMap;
    frequencyMap.reserve(nums.size());
    int maxFrequency = 0;
    for(const int num : nums) {
        maxFrequency = std::max(maxFrequency, ++frequencyMap[num]);
    }

    std::vector<std::vector<int>> bucketVector(maxFrequency);
    for(const auto& [key, frequency] : frequencyMap) {
        bucketVector[frequency - 1].emplace_back(key);
    }

    std::vector<int> resultVector;
    resultVector.reserve(k);
    for(auto firstIt = bucketVector.rbegin(); firstIt != bucketVector.rend() && resultVector.size() < static_cast<std::size_t>(k); firstIt++) {
        for(auto secondIt = firstIt->begin(); secondIt != firstIt->end() && resultVector.size() < static_cast<std::size_t>(k); secondIt++) {
            resultVector.push_back(*secondIt);
        }
    }
    return resultVector;
}