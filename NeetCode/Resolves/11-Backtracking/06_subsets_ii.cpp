struct SubsetContext {
    const std::vector<int>& nums;
    std::vector<std::vector<int>>& resultVector;
    std::vector<int>& subsetSoFar;
};

void subsetHelper(SubsetContext& obj, std::size_t i) {
    if(i >= obj.nums.size()) {
        obj.resultVector.push_back(obj.subsetSoFar);
        return;
    }

    // Take Branch
    obj.subsetSoFar.push_back(obj.nums[i]);
    subsetHelper(obj, i + 1);

    // Skip Branch
    obj.subsetSoFar.pop_back();
    while((i + 1) < obj.nums.size() && obj.nums[i] == obj.nums[i + 1]) i++;
    subsetHelper(obj, i + 1);
}
std::vector<std::vector<int>> subsetsWithDup(const std::vector<int>& nums) {
    std::vector<std::vector<int>> resultVector;
    resultVector.reserve(static_cast<std::size_t>(1) << nums.size());
    std::vector<int> subsetSoFar;
    subsetSoFar.reserve(nums.size());

    std::vector<int> numsCopy(nums);
    std::sort(numsCopy.begin(), numsCopy.end());

    SubsetContext obj{numsCopy, resultVector, subsetSoFar};
    subsetHelper(obj, 0);
    return resultVector;
}