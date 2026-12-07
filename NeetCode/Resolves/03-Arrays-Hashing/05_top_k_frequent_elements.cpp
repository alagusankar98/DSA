std::vector<int> topKFrequent(const std::vector<int>& nums, int k) {
    std::unordered_map<int, int> frequencyMap;
    frequencyMap.reserve(nums.size());
    for(const int num : nums) {
        frequencyMap[num]++;
    }

    using frequencyNumPair = std::pair<int, int>;
    std::vector<frequencyNumPair> vec;
    vec.reserve(k);
    std::priority_queue<frequencyNumPair, std::vector<frequencyNumPair>, std::greater<frequencyNumPair>> minQueue(std::greater<frequencyNumPair>{}, std::move(vec));

    for(const auto&[num, frequency] : frequencyMap) {
        if(minQueue.size() < static_cast<std::size_t>(k)) {
            minQueue.emplace(frequency, num);
        } else if (frequency > minQueue.top().first) {
            minQueue.pop();
            minQueue.emplace(frequency, num);
        }
    }

    std::vector<int> resultVector;
    resultVector.reserve(k);

    while(!minQueue.empty()) {
        resultVector.push_back(minQueue.top().second);
        minQueue.pop();
    }

    return resultVector;
}