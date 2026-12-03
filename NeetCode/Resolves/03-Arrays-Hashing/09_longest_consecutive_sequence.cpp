int longestConsecutive(const std::vector<int>& nums) {
    std::unordered_set<int> numSet;
    numSet.reserve(nums.size());

    for(const int num : nums) {
        numSet.insert(num);
    }

    int maxCount = 0;
    for(int num : numSet) {
        if(!numSet.contains(num - 1)){
            int count = 1;
            while(numSet.contains(++num)) count++;
            maxCount = std::max(maxCount, count);
        }
    }

    return maxCount;
}