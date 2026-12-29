struct SumContext {
    const std::vector<int>& candidates;
    std::vector<std::vector<int>>& resultVector;
    std::vector<int>& path;
};

void sumHelper(SumContext& obj, std::size_t currentIdx, int remaining) {
    if(remaining == 0) {
        obj.resultVector.push_back(obj.path);
        return;
    }

    if(currentIdx >= obj.candidates.size()) return;

    const int currentNum = obj.candidates[currentIdx];
    if(currentNum > remaining) return; // Prune early since sorted

    // Take Branch
    obj.path.push_back(currentNum);
    sumHelper(obj, currentIdx + 1, remaining - currentNum);

    // Skip Branch
    obj.path.pop_back();
    while(((currentIdx + 1) < obj.candidates.size()) && obj.candidates[currentIdx] == obj.candidates[currentIdx + 1]) currentIdx++; // Skip idx in case of duplicates
    sumHelper(obj, currentIdx + 1, remaining);
}

std::vector<std::vector<int>> combinationSum2(const std::vector<int>& candidates, int target) {
    std::vector<std::vector<int>> resultVector;
    std::vector<int> path;
    path.reserve(candidates.size());
    std::vector<int> candidatesCopy(candidates);

    std::sort(candidatesCopy.begin(), candidatesCopy.end());
    SumContext obj{candidatesCopy, resultVector, path};

    sumHelper(obj, 0, target);
    return resultVector;
}