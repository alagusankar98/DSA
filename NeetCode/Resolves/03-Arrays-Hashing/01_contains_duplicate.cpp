bool containsDuplicate(const std::vector<int>& nums) {
    std::unordered_set<int> numSet;
    numSet.reserve(nums.size());
    for(const int num : nums) {
        if(const auto [_, successFlag]  = numSet.insert(num); !successFlag) return true;
    }
    return false;
}