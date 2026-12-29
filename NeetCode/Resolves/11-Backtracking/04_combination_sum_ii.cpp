struct SumContext {
    const std::vector<int>& sortedCandidates;
    std::vector<std::vector<int>>& resultVector;
    std::vector<int>& path;
};

void sumHelper(SumContext& obj, std::size_t currentIdx, int remaining) {
    if(remaining == 0) {
        obj.resultVector.push_back(obj.path);
        return;
    }
    if(currentIdx >= obj.sortedCandidates.size()) return;
    const int currentNum = obj.sortedCandidates[currentIdx];
    if(currentNum > remaining) return;

    // Take Branch (Take Number and Move to next idx)
    obj.path.push_back(currentNum);
    sumHelper(obj, currentIdx + 1, remaining - currentNum);

    // Skip Branch (Skip Number, Duplicates and Move to next idx)
    obj.path.pop_back();
    // currentIdx holds the first non-duplicate number AFTER currentIdx
    while((currentIdx < obj.sortedCandidates.size()) && (currentNum == obj.sortedCandidates[currentIdx])) currentIdx++;
    sumHelper(obj, currentIdx, remaining);
}

std::vector<std::vector<int>> combinationSum2(const std::vector<int>& candidates, int target) {
    std::vector<int> sortedCandidates(candidates);
    std::sort(sortedCandidates.begin(), sortedCandidates.end());
    std::vector<std::vector<int>> resultVector;
    std::vector<int> path;
    path.reserve(sortedCandidates.size());

    SumContext obj(sortedCandidates, resultVector, path);
    sumHelper(obj, 0, target);
    return resultVector;
}