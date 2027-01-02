std::size_t factorial(std::size_t n) {
    std::size_t product = 1;
    for(std::size_t i = 2; i <= n; i++) {
        product *= i;
    }
    return product;
}

struct PermutationContext {
    const std::vector<int>& nums;
    std::vector<std::vector<int>>& resultVector;
    std::vector<int>& path;
    std::vector<uint8_t>& seen;
};

void permutationHelper(PermutationContext& obj) {
    if(obj.path.size() == obj.nums.size()) {
        obj.resultVector.push_back(obj.path);
        return;
    }

    for(std::size_t j = 0; j < obj.nums.size(); j++) {
        if(!obj.seen[j]) {
            obj.seen[j] = 1;
            obj.path.push_back(obj.nums[j]);
            permutationHelper(obj);
            obj.path.pop_back();
            obj.seen[j] = 0;
        }
    }
}

std::vector<std::vector<int>> permute(const std::vector<int>& nums) {
    std::vector<std::vector<int>> resultVector;
    resultVector.reserve(factorial(nums.size()));

    std::vector<int> path;
    path.reserve(nums.size());
    
    std::vector<uint8_t> seen(nums.size(), 0);
    PermutationContext obj{nums, resultVector, path, seen};

    permutationHelper(obj);
    return resultVector;
}