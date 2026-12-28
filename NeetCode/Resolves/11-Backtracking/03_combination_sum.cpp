struct SumContext {
    const std::vector<int>& candidates;
    std::vector<std::vector<int>>& resultVector;
    std::vector<int>& seenSoFar;
};

void combinationSumHelper(SumContext& obj, std::size_t currentIdx, int remaining) {
    if(remaining < 0 || currentIdx >= obj.candidates.size()) return;
    if(remaining == 0) {
        obj.resultVector.push_back(obj.seenSoFar);
        return;
    }

    // Take Branch
    const int currentNum = obj.candidates[currentIdx];
    obj.seenSoFar.push_back(currentNum);
    combinationSumHelper(obj, currentIdx, remaining - currentNum);

    // Skip Branch
    obj.seenSoFar.pop_back();
    combinationSumHelper(obj, currentIdx + 1, remaining);
}

std::vector<std::vector<int>> combinationSum(const std::vector<int>& candidates, int target) {
    std::vector<std::vector<int>> resultVector;
    std::vector<int> seenSoFar;

    SumContext obj{candidates, resultVector, seenSoFar};
    combinationSumHelper(obj, 0, target);
    return resultVector;
}