struct SubsetContext {
    const std::vector<int>& nums;
    std::vector<int>& path;
    std::vector<std::vector<int>>& resultVector;
};
void subsetHelper(SubsetContext& obj, std::size_t currentIdx) {
    // Push when currentIdx is at the end
    if(currentIdx >= obj.nums.size()) {
        obj.resultVector.push_back(obj.path);
        return;
    }

    // Two branches: Take element in one, Don't take in the other
    obj.path.push_back(obj.nums[currentIdx]);
    subsetHelper(obj, currentIdx + 1);

    obj.path.pop_back();
    subsetHelper(obj, currentIdx + 1);
}
std::vector<std::vector<int>> subsets(const std::vector<int>& nums) {
    std::vector<std::vector<int>> resultVector;
    resultVector.reserve(static_cast<std::size_t>(1) << nums.size());

    std::vector<int> path;
    path.reserve(nums.size());
    SubsetContext obj{nums, path, resultVector};
    
    subsetHelper(obj, 0);

    return resultVector;
}