struct SubsetContext {
    const std::vector<int>& nums;
    std::vector<std::vector<int>>& resultVector;
    std::vector<int>& subsetSoFar;
};

void subsetHelper(SubsetContext& obj, std::size_t currentIdx) {
    if(currentIdx == obj.nums.size()) {
        obj.resultVector.push_back(obj.subsetSoFar);
        return;
    }

    // Take branch
    obj.subsetSoFar.push_back(obj.nums[currentIdx]);
    subsetHelper(obj, currentIdx + 1);

    // Skip branch
    obj.subsetSoFar.pop_back();
    subsetHelper(obj, currentIdx + 1);
}
std::vector<std::vector<int>> subsets(const std::vector<int>& nums) {
    std::vector<std::vector<int>> resultVector;
    resultVector.reserve(static_cast<std::size_t>(1) << nums.size());
    std::vector<int> subsetSoFar;
    subsetSoFar.reserve(nums.size());

    SubsetContext obj{nums, resultVector, subsetSoFar};
    subsetHelper(obj, 0);
    return resultVector;
}