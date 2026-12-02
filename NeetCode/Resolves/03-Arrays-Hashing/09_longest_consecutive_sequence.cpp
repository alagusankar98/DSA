int longestConsecutive(const std::vector<int>& nums) {
    std::unordered_set<int> numSet(nums.begin(), nums.end());
    int maxCount = 0;

    for(int num : numSet) {
        int count = 1;
        if (!numSet.contains(num - 1)) {
            while(numSet.contains(num + 1)) {
                count++;
                num++;
            }
            maxCount = std::max(count, maxCount);
        }
    }

    return maxCount;
}