std::vector<int> topKFrequent(const std::vector<int>& nums, int k) {
    const int n = static_cast<int>(nums.size());
    std::unordered_map<int, int> frequencyMap;
    for(const int num : nums) {
        frequencyMap[num]++;
    }

    using frequencyNumPair = std::pair<int, int>;
    std::vector<frequencyNumPair> vec;
    vec.reserve(frequencyMap.size());
    std::priority_queue<frequencyNumPair, std::vector<frequencyNumPair>, std::less<frequencyNumPair>> maxHeap(vec.begin(), vec.end());

    for(const auto& [num, frequency] : frequencyMap) {
        maxHeap.emplace(frequency, num);
    }

    std::vector<int> resultVector;
    resultVector.reserve(k);
    while(!maxHeap.empty() && k > 0) {
        resultVector.push_back(maxHeap.top().second); maxHeap.pop();
        k--;
    }

    return resultVector;
}