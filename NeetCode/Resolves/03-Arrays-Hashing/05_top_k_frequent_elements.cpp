std::vector<int> topKFrequent(const std::vector<int>& nums, int k) {
    const int n = static_cast<int>(nums.size());
    std::unordered_map<int, int> frequencyMap;
    frequencyMap.reserve(n);
    for(const int num : nums) {
        frequencyMap[num]++;
    }

    using frequencyNumPair = std::pair<int, int>;
    std::vector<frequencyNumPair> vec;
    vec.reserve(k);
    std::priority_queue<frequencyNumPair, std::vector<frequencyNumPair>, std::greater<frequencyNumPair>> minHeap(std::greater<frequencyNumPair>(), std::move(vec));

    for(const auto& [num, frequency] : frequencyMap) {
        if(minHeap.size() < static_cast<std::size_t>(k)) {
            minHeap.emplace(frequency, num);
        } else if(minHeap.top().first < frequency) {
            // Minimum frequency within queue less than current frequency
            minHeap.pop();
            minHeap.emplace(frequency, num);
        }
    }

    std::vector<int> resultVector;
    resultVector.reserve(k);
    while(!minHeap.empty()) {
        resultVector.push_back(minHeap.top().second);
        minHeap.pop();
    }

    return resultVector;
}