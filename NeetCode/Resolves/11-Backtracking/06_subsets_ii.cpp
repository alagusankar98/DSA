struct SubsetContext {
    const std::vector<int>& nums;
    std::vector<std::vector<int>>& resultVector;
    std::vector<int>& path;
};

void subsetHelper(SubsetContext& obj, std::size_t currentIdx) {
    if(currentIdx >= obj.nums.size()) {
        obj.resultVector.push_back(obj.path);
        return;
    }

    const int currentNum = obj.nums[currentIdx];
    // Take element and move to next idx
    obj.path.push_back(currentNum);
    subsetHelper(obj, currentIdx + 1);

    // Skip element, duplicates and move to next idx
    obj.path.pop_back();
    while((currentIdx < obj.nums.size()) && (currentNum == obj.nums[currentIdx])) currentIdx++;
    subsetHelper(obj, currentIdx);
}
std::vector<std::vector<int>> subsetsWithDup(const std::vector<int>& nums) {
    std::vector<std::vector<int>> resultVector;
    resultVector.reserve(static_cast<std::size_t>(1) << nums.size()); // Worse case
    std::vector<int> path;
    path.reserve(nums.size());

    std::vector<int> sortedNums(nums);
    std::sort(sortedNums.begin(), sortedNums.end());

    SubsetContext obj{sortedNums, resultVector, path};
    subsetHelper(obj, 0);
    return resultVector;
}