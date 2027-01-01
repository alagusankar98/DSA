struct SubsetContext {
    const std::vector<int>& nums;
    std::vector<std::vector<int>>& resultVector;
    std::vector<int>& path;
};

void subsetHelper(SubsetContext& obj, std::size_t i) {
    if(i >= obj.nums.size()) {
        obj.resultVector.push_back(obj.path);
        return;
    }

    // Take current element
    obj.path.push_back(obj.nums[i]);
    subsetHelper(obj, i + 1);

    // Skip current element
    obj.path.pop_back();
    subsetHelper(obj, i + 1);
}

std::vector<std::vector<int>> subsets(const std::vector<int>& nums) {
    std::vector<std::vector<int>> resultVector;
    resultVector.reserve(static_cast<std::size_t>(1) << nums.size());
    std::vector<int> path;
    path.reserve(nums.size());

    SubsetContext obj{nums, resultVector, path};
    subsetHelper(obj, 0);
    return resultVector;
}