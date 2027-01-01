std::vector<int> topKFrequent(const std::vector<int>& nums, int k) {
    std::unordered_map<int, int> frequencyMap;
    frequencyMap.reserve(nums.size());
    int maxFrequency = 0;
    for(const int num : nums) {
        maxFrequency = std::max(maxFrequency, ++frequencyMap[num]);
    }
    
    std::vector<std::vector<int>> bucketVector(maxFrequency);
    for(const auto& [num, frequency] : frequencyMap) {
        bucketVector[frequency - 1].emplace_back(num);
    }

    std::vector<int> resultVector;
    resultVector.reserve(k);
    for(auto firstIt = bucketVector.rbegin(); resultVector.size() < static_cast<std::size_t>(k) && firstIt != bucketVector.rend(); ++firstIt) {
        for(auto secondIt = firstIt->rbegin(); resultVector.size() < static_cast<std::size_t>(k) && secondIt != firstIt->rend(); ++secondIt) {
            resultVector.push_back(*secondIt);
        }
    }

    return resultVector;
}