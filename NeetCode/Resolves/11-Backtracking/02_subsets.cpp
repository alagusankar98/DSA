struct SubsetContext {
    const std::vector<int>& nums;
    std::vector<uint8_t>& seen;
    std::vector<std::vector<int>>& resultVector;
};
void subsetHelper(SubsetContext& obj, std::size_t currentIdx) {
    // Push when currentIdx is at the end
    if(currentIdx >= obj.seen.size()) {
        // Create a subset vector from unseen elements
        std::vector<int> subsetVector;
        subsetVector.reserve(obj.seen.size());
        for(std::size_t i = 0; i < obj.seen.size(); i++) {
            if(!obj.seen[i]) subsetVector.push_back(obj.nums[i]);
        }
        obj.resultVector.push_back(std::move(subsetVector));
        return;
    }

    // Two branches: Mark element as seen in one, unseen in the other
    obj.seen[currentIdx] = 1;
    subsetHelper(obj, currentIdx + 1);
    obj.seen[currentIdx] = 0;
    subsetHelper(obj, currentIdx + 1);
}
std::vector<std::vector<int>> subsets(const std::vector<int>& nums) {
    std::vector<std::vector<int>> resultVector;
    std::size_t numberOfElements = 1;
    for(std::size_t i = 0; i < nums.size(); i++) {
        numberOfElements *= 2;
    }
    resultVector.reserve(numberOfElements);

    std::vector<uint8_t> seen(nums.size(), 0);
    SubsetContext obj{nums, seen, resultVector};

    subsetHelper(obj, 0);

    return resultVector;
}