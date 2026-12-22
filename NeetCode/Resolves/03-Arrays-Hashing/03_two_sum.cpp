std::vector<int> twoSum(const std::vector<int>& nums, int target) {
    const int n = static_cast<int>(nums.size());
    std::unordered_map<int, int> numIdxMap;
    numIdxMap.reserve(n);

    for(int i = 0; i < n; i++) {
        int complement = target - nums[i];
        if(auto it = numIdxMap.find(complement); it != numIdxMap.end()) {
            return {it->second, i};
        }
        numIdxMap[nums[i]] = i;
    }

    return {};
}