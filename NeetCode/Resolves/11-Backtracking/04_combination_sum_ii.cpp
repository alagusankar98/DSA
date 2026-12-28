struct SumContext {
    const std::vector<int>& candidates;
    std::vector<int>& seenSoFar;
    std::vector<std::vector<int>>& resultVector;
};

void combinationSumHelper(SumContext& obj, std::size_t currentIdx, int remaining) {
    if(remaining == 0) {
        obj.resultVector.push_back(obj.seenSoFar);
        return;
    }
    if(currentIdx >= obj.candidates.size()) return;

    const int currentNum = obj.candidates[currentIdx];
    if(currentNum > remaining) return;

    // Take branch
    obj.seenSoFar.push_back(currentNum);
    combinationSumHelper(obj, currentIdx + 1, remaining - currentNum);

    // Skip branch
    while((currentIdx < obj.candidates.size()) && currentNum == obj.candidates[currentIdx]) currentIdx++;
    obj.seenSoFar.pop_back();
    combinationSumHelper(obj, currentIdx, remaining);
}

std::vector<std::vector<int>> combinationSum2(const std::vector<int>& candidates, int target) {
    std::vector<int> candidatesCopy(candidates);
    std::sort(candidatesCopy.begin(), candidatesCopy.end());
    std::vector<int> seenSoFar;
    seenSoFar.reserve(candidates.size());
    std::vector<std::vector<int>> resultVector;

    SumContext obj{candidatesCopy, seenSoFar, resultVector};
    combinationSumHelper(obj, 0, target);

    return resultVector;
}