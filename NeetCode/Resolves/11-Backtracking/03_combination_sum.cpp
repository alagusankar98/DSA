struct SumContext {
    const std::vector<int>& candidates;
    std::vector<std::vector<int>>& resultVector;
    std::vector<int>& path;
};

void SumHelper(SumContext& obj, std::size_t currentIdx, int remaining) {
    if(remaining == 0) {
        obj.resultVector.push_back(obj.path);
        return;
    }

    if(currentIdx >= obj.candidates.size()) return; // (remaining < 0) not needed since a call cannot be made for (remaining < 0)

    if(obj.candidates[currentIdx] > remaining) return; // Prune early for sorted candidates

    // Take branch
    obj.path.push_back(obj.candidates[currentIdx]);
    SumHelper(obj, currentIdx, remaining - obj.candidates[currentIdx]);

    // Skip branch
    obj.path.pop_back();
    SumHelper(obj, currentIdx + 1, remaining);
}

std::vector<std::vector<int>> combinationSum(const std::vector<int>& candidates, int target) {
    std::vector<int> candidatesCopy(candidates);
    std::sort(candidatesCopy.begin(), candidatesCopy.end());
    std::vector<int> path;
    std::vector<std::vector<int>> resultVector;

    SumContext obj{candidatesCopy, resultVector, path};
    SumHelper(obj, 0, target);
    return resultVector;
}