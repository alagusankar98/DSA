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
    if(currentNum > remaining) return; // Possible pruning because of sorted vector

    // Take Branch
    // Take and move to next idx
    obj.path.push_back(currentNum);
    sumHelper(obj, i + 1, remaining - currentNum);

    // Skip Branch
    // Skip and Move to next idx
    obj.path.pop_back();
    // Skip duplicates to keep the promise of not taking currentNum
    // 'i' lands at first non duplicate idx
    while((i < obj.candidates.size()) && (currentNum == obj.candidates[i])) i++;
    sumHelper(obj, i, remaining);
}

std::vector<std::vector<int>> combinationSum2(const std::vector<int>& candidates, int target) {
    std::vector<std::vector<int>> resultVector;
    std::vector<int> path;
    path.reserve(candidates.size());

    std::vector<int> sortedCandidates(candidates);
    std::sort(sortedCandidates.begin(), sortedCandidates.end());

    SumContext obj{sortedCandidates, resultVector, path};
    sumHelper(obj, 0, target);
    return resultVector;
}