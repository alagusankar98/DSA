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

    const int currentNum = obj.nums[i];

    // Take Branch and move to next element
    obj.path.push_back(currentNum);
    subsetHelper(obj, i + 1);
    
    // Skip Branch, skip duplicates and move to next element
    obj.path.pop_back();
    while((i < obj.nums.size()) && (currentNum == obj.nums[i])) i++;
    subsetHelper(obj, i);
}

std::vector<std::vector<int>> subsetsWithDup(const std::vector<int>& nums) {
    std::vector<std::vector<int>> resultVector;
    resultVector.reserve(static_cast<std::size_t>(1) << nums.size());
    std::vector<int> path;
    path.reserve(nums.size());

    std::vector<int> sortedNums(nums);
    std::sort(sortedNums.begin(), sortedNums.end());

    SubsetContext obj{sortedNums, resultVector, path};
    subsetHelper(obj, 0);
    return resultVector;
}