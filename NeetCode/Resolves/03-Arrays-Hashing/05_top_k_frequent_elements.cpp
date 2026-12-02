std::vector<int> topKFrequent(const std::vector<int>& nums, int k) {
    std::unordered_map<int, int> frequencyMap;
    frequencyMap.reserve(nums.size());

    for(const int num : nums) {
        frequencyMap[num]++;
    }

    using frequencyNumPair = std::pair<int, int>;
    std::vector<frequencyNumPair> vec;
    vec.reserve(k);
    std::priority_queue<frequencyNumPair, std::vector<frequencyNumPair>, std::greater<frequencyNumPair>> minHeap(std::greater<frequencyNumPair>{}, std::move(vec));

    for(const auto& [num, frequency] : frequencyMap) {
        // if(minHeap.empty()) {
        //     minHeap.emplace(frequency, num);
        // } else if(minHeap.size() >= k && (minHeap.top().first < frequency)) {
        //     minHeap.pop();
        //     minHeap.emplace(frequency, num);
        // }
        if(minHeap.size() < k) {
            minHeap.emplace(frequency, num);
        } else if(minHeap.top().first < frequency) {
            minHeap.pop();
            minHeap.emplace(frequency, num);
        }
    }

    std::vector<int> resultVector;
    resultVector.reserve(k);
    while(!minHeap.empty()){
        resultVector.push_back(minHeap.top().second);
        minHeap.pop();
    }

    return resultVector;
}