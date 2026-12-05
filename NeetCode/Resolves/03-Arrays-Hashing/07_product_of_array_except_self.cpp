std::vector<int> productExceptSelf(const std::vector<int>& nums) {
    const int n = static_cast<int>(nums.size());
    std::vector<int> resultVector(n);
    int product = 1;

    for(int i = 0; i < n; i++) {
        resultVector[i] = product;
        product *= nums[i];
    }

    product = 1;
    for(int i = n - 1; i >= 0; i--) {
        resultVector[i] *= product;
        product *= nums[i];
    }

    return resultVector;
}