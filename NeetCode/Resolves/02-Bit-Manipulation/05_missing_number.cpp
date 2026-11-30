int missingNumber(const std::vector<int>& nums) {
    const int n = static_cast<int>(nums.size());
    int result = n;
    for(int i = 0; i < n; i++) {
        result = (result ^ i ^ nums[i]);
    }
    return result;
}