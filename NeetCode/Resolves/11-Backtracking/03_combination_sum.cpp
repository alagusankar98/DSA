struct SumContext {
    const std::vector<int>& candidates;
    std::vector<std::vector<int>>& resultVector;
    std::vector<int>& path;
};

void sumHelper(SumContext& obj, std::size_t i, int remaining) {
    if(remaining == 0) {
        obj.resultVector.push_back(obj.path);
        return;
    }

    if(i >= obj.candidates.size()) return;
    const int currentNum = obj.candidates[i];
    if(currentNum > remaining) return; // Prune possible because of sorted candidates

    // Take Branch
    // Take current element and continue on same index
    obj.path.push_back(currentNum);
    sumHelper(obj, i, remaining - currentNum);
    obj.path.pop_back();

    // Skip Branch
    // Skip current element and move to next index
    sumHelper(obj, i + 1, remaining);
}

std::vector<std::vector<int>> combinationSum(const std::vector<int>& candidates, int target) {
    std::vector<std::vector<int>> resultVector;
    std::vector<int> path;
    std::vector<int> sortedCandidates(candidates);
    std::sort(sortedCandidates.begin(), sortedCandidates.end());

    SumContext obj{sortedCandidates, resultVector, path};
    sumHelper(obj, 0, target);
    return resultVector;
}